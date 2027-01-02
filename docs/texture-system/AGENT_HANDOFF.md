# Agent handoff

Newest entry first. Each entry: goal, findings, files and functions, tests and results, problems, commit, next steps.

## 2027-01-02: pull request 217 merged by the original

- **State:** GenissonEmilio merged https://github.com/GenissonEmilio/ShadowOfTheColossusPC/pull/217 (`6ea799e`) at
  18:19 UTC and added pull request 218 on top (`ea21a0f`): it keeps the game's Options page ready after another tab, and
  edits the contributors in the launcher's About page. Read from the public API and `upstream/main`; not built or run here.
- **Next steps:** nothing is owed. The owner left the rest to GenissonEmilio. Before new work, bring `upstream/main` into
  `main` and the integration branch.

## 2027-01-02: pull request 217 opened in the original

- **Goal:** open the single pull request GenissonEmilio asked for, with the text approved by the owner:
  https://github.com/GenissonEmilio/ShadowOfTheColossusPC/pull/217, from `feature/in-game-settings` `6ea799e`.
- **Findings:** minutes before, upstream merged its new launcher (pull request 215, `d2e6376`), which conflicted in
  `tools/desktop/main.py` and `launcher-languages.tsv`. The pack options moved into the new Textures section, the profile
  cards show **Custom** when a pack has its own size, and the page is read again when it opens and when the game closes.
  `launcher-languages.tsv` keeps both lists.
- **Tests:** GitHub's Linux and Windows checks passed on `6ea799e`. On Windows, from source, a script driving the real
  window switched two small packs, installed a ZIP, changed size and profile and cleared the cache. `test_launcher_gamepad.py
  --source` stops at the same file chooser step here with and without our changes. Codex found one stale profile state
  (fixed in `ccd8292`) and one left as it is: a shader import finishing during a pack install enables Play early, and the
  click does nothing until the install ends. The game itself was not run again: the merge changed no game source.
- **Commits:** `4ae339c`, `ccd8292` in `feature/pcsx2-texture-packs`; `fc0f411`, `6ea799e` in `feature/in-game-settings`.
  Fork `main` is at `d2e6376`. The delivered folder still has the old launcher.
- **Next steps:** wait for upstream's tests and answer the review. Its checks need a maintainer's approval to run. Editing
  by maintainers is off. New commits on `feature/in-game-settings` go into the pull request.

## 2027-01-02: one pull request for the original, prepared and not opened

- **Goal:** GenissonEmilio asked for a single pull request with the integrated menu, and will test on the PC and on Android.
  Source `feature/in-game-settings`. It is opened only after the owner approves the text.
- **Linux check:** failing on that branch since `83973ef`. `sotc_option_input.h` took the first five VBlanks for a covered
  page (`de46d81`). One race was only in the `texture_stream` test (`d9f8394`).
- **Players' compiled objects:** `achievements.h` and `native_renderer.h` are in the hashed include folder, so every player
  would have compiled the game again. No unit includes them (`clang -M`, one unit of each of the 4 include lists of 18,402
  units). `compile_inputs.py` now maps them to the previous hashes. Checked on the source folders of both versions, LF and CRLF.
- **Android, read in the code and confirmed by Codex:** the Options pages are not compiled there, the importer is unchanged
  and takes native IDs or a version 1 map, so PCSX2 packs still do not work directly and the desktop's exported maps
  (version 2) are refused, as before. Imported packs now use the background loader. Risk: peak memory with 4K images.
- **Tests:** GitHub built the Android app and ran its emulator checks on this code before the last two small changes
  (README and `compile_inputs.py`). On the reference PC, `b7fafc8` ran both Options menus, OpenGL in Portuguese and in English with
  the pack, and Vulkan without pictures. Clean exits. No phone was used.
- **Commits:** `de46d81`, `d9f8394`, `01253d5`, `c49cb76`; `b7fafc8` is the head for the pull request.

## 2027-01-02: the original's keep-awake change taken

