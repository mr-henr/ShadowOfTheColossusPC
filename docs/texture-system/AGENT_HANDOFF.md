# Agent handoff

Newest entry first. Each entry: goal, findings, files and functions, tests and results, problems, commit, next steps.

## 2026-12-31: phase 4, coverage of the pack (in progress)

- **State:** not ready to merge. Before the last two runs, 871 of 1,183 files were seen in the game and 656 were replaced,
  with no load failure. All 656 were compared with the original by eye.
- **Open crash:** run `j1` (the ending, pack on, OpenGL) stopped with 0xC0000005 inside `RtlAllocateHeap` at VBlank 42140,
  just after a 2048x2048 PNG was loaded. This suggests heap corruption; the cause is unknown. The run without a pack went
  past that point. Reproduce it with `tour "event 4"` before anything else.
- **Animated palettes:** `Cycles` uses the pack image at the same phase of a complete cycle over other palette entries.
  Native tests pass, but it is not proven on screen. Offline, the pack's waterfall is about 1.75 times brighter than the
  original in every frame, so the single exact match of today should flash once per cycle.
- **Codex review:** five findings on `Cycles` and the tour, all corrected, not reviewed again.
- **Local tools:** `research/coverage` in the workspace. Runs `wg1` and `wg2` log where the waterfall is drawn (`[wf]`);
  `k1` and `k2` visit the shrine after each victory.
- **Next steps:** the crash, the waterfall on screen, Vulkan with the pack, the final report and map, the remaining documents.

## 2026-12-31: phase 5, loading and memory

- **Goal:** play with the complete pack on a 16 GB PC with an integrated GPU, without stutter and with bounded memory.
- **Findings:** file work on one background worker and compressed uploads are enough. No upload had to be split.
- **Files and functions:** `sotc_texture_stream.h` (`Stream`: `request`, `deliver`, `setLimits`), `sotc_texture_mods.h`
  (`loadEntry`, `compose`, `fit`), `sotc_texture_dds.h` (`encodeLevel`), `requestReplacement`, `findReplacement` and
  `deliverTextures` in `sotc_native.cpp`; `uploadTextureImage`, `textureUse` and `setTextureBudget` in the renderers.
- **Local tools:** `bench/streaming` in the workspace: `build.sh` compiles only what changed, `tests.sh` runs the five native
  tests, `run.sh` runs the route and `gaps.py` lists its pauses. Run them through `tools/pc-lock.sh`.
- **Tests and results:** `TEST_REPORT.md` and `BENCHMARKS.md`.
- **Problems:** `KNOWN_ISSUES.md`.
- **Commits:** `658ed59` (renderers) and `87fa04d` (loading).
- **Next steps:** the menu can call `Stream::setLimits()`. Shorten the wait for the pack's texture. Test Linux and Metal.

## 2026-12-31: phase 3, proof of concept

- **Goal:** load a PCSX2 pack without dumps or a map, by computing each PCSX2 name while the game runs.
- **Findings:** it works. PCSX2 v2.8.2 and the port agree on 573 of 578 names on the same route. Loading stutters and
  memory use are the next problems, not identification.
- **Files and functions:** `game/overrides/sotc_pcsx2_textures.h`; `pcsx2Key`, `logTextureKey` and `applyReplacement` in
  `sotc_native.cpp`; `tests/native/pcsx2_textures.cpp`.
- **How to run:** set `SOTC_TEXTURE_MOD_DIR` to the pack's folder and leave `SOTC_TEXTURE_MOD_MAP` unset.
  `SOTC_TEXTURE_KEY_LOG=<file.csv>` lists every texture seen, its PCSX2 name and the result.
- **Local tools:** `research/poc` in the workspace: `build.sh` compiles only `sotc_native.cpp`, `run_game.py` runs the
  route and takes screenshots, `run_pcsx2.py` does the same with the portable PCSX2 in `tools/pcsx2`, and
  `compare_pcsx2.py` compares names.
- **Tests and results:** `TEST_REPORT.md`, `COMPATIBILITY_REPORT.md` and `BENCHMARKS.md`.
- **Problems:** `KNOWN_ISSUES.md`.
- **Next steps:** `IMPLEMENTATION_PLAN.md`. Start with asynchronous loading and compressed uploads.

## 2026-12-31: phase 0, preparation

- **Goal:** tools, fork, documentation, baseline build and benchmark.
- **Findings:** a runtime change does not need the 26-minute preparation. Rebuild the runtime, then relink the
  compiled game objects in seconds. Changes to generated game code still need a new preparation.
- **How to build:** the local workspace has the scripts. Load `tools/env.sh` in Git Bash, then:
  1. `ucrt "bash '$SOTC_ROOT_W/tools/build-port.sh' '<worktree>' '<build dir>' 4"` runs the CI configure and build.
     The full build took about 20 minutes on this PC. Use one build folder per worktree.
  2. `bash "$SOTC_ROOT/tools/link-game.sh" '<build dir>' '<output>/game.exe'` links the game.
  3. `python tools/desktop_render_benchmark.py --game '<output>/game.exe' ...` runs it. See `BENCHMARKS.md`.
- **Files changed:** documentation only.
- **Tests and results:** `TEST_REPORT.md` and `BENCHMARKS.md`.
- **Problems:** `KNOWN_ISSUES.md`.
- **Next steps:** proof of concept, then the comparative analysis and architecture. Measure higher internal resolutions
  before judging the cost of 4K textures.
