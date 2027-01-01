#!/usr/bin/env bash
set -euo pipefail

DRIVER_ONLY=false
if [[ "${1:-}" == "--driver-only" ]]; then
    DRIVER_ONLY=true
fi

echo "=== CodeArena Ubuntu Linux Dependency Setup ==="

if [[ "$DRIVER_ONLY" == false ]]; then
    sudo apt-get update
    sudo apt-get install -y build-essential g++ cmake pkg-config git \
        libssl-dev libsasl2-dev nlohmann-json3-dev libgtest-dev curl tar
fi

if apt-cache show libmongocxx-dev >/dev/null 2>&1; then
    echo "Installing libmongocxx-dev from Ubuntu apt..."
    sudo apt-get install -y libmongocxx-dev libbsoncxx-dev
else
    echo "libmongocxx-dev not in apt; installing libmongoc-dev and building mongo-cxx-driver r3.10.2..."
    sudo apt-get install -y libmongoc-dev libbson-dev
    TMP_DIR="$(mktemp -d)"
    trap 'rm -rf "$TMP_DIR"' EXIT
    cd "$TMP_DIR"
    curl -sSL -o mongo-cxx-driver.tar.gz \
        https://github.com/mongodb/mongo-cxx-driver/releases/download/r3.10.2/mongo-cxx-driver-r3.10.2.tar.gz
    tar -xzf mongo-cxx-driver.tar.gz
    cd mongo-cxx-driver-r3.10.2/build
    cmake .. \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_CXX_STANDARD=17 \
        -DBSONCXX_POLY_USE_STD=1 \
        -DCMAKE_INSTALL_PREFIX=/usr/local \
        -DBUILD_TESTING=OFF
    cmake --build . -j"$(nproc)"
    sudo cmake --install .
    sudo ldconfig
fi

echo ""
echo "Ubuntu setup complete! Build with:"
echo "  cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++"
echo "  cmake --build build -j\$(nproc)"
echo "  ctest --test-dir build --output-on-failure"
