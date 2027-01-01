#!/usr/bin/env bash
set -euo pipefail

echo "=== CodeArena macOS Dependency Setup (Homebrew) ==="

if ! command -v brew >/dev/null 2>&1; then
    echo "Error: Homebrew not found. Install from https://brew.sh first."
    exit 1
fi

brew update
brew install cmake mongo-cxx-driver nlohmann-json openssl@3 googletest

echo ""
echo "Setup complete! Next run:"
echo "  cp .env.example .env  # fill in MongoDB Atlas URI"
echo "  cmake -B build -DCMAKE_BUILD_TYPE=Debug -DOPENSSL_ROOT_DIR=\"\$(brew --prefix openssl@3)\""
echo "  cmake --build build -j\$(sysctl -n hw.ncpu)"
echo "  ctest --test-dir build --output-on-failure"
