#!/usr/bin/env python3
"""
Nitrogen C++ build server.

A tiny dependency-free HTTP server (stdlib only) that exposes a GET endpoint
which kicks off a full CMake configure -> build -> ctest run and returns the
entire combined output log as the HTTP response body.

Endpoints
---------
GET /build   Run configure + build + tests, return the full log.
GET /test    Run ctest only (no rebuild), return the full log.
GET /        Usage / status info.

Configuration (environment variables)
-------------------------------------
PORT                 Listening port            (default 8080)
HOST                 Bind interface            (default 0.0.0.0)
NITROGEN_ROOT        Path to the C++ project   (default: parent of this dir)
BUILD_TYPE           CMake build type          (default Debug)
BUILD_TIMEOUT        Seconds per build step    (default 600)
BUILD_JOBS           Parallelism for the build (default: os.cpu_count())

Example
-------
    python3 build_server.py
    curl http://localhost:8080/build
"""

import os
import sys
import time
import shutil
import socket
import subprocess
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs

# ---------------------------------------------------------------------------
# Project / build configuration
# ---------------------------------------------------------------------------

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))

# dev-container/ lives directly inside the C++ project, so the project root is
# the parent of this directory. Allow overriding for unusual layouts.
PROJECT_ROOT = os.environ.get("NITROGEN_ROOT", os.path.dirname(SCRIPT_DIR))

BUILD_DIR = os.path.join(PROJECT_ROOT, "build")
BUILD_TYPE = os.environ.get("BUILD_TYPE", "Debug")
HOST = os.environ.get("HOST", "0.0.0.0")
PORT = int(os.environ.get("PORT", "8080"))

try:
    BUILD_TIMEOUT = int(os.environ.get("BUILD_TIMEOUT", "600"))
except ValueError:
    BUILD_TIMEOUT = 600

BUILD_JOBS = int(os.environ.get("BUILD_JOBS", str(os.cpu_count() or 4)))
CMAKE_GENERATOR = os.environ.get("CMAKE_GENERATOR", "Ninja")

# Serialize builds so concurrent requests never fight over the same build dir.
_BUILD_LOCK = threading.Lock()


def _run_step(title, cmd, env):
    """
    Run one build step, capturing combined stdout/stderr.

    Returns (exit_code, output_text). Never raises.
    """
    header = "\n" + "=" * 72 + f"\n{title}\n$ {' '.join(cmd)}\n" + "=" * 72
    started = time.time()
    try:
        proc = subprocess.run(
            cmd,
            cwd=PROJECT_ROOT,
            env=env,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            timeout=BUILD_TIMEOUT,
        )
        elapsed = time.time() - started
        body = proc.stdout if proc.stdout is not None else ""
        return proc.returncode, (
            f"{header}\n{body}\n"
            f"--- {title}: exit code {proc.returncode} "
            f"({elapsed:.1f}s)\n"
        )
    except subprocess.TimeoutExpired:
        elapsed = time.time() - started
        return 124, (
            f"{header}\n[TIMEOUT] step exceeded {BUILD_TIMEOUT}s "
            f"(ran {elapsed:.1f}s)\n"
        )
    except FileNotFoundError as exc:
        return 127, f"{header}\n[ERROR] command not found: {exc}\n"
    except Exception as exc:  # noqa: BLE001 - report, don't crash the server
        return 1, f"{header}\n[ERROR] {type(exc).__name__}: {exc}\n"


