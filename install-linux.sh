#!/bin/bash
set -e

REPO="https://github.com/TAPOKSYS/rocket-crowbar-reforged"
TAG="v0.2.210-alpha"
ZIP="rcreforged-0.2.210-alpha.zip"

ask() { read -r -p "$1" "$2" </dev/tty; }
need() { command -v "$1" >/dev/null || { echo "Required program: $1 (sudo apt install $2)"; exit 1; }; }
need curl curl
need unzip unzip

echo "Rocket Crowbar Reforged: install"

HL=""
for S in "$HOME/.steam/steam" "$HOME/.steam/debian-installation" "$HOME/.local/share/Steam" "$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam"; do
  [ -d "$S/steamapps" ] || continue
  [ -d "$S/steamapps/common/Half-Life/valve" ] && HL="$S/steamapps/common/Half-Life" && break
  while read -r P; do
    [ -d "$P/steamapps/common/Half-Life/valve" ] && HL="$P/steamapps/common/Half-Life" && break
  done < <(grep -h '"path"' "$S/steamapps/libraryfolders.vdf" 2>/dev/null | sed 's/.*"path"[[:space:]]*"\(.*\)"/\1/')
  [ -n "$HL" ] && break
done
if [ -n "$HL" ]; then
  echo "Found Half-Life: $HL"
else
  ask "Half-Life folder not found. Enter the path (the folder that contains valve): " HL
fi
[ -d "$HL/valve" ] || { echo "There is no valve folder in \"$HL\". Install Half-Life first."; exit 1; }

echo
echo "  1 - install the ready build (fast)"
echo "  2 - build from source (needs Docker)"
ask "Choice [1]: " MODE
MODE=${MODE:-1}

W=$(mktemp -d)
trap 'rm -rf "$W"' EXIT

if [ "$MODE" = 2 ]; then
  command -v docker >/dev/null || { echo "Docker is required: sudo apt install docker.io (and add yourself to the docker group)"; exit 1; }
  need tar tar
  echo "Downloading source ..."
  curl -fL -o "$W/src.zip" "$REPO/archive/refs/heads/main.zip"
  unzip -q "$W/src.zip" -d "$W"
  SRC=$(find "$W" -mindepth 1 -maxdepth 1 -type d | head -1)
  (cd "$SRC" && ./build.sh)
  mkdir -p "$HL/rcreforged"
  cp -a "$SRC/rcreforged/." "$HL/rcreforged/"
else
  echo "Downloading $ZIP ..."
  curl -fL -o "$W/mod.zip" "$REPO/releases/download/$TAG/$ZIP"
  unzip -q -o "$W/mod.zip" -d "$HL"
fi

echo
echo "Done. The mod is installed in $HL/rcreforged"
echo "Launch: Steam - Half-Life properties - launch options: -game rcreforged -gl -novid"
