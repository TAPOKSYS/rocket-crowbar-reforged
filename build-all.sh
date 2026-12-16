#!/bin/bash
# Builds everything with one command: the Linux libraries (hl.so, client.so,
# rcbot.so), the Windows libraries (hl.dll, client.dll, rcbot.dll) and the
# release archive. Needs Docker and about 15 GB of disk for the first run.
#
#   ./build-all.sh              version = rcr/version/VERSION + rcr/version/BUILD
#   ./build-all.sh 0.2.190      set VERSION and BUILD before building
#   ACCEPT_MSVC_LICENSE=1 ./build-all.sh   first run only: accepts the Microsoft
#                               Visual Studio license for the Windows toolchain
#
# Result: rcreforged/{dlls,cl_dlls} get the new libraries, dist/ gets
# rcreforged-<version>-alpha.zip and SHA256SUMS.
# On Windows run it from WSL 2 (or Git Bash) with Docker Desktop.
set -euo pipefail
cd "$(dirname "$0")"

if [ ! -f rcreforged/liblist.gam ]; then
    echo "The release archive needs the prepared public export with rcreforged/liblist.gam." >&2
    exit 1
fi

VER=${1:-$(cat rcr/version/VERSION).$(cat rcr/version/BUILD)}
./sync-version.sh "${1:-}"
MSVC_WINE_COMMIT=5dd1150
echo "== version $VER"

command -v docker >/dev/null || { echo "Docker is not installed"; exit 1; }

echo "== Linux libraries"
docker build -q -t rcr-build . >/dev/null
mkdir -p build-cmake/rcr_gen rcreforged/cl_dlls rcreforged/dlls
echo "#define RCR_VERSION \"$VER\"" > build-cmake/rcr_gen/rcr_build.h
docker run --rm -v "$PWD":/work -w /work rcr-build bash -c '
cmake -B build-cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF &&
cmake --build build-cmake -j$(nproc) &&
for n in $(patchelf --print-needed build-cmake/bin/client.so | grep "vgui.so"); do patchelf --replace-needed "$n" vgui.so build-cmake/bin/client.so; done'
cp build-cmake/bin/client.so rcreforged/cl_dlls/
cp build-cmake/bin/hl.so build-cmake/bin/rcbot.so rcreforged/dlls/

echo "== Windows libraries"
if ! docker image inspect msvc-wine >/dev/null 2>&1; then
    if [ "${ACCEPT_MSVC_LICENSE:-}" != "1" ]; then
        echo "The Windows build needs the Microsoft Visual Studio build tools."
        echo "They are downloaded from Microsoft under its license:"
        echo "  https://go.microsoft.com/fwlink/?LinkId=2086102"
        echo "Read it and run again with ACCEPT_MSVC_LICENSE=1 ./build-all.sh"
        exit 1
    fi
    [ -d winbuild/msvc-wine ] || git clone -q https://github.com/mstorsjo/msvc-wine winbuild/msvc-wine
    git -C winbuild/msvc-wine checkout -q "$MSVC_WINE_COMMIT"
    docker build -t msvc-wine winbuild/msvc-wine
fi
docker image inspect msvc-wine-cmake >/dev/null 2>&1 || docker build -t msvc-wine-cmake -f winbuild/Dockerfile.build winbuild
rm -rf build-win
docker run --rm -v "$PWD":/work -v "$PWD/winbuild/build-win.sh":/build-win.sh:ro msvc-wine-cmake bash /build-win.sh
cp build-win/bin/client.dll rcreforged/cl_dlls/
cp build-win/bin/{hl,rcbot,SDL2,vgui}.dll rcreforged/dlls/

echo "== archive"
mkdir -p dist rcreforged/licenses
cp LICENSE rcreforged/licenses/Valve-SDK-LICENSE.txt
cp external/rcbot/LICENSE rcreforged/licenses/RCBot-GPLv3-LICENSE.txt
ZIP="dist/rcreforged-$VER-alpha.zip"
rm -f "$ZIP"
if command -v zip >/dev/null; then
    zip -q -r "$ZIP" rcreforged install-linux.sh install-win.bat
else
    python3 -c 'import sys,zipfile,os
z=zipfile.ZipFile(sys.argv[1],"w",zipfile.ZIP_DEFLATED)
for d,_,fs in os.walk("rcreforged"):
    for f in fs: z.write(os.path.join(d,f))
for f in ("install-linux.sh","install-win.bat"): z.write(f)
z.close()' "$ZIP"
fi
(cd dist && sha256sum "rcreforged-$VER-alpha.zip" > SHA256SUMS)
echo "== done: $ZIP"
cat dist/SHA256SUMS
