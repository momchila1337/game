#!/bin/sh
# Install only into the project-local build directory.
set -eu
mkdir -p build
cd build
curl -fL --retry 2 https://www.libsdl.org/release/SDL2-devel-2.30.11-mingw.tar.gz -o sdl.tar.gz
echo '0590db0a47b564aab92499ed03eaa75db9aee17c371080caa3b05df9d49d9ff9  sdl.tar.gz' | sha256sum -c -
tar xzf sdl.tar.gz
