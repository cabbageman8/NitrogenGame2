# Dev container for the Nitrogen C++ port (SDL3 + Vulkan + GTest).
#
# Build:
#   docker build -t nitrogen-dev -f dev-container/Dockerfile .
#
# Run (mounts the repo at /app and drops into a shell):
#   docker run --rm -it -v "$(pwd)":/app nitrogen-dev
#
# Then from inside:
#   cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build -j
#   ctest --test-dir build --output-on-failure

FROM debian:trixie-slim

# Extra dependencies on top of the Debian 13 base:
#   - cmake / ninja        : build tools
#   - vulkan-tools + headers : Vulkan loader & tooling (project uses Vulkan)
#   - libglvnd-dev         : OpenGL runtime/dev headers
#   - libgtest-dev         : GTest for the unit tests
#   - git, ca-certificates : general dev convenience
RUN apt-get update && apt-get install -y --no-install-recommends \
        cmake \
        ninja-build \
        vulkan-tools \
        libvulkan-dev \
        libglvnd-dev \
        libgtest-dev \
        libsdl3-dev \
        libsdl3-image-dev \
        g++ \
        clang \
        git \
        ca-certificates \
        patchelf \
    && rm -rf /var/lib/apt/lists/*

# Non-root user for safer dev runs.
ARG DEV_USER=dev
ARG DEV_UID=1000
RUN useradd -m -u "${DEV_UID}" -s /bin/bash "${DEV_USER}" || true
USER ${DEV_USER}

WORKDIR /app

# Sensible defaults for an interactive dev container.
ENV CMAKE_BUILD_TYPE=Debug \
    CC=clang \
    CXX=clang++ \
    TERM=xterm-256color

# Fix RPATH after building to ensure shared libraries are found
RUN echo 'post_build() {
  if [ -f "build/nitrogen" ]; then
    echo "Fixing RPATH for nitrogen binary..."
    patchelf --set-rpath "$ORIGIN/lib" build/nitrogen || true
  fi
}' > /tmp/patchelf_fix.sh

# Default to a shell; override with the command you want when running docker.
CMD ["/bin/bash"]
