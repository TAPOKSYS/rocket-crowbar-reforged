#!/bin/bash
# Syncs the release version in README.md and the installers from rcr/version/
# (or from an explicit version argument). With --check, only verifies them.
#   ./sync-version.sh             update files from rcr/version/VERSION + BUILD
#   ./sync-version.sh 0.3.078     set VERSION and BUILD and update files
#   ./sync-version.sh --check     fail if any file disagrees with rcr/version/
set -euo pipefail
cd "$(dirname "$0")"

CHECK=0
if [ "${1:-}" = "--check" ]; then
    CHECK=1
    VER="$(cat rcr/version/VERSION).$(cat rcr/version/BUILD)"
else
    VER=${1:-$(cat rcr/version/VERSION).$(cat rcr/version/BUILD)}
fi

if ! [[ "$VER" =~ ^[0-9]+\.[0-9]+\.[0-9]{3}$ ]]; then
    echo "Invalid version: $VER (expected X.Y.ZZZ)" >&2
    exit 1
fi

if [ "$CHECK" = 1 ]; then
    rc=0
    grep -q "alpha $VER," README.md || { echo "README.md does not say alpha $VER" >&2; rc=1; }
    grep -qx "TAG=\"v$VER-alpha\"" install-linux.sh || { echo "install-linux.sh TAG mismatch" >&2; rc=1; }
    grep -qx "ZIP=\"rcreforged-$VER-alpha.zip\"" install-linux.sh || { echo "install-linux.sh ZIP mismatch" >&2; rc=1; }
    grep -q "set \"TAG=v$VER-alpha\"" install-win.bat || { echo "install-win.bat TAG mismatch" >&2; rc=1; }
    grep -q "set \"ZIP=rcreforged-$VER-alpha.zip\"" install-win.bat || { echo "install-win.bat ZIP mismatch" >&2; rc=1; }
    [ "$rc" = 0 ] && echo "Version $VER is consistent in README.md and both installers."
    exit "$rc"
fi

sed -i "s/alpha [0-9]\+\.[0-9]\+\.[0-9]\+,/alpha $VER,/" README.md
sed -i "s/^TAG=\"v[^\"]*\"/TAG=\"v$VER-alpha\"/; s/^ZIP=\"rcreforged-[^\"]*\"/ZIP=\"rcreforged-$VER-alpha.zip\"/" install-linux.sh
sed -i "s/set \"TAG=v[^\"]*\"/set \"TAG=v$VER-alpha\"/; s/set \"ZIP=rcreforged-[^\"]*\"/set \"ZIP=rcreforged-$VER-alpha.zip\"/" install-win.bat

if [ -n "${1:-}" ]; then
    printf '%s\n' "${VER%.*}" > rcr/version/VERSION
    printf '%s\n' "${VER##*.}" > rcr/version/BUILD
fi

"$0" --check