def _clean_stale_cache(log_parts):
    """
    Delete a CMakeCache.txt that was generated for a different directory
    (e.g. a build done on the host vs. inside this container). CMake refuses
    to reuse such a cache, so reconfigure from scratch instead of failing.
    """
    cache_file = os.path.join(BUILD_DIR, "CMakeCache.txt")
    if not os.path.isfile(cache_file):
        return
    try:
        with open(cache_file, "r", encoding="utf-8", errors="ignore") as fh:
            cache_text = fh.read()
    except OSError:
        return
    def _remove(reason):
        log_parts.append(f"\n[auto-cleanup] {reason}\n")
        try:
            os.remove(cache_file)
        except OSError as exc:
            log_parts.append(f"\n[warn] failed to remove stale CMakeCache.txt: {exc}\n")

    marker = f"CMAKE_HOME_DIRECTORY:INTERNAL={PROJECT_ROOT}"
    if cache_text and marker not in cache_text:
        _remove(
            "CMakeCache.txt was generated for a different directory "
            f"(expected: {PROJECT_ROOT}); deleting it so CMake can reconfigure."
        )
        return
    gen_marker = f"CMAKE_GENERATOR:INTERNAL={CMAKE_GENERATOR}"
    if cache_text and gen_marker not in cache_text:
        _remove(
            "CMakeCache.txt was generated with a different generator "
            f"(expected: {CMAKE_GENERATOR}); deleting it so CMake can reconfigure."
        )


def _ensure_compiler(env, log_parts):
    """
    Make sure a C/C++ compiler is actually resolvable before handing the env
    to CMake. A stray CXX/CC pointing at a compiler that is not installed in
    this container (common when the var leaks in from the host shell) makes
    CMake fail with "Could not find compiler set in environment variable
    CXX". Fall back to g++/gcc when they are available.
    """
    for var, fallback in (("CXX", "g++"), ("CC", "gcc")):
        want = env.get(var)
        if want and shutil.which(want) is None:
            if shutil.which(fallback):
                log_parts.append(
                    f"\n[auto-fix] ${var}={want} is not available in this "
                    f"container; falling back to {fallback}.\n"
                )
                env[var] = fallback
            else:
                log_parts.append(
                    f"\n[warn] ${var}={want} is not available and no "
                    f"fallback ({fallback}) was found either.\n"
                )


def run_build():
    """
    Perform the full configure -> build -> ctest pipeline.

    Returns (overall_ok: bool, full_log: str).
    """
    # Initialize FIRST so no code path (early return, exception, or a stale
    # copy of this file) can reach the final f-string with overall_ok still
    # unbound. This is what caused the UnboundLocalError crash in the
    # build server before. Default to True; any failing step below flips it
    # to False, so an all-green run correctly reports SUCCESS.
    overall_ok = True

    # Use the system Python's env; add our own PATH sanity (cmake/ctest are
    # expected on PATH in the dev container / host).
    env = os.environ.copy()
    env.setdefault("CMAKE_BUILD_TYPE", BUILD_TYPE)

    cmake = shutil.which("cmake")
    ctest = shutil.which("ctest")
    log_parts = []
    log_parts.append(
        "Nitrogen C++ build server\n"
        f"  project root : {PROJECT_ROOT}\n"
        f"  build dir    : {BUILD_DIR}\n"
        f"  build type   : {BUILD_TYPE}\n"
        f"  jobs         : {BUILD_JOBS}\n"
        f"  cmake        : {cmake or 'NOT FOUND'}\n"
        f"  ctest        : {ctest or 'NOT FOUND'}\n"
        f"  gcc          : {shutil.which('gcc') or 'NOT FOUND'}\n"
        f"  g++          : {shutil.which('g++') or 'NOT FOUND'}\n"
        f"  clang        : {shutil.which('clang') or 'NOT FOUND'}\n"
        f"  clang++      : {shutil.which('clang++') or 'NOT FOUND'}\n"
        f"  CXX env      : {env.get('CXX', '(unset)')}\n"
        f"  CC env       : {env.get('CC', '(unset)')}\n"
        f"  started at   : {time.strftime('%Y-%m-%d %H:%M:%S')}\n"
    )

    if cmake is None:
        log_parts.append(
            "\n[FATAL] `cmake` not found on PATH. Cannot continue.\n"
        )
        return False, "".join(log_parts)

    _clean_stale_cache(log_parts)
    _ensure_compiler(env, log_parts)

    # 1. Configure -----------------------------------------------------------
    code, out = _run_step(
        "1/3 CMake configure",
        [
            cmake,
            "-G", CMAKE_GENERATOR,
            "-S", PROJECT_ROOT,
            "-B", BUILD_DIR,
            f"-DCMAKE_BUILD_TYPE={BUILD_TYPE}",
        ],
        env,
    )
    log_parts.append(out)
    if code != 0:
        overall_ok = False  # continue to build? No - config failure is fatal.
        log_parts.append(
            "\n[ABORT] configure failed; skipping build & tests.\n"
        )
        return False, "".join(log_parts)

    # 2. Build ----------------------------------------------------------------
    code, out = _run_step(
        "2/3 CMake build",
        [cmake, "--build", BUILD_DIR, "--parallel", str(BUILD_JOBS)],
        env,
    )
    log_parts.append(out)
    if code != 0:
        overall_ok = False  # keep going to report test stage state if any.

    # 3. Tests ----------------------------------------------------------------
    if ctest is not None:
        code, out = _run_step(
            "3/3 CTest",
            [ctest, "--test-dir", BUILD_DIR, "--output-on-failure"],
            env,
        )
    else:
        code, out = 127, "\n[ERROR] `ctest` not found on PATH.\n"
    log_parts.append(out)
    if code != 0:
        overall_ok = False

    log_parts.append("\n" + "-" * 72)
    log_parts.append(
        f"\nOVERALL RESULT: {'SUCCESS' if overall_ok else 'FAILURE'}\n"
        f"finished at  : {time.strftime('%Y-%m-%d %H:%M:%S')}\n"
    )
    return overall_ok, "".join(log_parts)