- **Goal:** the fork was two commits behind upstream `main` (`a717f10` and its merge `c1b5bf2`).
- **Findings:** one change: a power request while the window is open (`desktop_keep_awake`, `ps2_runtime.cpp`). No conflicts.
  Both versions merge cleanly with upstream `main`. Both conflict with its draft launcher, upstream pull request 215, in
  `tools/desktop/main.py` (5 places) and `tools/desktop/assets/launcher-languages.tsv` (1 place), nowhere else.
- **Tests, Windows:** both versions built. Hidden window, OpenGL, against the installed game: opening, title and Options in
  English with the reference pack and in Portuguese without it, and a time attack route; 3D scenes differ only in timing.
  Vulkan ran without errors, pictures not seen. Visible window, both versions, plus Vulkan with the menu: the game logs
  `[awake] system=1 display=1`. Not tested: waiting for the PC to sleep, and Linux.
- **Commits:** `1229fe9` in `feature/pcsx2-texture-packs`, `6ac4548` in `feature/in-game-settings`, `161e334` here. `main`
  was fast-forwarded. The delivered folder was not updated.

## 2027-01-02: menu sprites clamp at the edge of their picture

- **Goal:** the stray "V" after "Câmera Horizontal" and "Mira Horizontal" in the Brazilian Portuguese options.
- **Findings:** the translation cuts "Horizontal" 80 pixels wide from u = 184, 8 past its 256-pixel picture. The sprites ask
  for CLAMP (`spriteInitObject` 0x010A1D50); the native renderer repeated every 2D sprite. 1.2.46 has the same code.
- **Files and functions:** `captureSpriteClamp`, `inSpriteDraw`, `flush2D` and `emit2D` in `game/overrides/sotc_native.cpp`.
  CLAMP_1 of `spriteDrawSprite` and `spriteDrawSpriteTexNoSet` travels in two unused PRIM bits. Repeat and region modes
  are unchanged. The PAL preview has its own sprite path and still repeats.
- **Tests:** `tests/native/fidelity.cpp`, run on Windows. In the game, hidden window, OpenGL, before and after: title, Options
  pages, map, subtitles, time attack screens and the fight display, English disc; title and Options, Portuguese disc; the
  version without the menu; the reference pack. Only the "V" and hairline cuts in the title's letters changed. Vulkan ran the
  same route without errors, but its pictures were not seen (snapshots need OpenGL). Codex reviewed the change.
- **Commit:** `42504ba` in `feature/pcsx2-texture-packs`, merged into `feature/in-game-settings` (`15fdbce`), picked here.
- **Installed** in the delivered folder: `game.exe` sha256 `19e2ec25...`. To go back, copy the files of
  `reserva-2027-01-02-antes-da-correcao-do-V`.

## 2027-01-02: in-game settings installed in the delivered folder

`feature/in-game-settings` (`83973ef`) was built clean and installed in the delivered folder: `libps2_runtime.a`,
`libsotc-windows-base.a` and a relinked `game.exe` (sha256 `d759bc19...`). The launcher, with the Bluetooth controller
fix, was not touched. To go back, copy the two libraries, `game.exe` and `complete.json` from
`reserva-2027-01-02-antes-do-menu`.

Checked there: the launcher opens from `Jogar.cmd` and reports the game ready; started through the launcher, the pause
menu's pages answer to Windows key events (Q/E, up/down, left/right, Enter, Backspace) at 59-60 FPS, and a change is
written to the settings file and undone. Saves and settings matched the backup afterwards. Not checked there: the title
menu's Options and a controller. The Linux build of the branch is still untested.

## 2027-01-02: settings in the game's own Options screen

- **Goal:** the F1 settings inside the title menu's and the pause menu's Options, without an overlay, in a branch the
  port's author can take or leave.
- **Branch:** `feature/in-game-settings`, one commit on top of `feature/pcsx2-texture-packs`. Not merged here.
- **Findings:** Options is one screen (`optionMenuScript` 0x013AE3C8) for title and pause. Its state function 0x013AE1E8
  (a0 menu, a2 state block: +0xC state, +0x14 input delay start) runs once per frame and is the only hook. The four
  letter atlases are resident in both menus; a pack keeps the words' places, not the letters', so the letters of a
  replacement are found in its picture (`sotc_menu_font::find`). Layers hold their shown state in the low nibble of +8.
