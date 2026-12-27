#!/bin/sh
# Container entry point. /work is the read-only checkout, /out is specific to this ABI.
set -eu
cd /out
arch=$(dpkg --print-architecture)
test "$arch" = "$1"
ttf=/work/build/batocera/ttf
# No HarfBuzz dependency: game strings are precomposed Vietnamese.
cc -O2 $(pkg-config --cflags sdl2 freetype2) -c "$ttf/SDL_ttf.c" -o ttf.o
cxxflags="-std=c++17 -O2 -Wall -Wextra -I/work/src"
g++ $cxxflags -I"$ttf" $(pkg-config --cflags sdl2 libpng) /work/src/main.cpp ttf.o \
    -static-libstdc++ -static-libgcc -Wl,-Bstatic -lfreetype -lpng16 -lz -lbrotlidec \
    -lbrotlicommon -lbz2 -Wl,-Bdynamic -lSDL2 -o hiengom
strip hiengom
readelf -d hiengom | grep NEEDED
readelf -V hiengom | grep -o 'Name: GLIBC_[0-9.]*' | sort -V | tail -1
./hiengom --probe
g++ $cxxflags /work/tests/game.cpp -o game-tests
./game-tests /work/assets/levels.txt
mkdir -p licenses
for lib in libfreetype6 libpng16-16 zlib1g libbrotli1 libbz2-1.0 libstdc++6 libgcc-s1; do
    cp "/usr/share/doc/$lib/copyright" "licenses/$lib.txt"
done
cp "$ttf/LICENSE.txt" licenses/SDL2_ttf.txt
cp /usr/share/common-licenses/GPL-3 licenses/GPL-3.txt
g++ $cxxflags /work/tests/handheld.cpp $(pkg-config --cflags --libs sdl2 libpng) -o pad-tests
./pad-tests
