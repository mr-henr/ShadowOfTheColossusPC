# Implementation plan

The proof of concept passed on 2026-12-31 (`TEST_REPORT.md`). The rest is not started.

| Step | Work | Why, from the proof of concept |
| --- | --- | --- |
| Loading | Decode outside the game's frame and show the original meanwhile | Pauses of up to 3.9 s |
| Memory | Upload BC data compressed, add a budget and a quality limit | 2.9 GB peak on a 16 GB PC with shared memory |
| Coverage | Region names, `0000` names after visual validation, menu text with button prompts | 295 ignored files, 114 textures on the route |
| Pack handling | Find the pack folder by itself, read ZIP files, menu and launcher options | Selected today with `SOTC_TEXTURE_MOD_DIR` |
| Packaging | Add `sotc_pcsx2_textures.h` and `xxhash.h` to `runtime_refresh.py`, `select_compiler.py` and `tools/windows/package.py` | The kit compiles `sotc_native.cpp` on the user's PC |
| Validation | Colossi, open world, Vulkan, PAL behaviour, `hw_waterfall_1` palettes | Not on the scripted route |