- **Files and functions:** `game/overrides/sotc_game_settings.h` (`frame`), `sotc_menu_font.h` (recipes, `find`, `Font`),
  `ps2xRuntime/src/lib/game_settings.h` and `updatePages`/`changeRow` in `host_menu.cpp`, `readMenuFont` in
  `sotc_native.cpp`, `covered` in `sotc_option_input.h`.
- **Tests:** `tests/native/menu_font.cpp`. In the game, hidden window: title and pause, original and pack letters,
  English and Portuguese discs, controller and stick, keyboard prompts, OpenGL and Vulkan, presets, pack off and on,
  Screen Placement and back, state saved on a page and loaded on another. Not tested: a physical keyboard's Left and
  Right on the pages (the window must have the focus), Linux.
- **Known:** `native_renderer::Tuning` is written by the host thread while the game reads it, as with F1.
- **Local tools:** `bench/gamemenu` (routes, sheets, letter tables).

## 2027-01-01: upgrading from 1.2.46

- **Goal:** nothing a 1.2.46 player saw may disappear after upgrading.
- **Findings:** `texture-map.json` packs and native folders were unaffected. Maps paired with PCSX2 dumps were no longer
  passed to the game, and linked files were skipped. Both fixed. Still different on purpose: pack textures are sized to
  the render resolution by default (`texture_quality` Automatic); 1.2.46 had no limit (choose Pack size).
- **Files:** `tools/desktop/texture_mods.py` (`paired_map`), pack list column `gs+names`, `ActivePack::mapOnly()` in
  `sotc_native.cpp`.
- **Tests:** profiles made by the 1.2.46 code load in the branch; hidden game run with a 12-entry paired map: the 12
  came from the map and 251 others by name; native and graphics tests as before. The linked file test skips on Windows.
- **Next steps:** the menu branch takes this commit.

## 2027-01-01: branch for the original project

- **Goal:** the fork's changes without the integrated menu, ready to become a pull request to GenissonEmilio. A release
  was prepared and then dropped at the owner's request; no release exists.
- **Branch:** `feature/pcsx2-texture-packs`, on upstream `b063948` (v1.2.46): the independent fixes as their own
  commits, then the texture packs. Without `docs/texture-system`, the agent files, `tools/qa/texture_tour.cpp` and the
  fork's update repository. The version with the menu goes on top of it.
- **Tests and results:** compiled sources identical to a fresh kit build; Python tests and the window tests that fail
  on Windows fail the same way on upstream; native and Windows workflow tests pass. Local scripts in `research/fork-release`.
- **Review:** Codex found no fork content left; the xxHash notice was added to the packages.
- **Next steps:** the pull request waits for the owner's approval.

## 2027-01-01: crash when Windows moves the sound

Branch `claude/audio-device-crash`, from the integration branch with phases 4 and 6.

- **Goal:** find the cause of the rare 0xC0000005 and fix it.
- **Findings:** miniaudio 0.11.21 returns early from a failed stop with a buffer of the old stream still mapped, and after
  the move writes through it. Upstream `017f8944` alone fixes it. The sound device was the HDMI output of a TV.
- **Files and functions:** `ps2xRuntime/cmake/RaylibWindowsAudio.cmake` (miniaudio 0.11.26 and a guard in
  `ma_device_start__wasapi_nolock`), its include in `ps2xRuntime/CMakeLists.txt`, `tools/qa/audio_reroute.c`.
- **Tests and results:** `TEST_REPORT.md`.
- **Review:** Codex confirmed the cause and asked for the guard and for a check of the tool's threads.
- **Local tools:** `research/audio-crash` in the workspace: library variants, logs and thread stacks.
- **Problems:** `KNOWN_ISSUES.md`. A published compiler kit still holds the old `libraylib.a`: the release that carries
  this fix must build a fresh kit.
- **Integration:** merged into `integration/native-texture-support` after an independent review; results in `TEST_REPORT.md`.
- **Next steps:** check the sound by ear after a switch. Build a fresh compiler kit for the next release.