def run_tests():
    """
    Run ctest only (no configure/build).

    Returns (overall_ok: bool, full_log: str).
    """
    overall_ok = True
    ctest = shutil.which("ctest")
    log_parts = []
    log_parts.append(
        "Nitrogen C++ test server\n"
        f"  project root : {PROJECT_ROOT}\n"
        f"  build dir    : {BUILD_DIR}\n"
        f"  ctest        : {ctest or 'NOT FOUND'}\n"
        f"  started at   : {time.strftime('%Y-%m-%d %H:%M:%S')}\n"
    )

    if ctest is None:
        log_parts.append("\n[FATAL] `ctest` not found on PATH.\n")
        return False, "".join(log_parts)

    if not os.path.isdir(BUILD_DIR):
        log_parts.append(
            f"\n[FATAL] build dir does not exist: {BUILD_DIR}\n"
            "Run a /build first to configure and build the project.\n"
        )
        return False, "".join(log_parts)

    code, out = _run_step(
        "CTest",
        [ctest, "--test-dir", BUILD_DIR, "--output-on-failure"],
        os.environ.copy(),
    )
    log_parts.append(out)
    if code != 0:
        overall_ok = False

    log_parts.append("\n" + "-" * 72)
    log_parts.append(
        f"\nOVERALL RESULT: {'SUCCESS' if overall_ok else 'FAILURE'}\n"
        f"finished at  : {time.strftime('%Y-%m-%d %H:%M:%S')}\n"
    )
    return overall_ok, "".join(log_parts)


# ---------------------------------------------------------------------------
# HTTP layer
# ---------------------------------------------------------------------------

