# Implementation plan

The proof of concept passed on 2026-12-31 (`TEST_REPORT.md`). `TASK_BOARD.md` says who has each step.

| Step | Work | Why, from the proof of concept |
| --- | --- | --- |
| Loading and memory | Done: `ARCHITECTURE.md`, "Loading and memory" | Pauses of up to 3.9 s and a 2.9 GB peak |
| Shorter wait for the pack's texture | A second worker, or nearest textures first | Was 3.2 s on the route. The disk cache took it to 0.2 s at 1K and 0.8 s at 4K, once filled |
| Coverage | Done: `COMPATIBILITY_REPORT.md` | 295 ignored files, 114 textures on the route |
| Crash with sound devices | Reproduce it by turning a sound device off and on, then correct or update miniaudio: `KNOWN_ISSUES.md` | Three of the coverage runs |
| Pack handling | Done: packs folder, ZIP install, menu and launcher (`ARCHITECTURE.md`, "Choices of the player") | Was selected with `SOTC_TEXTURE_MOD_DIR` |
| Packaging | Add the new `native_renderer.h` to the compatible header hashes in `compile_inputs.py` when a release is prepared, after checking that no guest unit includes it | Without it, updating from upstream recompiles the whole game. The other new files need nothing: the kit copies the whole source folders, and the refresh lists stopped applying before v1.2.46 |
| Validation | A person playing normally, the PAL edition, Linux | The test tool reached the colossi, the open world and the ending, but nobody played |