## 2027-01-01: phase 6, menu, sizes, disk cache and presets

Branch `codex/texture-menu`, with `codex/texture-pack-coverage` merged in. Codex wrote the first version and reviewed the rest; Claude
reviewed, corrected and tested.

- **State:** complete on Windows with the USA disc, on OpenGL and Vulkan (`TEST_REPORT.md`, `BENCHMARKS.md`). Merge the coverage branch first.
- **Where:** `texture_packs.{h,cpp}` holds the choices shared by the menu, the settings file and the game; `applyTextures` and `deliverTextures` in
  `sotc_native.cpp` apply them; `sotc_texture_cache.h` is the disk cache; the F1 pages are in `host_menu.cpp`; the launcher's in `tools/desktop`.
- **Presets:** the numbers in the settings file did not change (1 Original, 5 Medium, 6 High, 7 Ultra). In the code `kPresetMedium` is the one shown
  as Original on the desktop. The texture size belongs to a preset through `currentPreset()` and `followPresetTextures()` in `host_menu.cpp`.
- **A pack's data lives in `ActivePack`:** index, map and palette cycles, touched only by the loading thread. Nothing of a pack may be
  `thread_local` or static, or it survives a switch.
- **Known and left:** a run with only `SOTC_TEXTURE_MOD_DIR` saves pack id 1 over the player's choice; a colossus' death mask can miss one
  frame after a switch; the F10 development panel does not include the texture size in the presets.
- **Local tools** in `bench/menu` of the workspace: `runs.sh` (sizes and cache), `presets.sh` (presets with GPU load), `f1b.sh` (F1 in play, with pictures
  of the game's window). Each run takes the PC lock. Look at `pc_cpu_percent` in `memory.csv` before trusting a time.

## 2027-01-01: phase 4, coverage of the pack

- **Goal:** recognise as much of the reference pack as possible and prove it with the game running.
- **Findings:** the malformed and region names are safe to use. The pack was made from another edition's waterfall animation,
  which the phase rule solves. What never appeared is listed in `COMPATIBILITY_REPORT.md`.
- **Files and functions:** `sotc_pcsx2_textures.h` (`parseEntry`, `find`, `Cycles`), `findReplacement` and `k2D` in
  `sotc_native.cpp`, `tools/texture_coverage.py`, `tools/qa/texture_tour.cpp`.
- **Crash:** three runs stopped with 0xC0000005 in the second a sound device changed state, one of them without a pack.
  See `KNOWN_ISSUES.md`. Start with the device notifications of miniaudio 0.11.21.
- **Local tools:** `research/coverage` in the workspace: `packtours.sh` runs tours, `look.py` makes sheets of original and
  pack images, `validated.csv` has the verdicts, `wfcmp.py` and `wflum.py` measure the waterfall.
- **Tests and results:** `TEST_REPORT.md`, `COMPATIBILITY_REPORT.md`.
- **Next steps:** a person playing, the PAL edition when a disc is available, the crash.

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

## 2027-01-01: slow opening cinematic

- **Goal:** find why the opening ran at 4 to 5 FPS, also with the official runtime, and fix it in the fork.
- **Findings:** an Intel driver stall of the render thread while the window re-swaps an unchanged picture with VSync on.
  Not the pack, the resolution or the effects. Upstream has the same code, so it is a candidate to send upstream.
- **Files and functions:** window loop of `PS2Runtime::run` (`HeldPicture` on Windows), `DesktopGlScreenshots::pending`,
  `achievements::drawsToast`, mouse timing in `desktop_input.cpp`, `tests/native/desktop_input.cpp`.
- **Local tools:** `research/slow-opening` in the workspace: `run.py` runs a game build with the launcher's environment and
  no input, `sample.sh` takes stacks with gdb, `inst/build.sh` times every GL call, `fix.sh` relinks a changed runtime in
  under a minute.
- **Tests and results:** `TEST_REPORT.md`.
- **Next steps:** the fix is installed in the delivered folder (previous files in `jogar/reserva-2027-01-01`). Test Vulkan and another GPU.
