#!/bin/sh
set -e
SRC=$(cd "$(dirname "$0")/dlls" && pwd); OUT=$1; SO=$2; mkdir -p "$OUT" "$(dirname "$SO")"; rm -f "$OUT"/*.o
FLAGS="-m32 -fPIC -O2 -w -msse2 -mfpmath=sse -fno-strict-aliasing -DLINUX -D__linux__ -DRCBOT_EMBED -DGiveFnptrsToDll=rcbot_embed_give -DGetEntityAPI=rcbot_embed_GetEntityAPI -DGetNewDLLFunctions=rcbot_embed_GetNewDLLFunctions -Dstricmp=strcasecmp -Dstrcmpi=strcasecmp -I$SRC/../common -I$SRC/../engine -I$SRC/../pm_shared -I$SRC"
for f in attack bits bot bot_client bot_commands bot_ga bot_menu bot_navigate bot_nn bot_rep bot_visibles bot_weapons client dir dll engine fight ga globals h_export megahal navbot netmessages perceptron util rc_compress waypoint host; do
  # two macros missing in the SDK headers of the standalone (non-Metamod) build
  g++ $FLAGS '-DGET_INFOKEYBUFFER=(*g_engfuncs.pfnGetInfoKeyBuffer)' '-DINFOKEY_VALUE=(*g_engfuncs.pfnInfoKeyValue)' -std=gnu++17 -fpermissive -c "$SRC/$f.cpp" -o "$OUT/$f.o" || exit 1
done
for f in miniz miniz_tdef miniz_tinfl miniz_zip; do gcc $FLAGS -std=gnu99 -c "$SRC/$f.c" -o "$OUT/$f.o"; done
g++ -m32 -shared -Wl,-soname,rcbot.so -Wl,-z,defs -Wl,--version-script="$SRC/../rcbot.map" -o "$SO.tmp" "$OUT"/*.o -ldl -lm
rm -f "$OUT"/*.o; mv "$SO.tmp" "$SO"
