#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
kit="${1:-artifacts/compiler}"
out="${SOTC_TEXTURE_TEST_OUT:-artifacts/texture-filters}"
mkdir -p "$out"
source=build/cmake/_deps/raylib-src/src
# No libbase/guest executable or ROM is linked into this check.
g++ -std=c++20 -O1 -ffunction-sections -fdata-sections \
  -IPS2Recomp/ps2xRuntime/include -I"$kit/source/raylib" -I"$source/external/glfw/include" \
  tests/native/texture_filters.cpp -Wl,--gc-sections -Wl,--wrap=glDrawArrays \
  "$kit/lib/libps2_runtime.a" "$kit/lib/libraylib.a" \
  -lGL -lX11 -pthread -ldl -lm -o "$out/check"
xvfb-run -a timeout --kill-after=2s 20s "$out/check"
# PNG texture mods need no display, disc data or GL context.
g++ -std=c++20 -O1 -Igame/overrides -IPS2Recomp/ps2xRuntime/include -I"$kit/source/raylib" \
  tests/native/texture_mods.cpp "$kit/lib/libraylib.a" \
  -lGL -lX11 -pthread -ldl -lm -o "$out/check-mods"
mkdir -p "$out/dumped"
"$out/check-mods" "$out/dumped"
g++ -std=c++20 -O1 -Igame/overrides -IPS2Recomp/ps2xRuntime/include -I"$kit/source/raylib" \
  tests/native/texture_stream.cpp "$kit/lib/libraylib.a" \
  -lGL -lX11 -pthread -ldl -lm -o "$out/check-stream"
mkdir -p "$out/stream"
timeout 30s "$out/check-stream" "$out/stream"
g++ -std=c++20 -O1 -Igame/overrides -IPS2Recomp/ps2xRuntime/include \
  tests/native/pcsx2_textures.cpp "$kit/lib/libps2_runtime.a" -o "$out/check-pcsx2"
"$out/check-pcsx2" "$out/pcsx2"
g++ -std=c++20 -O1 -Igame/overrides -IPS2Recomp/ps2xRuntime/include -I"$kit/source/raylib" \
  -IPS2Recomp/ps2xRuntime/src/lib tests/native/texture_cache.cpp PS2Recomp/ps2xRuntime/src/lib/texture_packs.cpp \
  -pthread -o "$out/check-cache"
"$out/check-cache" "$out/cache-$$"
SOTC_TEXTURE_PACKS= SOTC_TEXTURE_MOD_DIR="$out" "$out/check-cache"
