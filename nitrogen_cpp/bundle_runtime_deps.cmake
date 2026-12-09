# bundle_runtime_deps.cmake (v2 — patchelf fallback)
# -----------------------------------------------------------------------------
# Bundles ALL non-system shared library dependencies of the nitrogen binary
# into a `lib/` directory next to it.
#
# Works by:
#   1. Running `ldd` on the binary to get every resolved shared object.
#   2. Skipping system-critical libs (libc, libm, libstdc++, libgcc_s, ld-linux)
#      that are guaranteed present on any Linux host.
#   3. Copying each remaining .so into the output directory.
#   4. Creating SONAME symlinks so the dynamic linker can resolve them.
#
# The binary's RPATH must be set to "$ORIGIN/lib" (single dollar sign) so the
# loader looks in ./lib/ relative to the executable.
#
# Invoked as a POST_BUILD step:
#   ${CMAKE_COMMAND} -DNITROGEN_BINARY=<path> \
#                    -DNITROGEN_LIB_DIR=<dir> \
#                    -P ${CMAKE_SOURCE_DIR}/bundle_runtime_deps.cmake
# -----------------------------------------------------------------------------

if(NOT DEFINED NITROGEN_BINARY)
    message(FATAL_ERROR "NITROGEN_BINARY must be set")
endif()
if(NOT DEFINED NITROGEN_LIB_DIR)
    message(FATAL_ERROR "NITROGEN_LIB_DIR must be set")
endif()
if(NOT EXISTS "${NITROGEN_BINARY}")
    message(FATAL_ERROR "Binary not found: ${NITROGEN_BINARY}")
endif()

# Wipe stale contents (dangling symlinks from previous builds, etc.) and
# recreate the directory fresh so we never ship a broken link.
if(EXISTS "${NITROGEN_LIB_DIR}")
    file(GLOB _stale "${NITROGEN_LIB_DIR}/*")
    foreach(_f ${_stale})
        file(REMOVE "${_f}")
    endforeach()
endif()
file(MAKE_DIRECTORY "${NITROGEN_LIB_DIR}")

# Run ldd and capture resolved library paths.
# Output format per line:
#   libSDL3_image.so.0 => /lib/x86_64-linux-gnu/libSDL3_image.so.0 (0x...)
execute_process(
    COMMAND sh -c "ldd '${NITROGEN_BINARY}' 2>/dev/null | awk '/ => / {print \$3}' | sort -u"
    OUTPUT_VARIABLE _LDD_OUTPUT
    RESULT_VARIABLE _LDD_RC
)

if(NOT _LDD_RC EQUAL 0)
    message(FATAL_ERROR "[bundle] ldd failed on ${NITROGEN_BINARY} (rc=${_LDD_RC})")
endif()

# Split into a list of absolute paths.
string(REPLACE "\n" ";" _LIB_LIST "${_LDD_OUTPUT}")

# System-critical shared objects that will ALWAYS be present on a Linux host.
# We skip these to avoid bloating the bundle with multi-MB system libs.
set(_SYSTEM_LIBS
    "libc.so"
    "libm.so"
    "libstdc++.so"
    "libgcc_s.so"
    "ld-linux"
)

