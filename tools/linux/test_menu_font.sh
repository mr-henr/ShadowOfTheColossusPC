#!/usr/bin/env bash
# The letters of the settings in the game's Options screen (recipes, layout,
# a texture pack's own letters) on a synthetic font: no game needed.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p artifacts/menu-font-check
g++ -std=c++20 -O1 -Wall -Wextra -Werror -IPS2Recomp/ps2xRuntime/include \
  tests/native/menu_font.cpp -o artifacts/menu-font-check/font
timeout --kill-after=3s 60s artifacts/menu-font-check/font
