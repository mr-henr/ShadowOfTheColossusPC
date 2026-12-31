# Implementation plan

The proof of concept passed on 2026-12-31 (`TEST_REPORT.md`). `TASK_BOARD.md` says who has each step.

| Step | Work | Why, from the proof of concept |
| --- | --- | --- |
| Loading and memory | Done: `ARCHITECTURE.md`, "Loading and memory" | Pauses of up to 3.9 s and a 2.9 GB peak |
| Shorter wait for the pack's texture | A second worker, or nearest textures first | Up to 3.2 s on the route |
| Coverage | Region names, `0000` names after visual validation, menu text with button prompts | 295 ignored files, 114 textures on the route |
| Pack handling | Find the pack folder by itself, read ZIP files, menu and launcher options | Selected today with `SOTC_TEXTURE_MOD_DIR` |
| Packaging | Add the new `native_renderer.h` to the compatible header hashes in `compile_inputs.py` when a release is prepared, after checking that no guest unit includes it | Without it, updating from upstream recompiles the whole game. The other new files need nothing: the kit copies the whole source folders, and the refresh lists stopped applying before v1.2.46 |
| Validation | Colossi, open world, Vulkan, PAL behaviour, `hw_waterfall_1` palettes | Not on the scripted route |