message(STATUS "[bundle] Resolved shared libraries from ldd:")
foreach(_lib ${_LIB_LIST})
    # Strip trailing whitespace.
    string(STRIP "${_lib}" _lib)
    if(NOT _lib)
        continue()
    endif()

    get_filename_component(_libname "${_lib}" NAME)

    # Check against skip list (prefix match on the soname stem).
    set(_skip FALSE)
    foreach(_sys ${_SYSTEM_LIBS})
        string(FIND "${_libname}" "${_sys}" _prefix_pos)
        if(_prefix_pos EQUAL 0)
            set(_skip TRUE)
            break()
        endif()
    endforeach()

    if(_skip)
        message(STATUS "[bundle]   SKIP  ${_libname} (system)")
        continue()
    endif()

    # Determine the SONAME (what the dynamic linker looks up).
    execute_process(
        COMMAND sh -c "readelf -d '${_lib}' 2>/dev/null | grep SONAME | sed 's/.*\\[\\(.*\\)\\]/\\1/'"
        OUTPUT_VARIABLE _soname
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if(NOT _soname)
        set(_soname "${_libname}")
    endif()

    # Copy the REAL file content (follow symlinks with cp -L), naming it by
    # SONAME so the loader can find it. CMake's file(COPY) would copy a symlink
    # as a symlink, leaving a dangling link — cp -L avoids that entirely.
    execute_process(
        COMMAND sh -c "cp -Lf '${_lib}' '${NITROGEN_LIB_DIR}/${_soname}'"
        RESULT_VARIABLE _cp_rc
    )
    if(NOT _cp_rc EQUAL 0)
        message(FATAL_ERROR "[bundle] Failed to copy ${_lib} -> ${_soname} (rc=${_cp_rc})")
    endif()

    # Verify the copied file is a regular file, not a symlink.
    execute_process(
        COMMAND sh -c "test -f '${NITROGEN_LIB_DIR}/${_soname}' && test ! -L '${NITROGEN_LIB_DIR}/${_soname}'"
        RESULT_VARIABLE _verify_rc
    )
    if(NOT _verify_rc EQUAL 0)
        message(FATAL_ERROR "[bundle] ${_soname} is not a regular file after copy (dangling?)")
    endif()

    message(STATUS "[bundle]   COPY  ${_libname} -> ${_soname}")
endforeach()

# ---------------------------------------------------------------------------
# Per-library RPATH hardening (the transitive-dep fix).
#
# Why this is needed: the executable's old-style DT_RPATH only satisfies a
# dependency lookup when NO object in the load chain carries its own DT_RUNPATH.
# Modern distros build most libs with new dtags, so e.g. libSDL3 / libpulse may
# carry DT_RUNPATH. In that case glibc uses THAT lib's RUNPATH (not the
# executable's RPATH) to resolve ITS deps — and libpulsecommon-17.0.so is exactly
# such a transitive dep. On a bare host it then fails even though it sits in
# ./lib next to the binary.
#
# Fix: give every bundled .so an old-style RPATH="$ORIGIN". Because they all live
# in the same directory, each one can resolve its own deps relative to itself, so
# the whole closure is self-contained regardless of which dtags the originals had.
# patchelf --force-rpath writes DT_RPATH (old style), not DT_RUNPATH.
# ---------------------------------------------------------------------------
execute_process(COMMAND sh -c "command -v patchelf" OUTPUT_VARIABLE _PATCHELF RESULT_VARIABLE _pe_rc)
string(STRIP "${_PATCHELF}" _PATCHELF)

if(_PATCHELF)
    message(STATUS "[bundle] patchelf found: ${_PATCHELF} -> setting RPATH=\$ORIGIN on all bundled libs")
    file(GLOB _BUNDLED_LIBS "${NITROGEN_LIB_DIR}/*.so*")
    foreach(_blib ${_BUNDLED_LIBS})
        get_filename_component(_blibname "${_blib}" NAME)
        execute_process(
            COMMAND sh -c "patchelf --force-rpath --set-rpath '\\$ORIGIN' '${_blib}'"
            RESULT_VARIABLE _pe_set_rc
        )
        if(NOT _pe_set_rc EQUAL 0)
            message(WARNING "[bundle] patchelf failed on ${_blibname} (rc=${_pe_set_rc})")
        endif()
    endforeach()
else()
    message(STATUS "[bundle] patchelf NOT found; skipping per-lib RPATH hardening. "
                   "If the host still reports a missing transitive lib, install 'patchelf' in the build container.")
endif()

# ---------------------------------------------------------------------------
# Diagnostics: prove the binary carries old-style DT_RPATH (transitive) and
# that no dependency is left unresolved. This is the check that matters for a
# bare host: with DT_RUNPATH, transitive deps like libjpeg.so.62 would be
# missed even though they sit in ./lib next to the executable.
# ---------------------------------------------------------------------------
message(STATUS "[bundle] --- dynamic section of ${NITROGEN_BINARY} (RPATH/RUNPATH/NEEDED) ---")
execute_process(
    COMMAND sh -c "readelf -d '${NITROGEN_BINARY}' 2>/dev/null | grep -Ei 'RPATH|RUNPATH|NEEDED'"
    OUTPUT_VARIABLE _dyn_out
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
message(STATUS "[bundle] ${_dyn_out}")

# Flag any unresolved dependency (should be none once DT_RPATH is in place).
execute_process(
    COMMAND sh -c "ldd '${NITROGEN_BINARY}' 2>/dev/null | grep -Ei 'not found|\\*\\*\\*' || echo 'all resolved'"
    OUTPUT_VARIABLE _ldd_unresolved
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
message(STATUS "[bundle] ldd unresolved check: ${_ldd_unresolved}")

# ---------------------------------------------------------------------------
# DIAGNOSTIC: dump the dynamic section of every bundled .so that is a
# *provider* of a transitive dep (i.e. any lib that has its own NEEDED entries).
# This lets us see exactly which libs carry DT_RUNPATH vs DT_RPATH and what
# their search path is, so we can confirm the patchelf pass actually worked.
# ---------------------------------------------------------------------------
message(STATUS "[bundle] --- per-library dynamic section (RPATH/RUNPATH/NEEDED) ---")
file(GLOB _DIAG_LIBS "${NITROGEN_LIB_DIR}/*.so*")
foreach(_dlib ${_DIAG_LIBS})
    get_filename_component(_dlibname "${_dlib}" NAME)
    execute_process(
        COMMAND sh -c "readelf -d '${_dlib}' 2>/dev/null | grep -Ei 'RPATH|RUNPATH|NEEDED'"
        OUTPUT_VARIABLE _ddyn
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if(_ddyn)
        message(STATUS "[bundle]   ${_dlibname}:")
        string(REPLACE "\n" "\n[bundle]     " _ddyn_fmt "${_ddyn}")
        message(STATUS "${_ddyn_fmt}")
    endif()
endforeach()

# ---------------------------------------------------------------------------
# DIAGNOSTIC: which libs in the bundle are NEEDED by other bundled libs?
# (i.e. transitive deps that must be resolvable via the provider's own RPATH)
# ---------------------------------------------------------------------------
message(STATUS "[bundle] --- transitive NEEDED entries (lib -> needed-by) ---")
set(_BUNDLED_NAMES "")
file(GLOB _ALL_BUNDLED "${NITROGEN_LIB_DIR}/*.so*")
foreach(_b ${_ALL_BUNDLED})
    get_filename_component(_bn "${_b}" NAME)
    list(APPEND _BUNDLED_NAMES "${_bn}")
endforeach()

foreach(_plib ${_DIAG_LIBS})
    get_filename_component(_plibname "${_plib}" NAME)
    execute_process(
        COMMAND sh -c "readelf -d '${_plib}' 2>/dev/null | grep NEEDED | sed 's/.*\\[\\(.*\\)\\]/\\1/'"
        OUTPUT_VARIABLE _pneeded
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if(NOT _pneeded)
        continue()
    endif()
    string(REPLACE "\n" ";" _pneeded_list "${_pneeded}")
    foreach(_pn ${_pneeded_list})
        string(STRIP "${_pn}" _pn)
        list(FIND _BUNDLED_NAMES "${_pn}" _idx)
        if(_idx GREATER -1)
            message(STATUS "[bundle]   ${_plibname} -> NEEDS ${_pn} (in bundle)")
        endif()
    endforeach()
endforeach()

# ---------------------------------------------------------------------------
# DIAGNOSTIC: patchelf availability
# ---------------------------------------------------------------------------
execute_process(COMMAND sh -c "command -v patchelf && patchelf --version" OUTPUT_VARIABLE _pe_diag RESULT_VARIABLE _pe_diag_rc)
string(STRIP "${_pe_diag}" _pe_diag)
if(_pe_diag_rc EQUAL 0)
    message(STATUS "[bundle] patchelf: ${_pe_diag}")
else()
    message(WARNING "[bundle] patchelf NOT AVAILABLE in this container. "
                   "Transitive deps (e.g. libpulsecommon-17.0.so) will FAIL on a bare host. "
                   "Add 'patchelf' to the Dockerfile and rebuild the container image.")
endif()

# ---------------------------------------------------------------------------
# DIAGNOSTIC: check if libpulsecommon is in the bundle and who needs it
# ---------------------------------------------------------------------------
execute_process(
    COMMAND sh -c "ls -la '${NITROGEN_LIB_DIR}/libpulsecommon*' 2>/dev/null || echo 'NOT FOUND in bundle'"
    OUTPUT_VARIABLE _pc_check
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
message(STATUS "[bundle] libpulsecommon check: ${_pc_check}")

# Who NEEDs libpulsecommon?
execute_process(
    COMMAND sh -c "for f in '${NITROGEN_LIB_DIR}'/*.so*; do if readelf -d \"\$f\" 2>/dev/null | grep -q 'NEEDED.*libpulsecommon'; then echo \"  \$(basename \$f) NEEDS libpulsecommon\"; fi; done"
    OUTPUT_VARIABLE _pc_needers
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
message(STATUS "[bundle] Who needs libpulsecommon: ${_pc_needers}")

# What is the RPATH/RUNPATH of the lib that needs it?
execute_process(
    COMMAND sh -c "for f in '${NITROGEN_LIB_DIR}'/*.so*; do if readelf -d \"\$f\" 2>/dev/null | grep -q 'NEEDED.*libpulsecommon'; then echo \"=== \$(basename \$f) ===\"; readelf -d \"\$f\" 2>/dev/null | grep -Ei 'RPATH|RUNPATH'; fi; done"
    OUTPUT_VARIABLE _pc_rpath
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
message(STATUS "[bundle] RPATH/RUNPATH of libpulsecommon providers: ${_pc_rpath}")

# ---------------------------------------------------------------------------
# Per-library path-tag audit.
#
# A bundled lib that carries DT_RUNPATH (tag 0x1d) will, on a bare host, use
# ITS OWN RUNPATH to resolve its deps instead of the executable's DT_RPATH —
# which is exactly how transitive deps like libpulsecommon-17.0.so go missing.
# The patchelf step above rewrites those into old-style DT_RPATH (tag 0x0f) with
# value $ORIGIN, so after a successful hardening pass NO bundled lib should show
# RUNPATH. If any are listed below AND patchelf was not available, install
# 'patchelf' in the build container and rebuild.
# ---------------------------------------------------------------------------
message(STATUS "[bundle] --- per-library path-tag audit (RUNPATH entries need patchelf) ---")
file(GLOB _AUDIT_LIBS "${NITROGEN_LIB_DIR}/*.so*")
set(_runpath_libs "")
foreach(_alib ${_AUDIT_LIBS})
    get_filename_component(_alibname "${_alib}" NAME)
    execute_process(
        COMMAND sh -c "readelf -d '${_alib}' 2>/dev/null | grep -Ei 'RUNPATH'"
        OUTPUT_VARIABLE _arunpath
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if(_arunpath)
        list(APPEND _runpath_libs "${_alibname}")
        message(STATUS "[bundle]   RUNPATH?  ${_alibname} : ${_arunpath}")
    endif()
endforeach()
if(_runpath_libs)
    if(_PATCHELF)
        message(WARNING "[bundle] These libs still show RUNPATH despite patchelf running: ${_runpath_libs}")
    else()
        message(WARNING "[bundle] These libs carry DT_RUNPATH and were NOT hardened (no patchelf): ${_runpath_libs}. "
                        "On a bare host, transitive deps of these may fail to resolve. Install 'patchelf' and rebuild.")
    endif()
else()
    message(STATUS "[bundle]   OK: no bundled lib carries DT_RUNPATH; whole closure resolves via $ORIGIN RPATH.")
endif()

execute_process(COMMAND sh -c "ls -la '${NITROGEN_LIB_DIR}'" OUTPUT_VARIABLE _ls_out)
string(STRIP "${_ls_out}" _ls_out)
message(STATUS "[bundle] Done. lib/ contents:\n${_ls_out}")
