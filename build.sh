#!/bin/bash
set -e
cd "$(dirname "$0")"
VER=${1:-$(cat rcr/version/VERSION).$(cat rcr/version/BUILD)}
docker build -t rcr-build .
mkdir -p build-cmake/rcr_gen
echo "#define RCR_VERSION \"$VER\"" > build-cmake/rcr_gen/rcr_build.h
docker run --rm -v "$PWD":/work -w /work rcr-build bash -c '
cmake -B build-cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF &&
cmake --build build-cmake -j$(nproc) &&
for n in $(patchelf --print-needed build-cmake/bin/client.so | grep "vgui.so"); do patchelf --replace-needed "$n" vgui.so build-cmake/bin/client.so; done &&
mkdir -p rcreforged/cl_dlls rcreforged/dlls &&
cp build-cmake/bin/client.so rcreforged/cl_dlls/ &&
cp build-cmake/bin/{hl,rcbot}.so rcreforged/dlls/'