class BuildRequestHandler(BaseHTTPRequestHandler):
    server_version = "NitrogenBuildServer/1.0"
    protocol_version = "HTTP/1.1"

    # ---- helpers ----------------------------------------------------------
    def _send(self, status, body, content_type="text/plain; charset=utf-8"):
        if isinstance(body, str):
            body = body.encode("utf-8", errors="replace")
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Access-Control-Allow-Origin", "*")
        self.end_headers()
        if self.command != "HEAD":
            self.wfile.write(body)

    def _send_usage(self):
        self._send(200, (
            "Nitrogen C++ build server\n"
            "\n"
            "  GET /build        Run cmake configure + build + ctest,\n"
            "                    returning the full output log.\n"
            "  GET /test         Run ctest only (no rebuild).\n"
            "  GET /status       Quick readiness check.\n"
            "  GET /             This help text.\n"
            "\n"
            f"  project root : {PROJECT_ROOT}\n"
            f"  build dir    : {BUILD_DIR}\n"
            f"  build type   : {BUILD_TYPE}\n"
        ))

    # ---- request handling -------------------------------------------------
    def do_GET(self):  # noqa: N802 (stdlib naming)
        parsed = urlparse(self.path)
        path = parsed.path.rstrip("/") or "/"
        params = parse_qs(parsed.query)

        if path == "/build":
            self._handle_build(params)
        elif path == "/test":
            self._handle_test()
        elif path == "/status":
            self._handle_status()
        elif path == "/":
            self._send_usage()
        else:
            self._send(404, f"404 Not Found: {path}")

    def do_HEAD(self):  # noqa: N802
        self.do_GET()

    # ---- endpoint implementations ----------------------------------------
    def _handle_build(self, params):
        # Optional override: ?type=Release etc.
        if "type" in params:
            os.environ["BUILD_TYPE"] = params["type"][0]

        with _BUILD_LOCK:
            ok, log = run_build()

        print(log.split('\n')[-3])
        # Always return 200 so the client gets the diagnostic log; the
        # overall pass/fail is encoded in the body itself.
        self._send(200, log)

    def _handle_test(self):
        with _BUILD_LOCK:
            ok, log = run_tests()

        print(log.split('\n')[-3])
        self._send(200, log)

    def _handle_status(self):
        def which(name):
            return shutil.which(name) or "NOT FOUND"

        body = (
            f"ok\n"
            f"project_root : {PROJECT_ROOT}\n"
            f"build_dir    : {BUILD_DIR} (exists={os.path.isdir(BUILD_DIR)})\n"
            f"cmake        : {which('cmake')}\n"
            f"ctest        : {which('ctest')}\n"
            f"build_type   : {BUILD_TYPE}\n"
            f"gcc          : {which('gcc')}\n"
            f"g++          : {which('g++')}\n"
            f"clang        : {which('clang')}\n"
            f"clang++      : {which('clang++')}\n"
            f"CXX env      : {os.environ.get('CXX', '(unset)')}\n"
            f"CC env       : {os.environ.get('CC', '(unset)')}\n"
            f"python       : {sys.executable}\n"
        )
        self._send(200, body)

    # ---- logging (keep quiet, route to stderr) ---------------------------
    def log_message(self, fmt, *args):  # noqa: A003
        sys.stderr.write(
            "[%s] %s\n" % (time.strftime("%H:%M:%S"), fmt % args)
        )
        sys.stderr.flush()


def main():
    if not os.path.isdir(PROJECT_ROOT):
        sys.stderr.write(
            f"[warn] project root does not exist: {PROJECT_ROOT}\n"
        )

    server = ThreadingHTTPServer((HOST, PORT), BuildRequestHandler)
    banner = (
        "\n"
        "============================================================\n"
        "  Nitrogen C++ build server\n"
        f"    listening on : http://{HOST}:{PORT}\n"
        f"    project root : {PROJECT_ROOT}\n"
        f"    build dir    : {BUILD_DIR}\n"
        f"    build type   : {BUILD_TYPE}\n"
        "    endpoints    : GET /build  |  GET /test  |  GET /status\n"
        "============================================================\n"
    )
    print(banner, flush=True)

    try:
        # Start by running a startup build
        with _BUILD_LOCK:
            ok, log = run_build()
        print(log)

        # Now wait for build requests
        print("Ready for build requests...")
        server.serve_forever()
    except KeyboardInterrupt:
        print("\n[build_server] shutting down", flush=True)
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
