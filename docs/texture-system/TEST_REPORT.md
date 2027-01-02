# Test report

## Baseline, 2026-12-31: upstream v1.2.46 on Windows

| Check | Result |
| --- | --- |
| Prepare the USA disc with the official kit | Passed, 26 min 32 s. The disc image kept its size and date |
| Build the runtime and launcher from source (MSYS2 UCRT64, GCC 16.2.0) | Passed, with the workaround in `KNOWN_ISSUES.md` |
| Seven native Windows tests from the CI workflow, and `ps2_recomp --help` | Passed |
| Source-built runtime libraries against the official kit | The four libraries are byte-identical |
| Game relinked with the source-built runtime | Four bytes differ from the official build, at two offsets; not decoded, consistent with a link timestamp |
| Scripted route from New Game to walking in the shrine | Completed four times with the official build and once with an earlier relink that lacked two linker flags |

Not run: Python and packaging tests, the graphical launcher, the PAL edition, colossi and any visual comparison.
The game ran in a hidden window, so nothing was checked by eye.

## Proof of concept, 2026-12-31: PCSX2 names computed while the game runs

USA disc, OpenGL, Windows, commit `f6e6cf1`. Pack: Sad Origami, complete and unmodified, read from a folder.
Reference: PCSX2 v2.8.2, official build, `hw_mipmap` off. Screenshots stay local because they show game and pack art.

| Check | Result |
| --- | --- |
| `tests/native/pcsx2_textures.cpp` with 712 textures read from the disc (PSMCT32, PSMT8, PSMT4) | Passed: every name equals the pack's file name |
| Same test with one corrupted vector | Fails, as it must |
| `tests/native/texture_mods.cpp` (existing) | Passed |
| Names dumped by PCSX2 on the same route, against the names logged by the port | 573 of 578 equal. The other five are explained below |
| Scripted route with the pack | 163 of 163 exact matches replaced, no load failure, no crash |
| Pack files painted by category | Each colour appears only where expected: hero, Mono, horse, plants, interface, scenery |
| Port with the pack against PCSX2 with the pack, by eye | Same replaced textures in the title, gate, corridor and shrine |
| Without a pack: official build against this branch | No difference found. Same pauses and memory (`BENCHMARKS.md`). Screenshots of 60 shared frames differ as much as between two runs of this branch |

The five names only PCSX2 produced:

- `7142dff5b9fcf329`: the menu text. The port redraws it with its own button prompts and never replaces it.
- `2e2b6a65a1980d82`, `4e48212973751db9`, `da24890553aabee`: HUD gauge, frame and sword. The HUD did not appear in the
  port's scripted route. The offline test covers the three names.
- `d64b72be784893d-…-r64x0-…`: a CLAMP region, out of scope. PCSX2 v2.8.2 writes `r64x0` where the pack file has `r400000`.

### The six representative textures

Every name below was computed by the port, dumped by PCSX2 (except where noted) and exists in the pack.

| Type | PCSX2 name | Original | Pack file | Seen |
| --- | --- | --- | --- | --- |
| Character | `6af690ff9f6049d9-391d20936a03084-00001dd4` | 128x128, 3 levels | DDS 2048x2048, 12 levels | Hero's cloak |
| Scenery | `79cf25eb90746d08-c7f9e30e4f6d894f-00002214` | 256x256, 4 levels | DDS 4096x4096 | Shrine gate |
| Interface | `286053a6aa978cd3-47c729e967e441fe-00001e14` | 256x128 | PNG 2048x1024 | Title logo |
| Transparency | `98bba43e937b71a7-a2a6d174116854b4-00001994` | 64x64 | DDS 512x512 | Bush in the shrine |
| Indexed palette | `cf6c062a67fd4a1e-6d63a249d5f9f91a-00002214` | 256x256, 16 colours, 3 levels | DDS 1024x1024 | Horse's mane and tail |
| Variants | `afca14c52f262092` with palettes `ece8a7ed10e40881` and `ebceb3ef6db45944` | 128x128 | Two DDS 1024x1024 | Moss. PCSX2 dumped only the first palette |

`7f26606f76af4496` is a second variant case: 18 palettes, all replaced by the port and all dumped by PCSX2.

### Effective palettes

The research left 253 pack files whose palette is not stored on the disc. Of these, 96 appeared while the game ran,
because the game rewrites the palette: `2ab499b40405f153` 44 of 44, `51765e5c9b8efc4d` 35 of 36 and
`7f26606f76af4496` 17 of 17. The 61 files of `7d2da85cf38e5d8a` (`hw_waterfall_1`) stay unexplained: the route does not
visit the waterfall. `3d6eb4304ed14729`, `d5f32cf39b5f4f06` and `185faf140613ef5d` used other palettes than the pack's.

### Not tested

- Open world, waterfalls, combat, the 16 colossi, other cutscenes, the HUD and the pause menu.
- PSMT8 replacement in the game: 29 PSMT8 textures were seen, none is in the pack. Only the offline test covers it.
- Vulkan with a pack, the PAL edition, Linux, and the launcher.
- Region names, `0000` names, reading the pack from a ZIP, asynchronous loading.

## Loading and memory, 2026-12-31

USA disc, Windows, commit `87fa04d`, same pack and scripted route as above. Times and memory are in `BENCHMARKS.md`.

| Check | Result |
| --- | --- |
| `texture_mods`, `texture_stream` (new), `pcsx2_textures`, `async_builds`, `vulkan_desktop_render_worker` | Passed. `pcsx2_textures` ran without the disc vectors |
| Complete pack, OpenGL | 163 of 163 exact matches replaced, as in the proof of concept. No load failure, clean exit |
| Complete pack, Vulkan | The same 163, no load failure, clean exit |
| Budget of 96 MB, OpenGL | Clean exit. 63 textures replaced and 100 refused for lack of room, which kept the original. Peak working set of 648 MB |
| No pack, OpenGL | Clean exit, memory as before |
| Pictures of 24 moments against the proof of concept, by eye | Same textures, foliage and transparency. The runs are some frames apart, so pixels were not compared |

Codex reviewed the change twice. Its first review found that Metal refused every pack texture, that a texture reduced for
lack of room was never loaded again, and that packs with images smaller than the original stopped working. All three are
corrected; the Metal correction is only read, not compiled.

Not tested: Linux, Android and Metal builds, the PAL edition, native packs and `texture-map.json` in the game (only
`texture_mods` covers their loading), save states with a pack, and everything outside the scripted route.

## Coverage of the pack, 2027-01-01

USA disc, Windows, branch `codex/texture-pack-coverage` up to `e2aba9c`, complete pack. The counts are in
`COMPATIBILITY_REPORT.md`. Wander was taken to each place by `tools/qa/texture_tour.cpp`, linked into private builds only.
Other programs used the PC during most runs, so no speed is reported.

| Check | Result |
| --- | --- |
| 79 runs, some ten hours of play, 49 of them with the pack | No load failure. Three crashes, one of them without a pack, each when a sound device changed state (`KNOWN_ISSUES.md`) |
| The 16 colossi | Each arena visited with the pack. Time attacks were started against all 16, on OpenGL or Vulkan |
| 54 areas of the map, OpenGL with the pack | Visited from the ground or the air, pictures looked at |
| Map, pause menu, HUD, rewards, game over, ending | Seen with the pack. Four of the 16 game over faces |
| The ending with the pack, ten more times after the crash | No crash |
| Vulkan with the pack: twelve time attacks and three areas | 735 pack files used, no load failure, clean exits |
| Vulkan, pictures of the window in four scenes | Same textures as on OpenGL, among them the waterfall and the light beams |
| Animated palettes at the waterfall (area 46), same view, every third or fourth frame | See below |
| Staff names of the ending, with and without the pack | Missing before `e2aba9c`, in both cases. Now drawn, with the 62 glyph regions of the pack |
| `async_builds`, `pcsx2_textures` with the disc vectors, `texture_mods`, `texture_stream`, `vulkan_desktop_render_worker` | Passed |
| `test_texture_coverage.py`, `test_desktop_render_benchmark.py` | Passed |

### The waterfall

The spike is how much one picture differs, in the same direction, from the pictures before and after it, from 0 to 255.

| Version | Images replaced | Worst spike | Seen |
| --- | --- | --- | --- |
| No pack | 0 of 50 | 2.7 | Steady |
| Exact names only | 1 of 50 | 13.0 | The whole waterfall flashes once in each cycle |
| Phase rule | 50 of 50 | 3.0 | Steady, same grey, brighter than the original |

The same rule also serves one phase of the particle `e2e61433d29160dd`, next to 60 that match by name.

### Review

Codex reviewed `2c454c5`: six findings. Two reads past the end of very small textures were corrected in `f191b20` and the
others were accepted or documented. It had no credits left to review `f191b20`, `139b1a4` and `e2aba9c`; the streaming thread
(Claude) reviewed those, see "Integration of phases 4 and 6".

### Not tested

- Normal play from start to end, real fights and deaths. Nobody played: the test tool and scripted buttons did everything.
- The PAL edition, Linux, Android and macOS.
- Save states with a pack, and packs other than this one.

## Menu, sizes, disk cache and presets, 2026-12-31 and 2027-01-01

USA disc, Windows, Iris Xe, complete Sad Origami pack. Times and memory are in `BENCHMARKS.md`.

| Check | Result |
| --- | --- |
| `texture_cache` (new), `texture_stream`, `texture_mods`, `pcsx2_textures`, `host_menu_states`, `async_builds`, `vulkan_desktop_render_worker` | Passed |
| `test_graphics.py` and `test_recomplauncher.py` on Windows | 48 tests. Six errors, in cases that need Linux, the same as before this change |
| Each size from the original to the pack's own, cache empty and filled, OpenGL | 294 textures replaced in every run, none failed, clean exits |
| Switching during play, OpenGL and Vulkan, keys sent to the game's window | 1K, 512, 4K, pack off, pack on, reload and clear cache. No failure. The textures came back each time |
| Pictures of a scene with the pack on, off and on again, both renderers, by eye | The pack's textures, the originals, then the pack's again. Nothing missing |
| Presets in F1, both renderers | Custom, High, Custom after a change of resolution, Original. The automatic texture size followed |
| The complete pack installed from a ZIP of 3.8 GB, by the function behind the launcher's button | 1,203 of 1,203 files, same total size, chosen afterwards, nothing left behind. 155 s on a hard disk. A second install was refused |
| 256 MB limit, 4K, no background loading and preloading, changed together in F1, OpenGL | No crash. Textures went down to the limit and up to 182 kept the original for lack of room. Scenes stopped for up to 4 s, with an empty cache and other work on the PC. Preloading wrote 1.3 GB. Repeated after the merge with the cache filled: 0.5 s at worst, 58 to 60 FPS in most scenes, no failures counted. Textures already on screen stay, so memory reached 371 MB until the scene changed |
| Launcher's Textures page, English and Portuguese | Opened and captured. It found the pack and wrote the list the game reads |

With Vulkan the game's picture is not drawn behind the open F1 menu. That is how the port already worked.

Codex wrote the first version and Claude reviewed it. Codex then reviewed the result twice. The defects it found are corrected,
among them: the launcher removed the chosen texture size at every start, a changed pack folder could reuse another
pack's cache, and a ZIP was extracted inside the packs folder. One is left: the F10 development panel does not
show or reset the texture size with the presets.

After that, `codex/texture-pack-coverage` was merged in and textures waiting for memory stopped counting as failures.
Codex was not available for those two changes; the streaming thread (Claude) reviewed them, see below.

Not tested: PAL, Android, Linux and macOS builds, packs with `texture-map.json` in the game, the cost of
preloading on a quiet PC, a gamepad in the new page, colossus fights and save states while switching.

## Integration of phases 4 and 6, 2027-01-01

The streaming thread (Claude) read pull requests 2 and 3 of the fork whole, most carefully the commits Codex could not read, and built
and ran them apart from their authors. No serious defect was found. Codex took no part in this review.

| Check | Result |
| --- | --- |
| Functions behind the staff roll range | `0x0135EFB8` to `0x0135F9D8` holds exactly three functions: a glyph, a line and the roll. They draw nothing else |
| Coverage report, made again from the 79 logs | Same counts: 1,038 of 1,183 |
| The five native tests on `e36d2a0`, the seven on `4256fa0`, nine Python tests | Passed |
| `test_graphics.py` on the merged code, Windows | 42 tests. The same six errors, all in cases that need Linux |
| The route with the pack: OpenGL on `e36d2a0`, OpenGL and Vulkan on `4256fa0` | 277 textures replaced in each, no load failure, clean exits |
| Peak working set with the pack | 1,302 MB on `e36d2a0`. On `4256fa0`, with the automatic 1K limit: 861 MB on OpenGL, 760 MB on Vulkan |

**Pauses.** Most of these runs had isolated pauses of 1.4 to 2.4 s, and so did control runs without a pack, one of them on the proof
of concept build. The cause was the test PC: Windows kept detecting its external monitor again. Its log has 16 such moments during the
ten runs of that morning, 15 followed by a pause 2 to 4 s later and one after 7 s. The one run without any, on `579c1a7` with the pack and OpenGL, had no pause
above 83 ms after the first second (8,961 pictures, 99.9% within 33.3 ms). Check the DeviceSetupManager log before blaming the game.

### Codex review of the integrated branch

Codex then read `0a7ed72`, including `f191b20`, `139b1a4`, `e2aba9c` and the two merges, without running anything. It found nothing
serious and nothing lost in the merges. Four of its six findings are corrected: the key log missed results after a change of pack, a
texture waiting for memory was logged as `load_failed`, a texture loaded again at full size counted as replaced twice, and
`KNOWN_ISSUES.md` was wrong about the PAL edition.

The other two are in code that comes from upstream, for 4-bit textures one pixel wide. None of the 890 4-bit textures in
the logs of these runs reaches that width, in any level, so the code stays as it is.

Checked with the correction: `texture_stream` fails without it, the seven native tests pass, and one OpenGL run with 128 MB for
textures ended cleanly with no failure. In its log, 10 textures went from `waiting` to `replaced`. Codex
read the correction too, and its two small findings are included.

The streaming thread (Claude) then read `579c1a7` and built it apart: the seven native tests pass, and the route ran with the pack and
OpenGL with the normal budget (277 textures replaced) and with 128 MB. Clean exits and no load failure in both.

## Crash when Windows moves the sound, 2027-01-01

USA disc, OpenGL, Windows. The default output of the test PC is the HDMI sound of a TV that disappears and returns about
every two minutes. Each time, Windows moves the sound to the speakers and back. Three of some 80 earlier runs stopped with
0xC0000005 in such a second, in `AudioSes.dll` or in the heap.

`tools/qa/audio_reroute.c` opens the device the way raylib does and replays those notifications thousands of times.

| miniaudio | Runs of 20 s that ended cleanly |
| --- | --- |
| 0.11.21, bundled with raylib 5.5 | 0 of 6 |
| 0.11.21 with upstream `4c7021e5` (retry the reset) | 0 of 6 |
| 0.11.21 with upstream `017f8944` (release the buffer before stopping) | 6 of 6 |
| 0.11.26 with the guard, as shipped | 26 of 26, about 1,700 moves out and back |

| Other check | Result |
| --- | --- |
| `lost` mode: start after a failed move, 0.11.26 without the guard | Segmentation fault |
| The same with the guard | Refused: `Failed to start backend device` |
| `watch` mode with the shipped header through one real switch | The data callback went on running after it |
| Game relinked with the fix, scripted route without a pack, 912 s through 5 real switches off and on | No crash, clean exit |

Earlier versions of the tool left the real Windows notifications on while replaying. The crashes of 0.11.21 came within
seconds either way, but the fixed header then hung a few times, and once crashed without a recorded stack. Stacks of one
hang show the replay and a real notification in miniaudio at once; two hangs checked fell on a real switch. The tool now
mutes the real ones. That Windows never delivers two at once is an assumption.

### Independent review and integrated tree

The loading thread (Claude, did not write the fix) reviewed the whole change and found no defect. The header it generated
again from the untouched 0.11.26 was byte for byte the one of the build, and differs from upstream only by the guard.

| Check | Result |
| --- | --- |
| Review: `storm` 20 s, bundled 0.11.21 | Segmentation fault in 2 of 2 runs |
| Review: `storm` 20 s, fixed header | Clean exit in 6 of 6; `lost` refused as expected |
| Review: reference pack, fixed `libraylib.a`, OpenGL and Vulkan, one run each, two real switches in each | No crash, 277 replaced, no load failure; peak working set 863 and 757 MB |
| Merged tree: incremental build, seven native texture and menu tests, seven runtime tests of `windows.yml` | All pass |
| Merged tree: reference pack, shrine route, OpenGL, 154 s, real switches of the output during the run | Exit 0, 294 delivered, 0 failed, 0 dropped, peak working set 864 MB |

Not checked: whether the sound is audible after a switch in the game (the tests run muted), a PC without any output
left, a build from an empty directory, Linux, Android and macOS.

## Development package, 2027-01-01

Built from an empty directory at `67038f2` on Windows and packaged by `tools/windows/package.py`: 290 MB ZIP, new compiler
kit `21f2b164dabf3973b67164c0` with the corrected `libraylib.a`, no disc image, game file or pack texture inside. Tested
from a clean extraction by calling the launcher's own actions from the packaged Python, not by clicking its buttons.

| Step | Result |
| --- | --- |
| Choose the USA ISO | Validated and compiled in 905 s |
| Install the pack from its ZIP, no `texture-map.json` | 88 s, 1120 files, chosen by itself |
| Play, OpenGL, default settings, shrine route, muted hidden window | Exit 0, 293 delivered, 0 failed, 0 dropped, peak working set 874 MB |
| Frame rate | About 59 FPS; one drop with a 1.0 s stall at a real switch of the sound output |
| Open the launcher again | Disc ready to play, pack kept |

Not checked: mouse use of the file dialogs, a visible or full-screen game, sound, Vulkan with this package, another PC.

## Play test of the delivered folder, 2027-01-01

Same folder and build as above, opened with `Jogar.cmd` in a visible window, Play clicked in the launcher. Audio was
checked by reading the peak level of the game's own audio session on each output device; nothing was recorded.

The F1 menu and the fight were driven in a private test build: the delivered libraries relinked with
`tools/qa/texture_tour.cpp` and a scripted controller (`--wrap` of `readHostGamepad` and `EndDrawing`), with the
launcher's environment and a copy of the player folder.

| Check | Result |
| --- | --- |
| Sound on the delivered game, 4 real switches of the output by an HDMI TV | Moved to the laptop speakers and back each time, with signal on both; no crash |
| Time attack against the 1st colossus, F1 opened with Select+Start | Menu drawn over the fight |
| Controller in the menu: preset Medium, Textures page, every row down to Diagnostics | Worked |
| Pack switched to Original and back during the fight | Textures changed both ways; 0 failed, 0 dropped |
| Frame rate in the fight, Medium with the pack, no pictures taken | 27 of 29 windows of 5 s at 55 FPS or more; the dips (31 FPS at worst) were at TV switches |
| Opening cinematic with no input, delivered game and official 1.2.46 runtime, with and without the pack | 4 to 5 FPS in all of them |

Not checked: a physical controller, mouse and keyboard in the delivered window, what a person sees and hears, a fight
played by a person, save states while switching, Vulkan, the other 15 colossi with Medium.

## Slow opening, 2027-01-01

Reference PC, OpenGL, VSync on, preset Medium with the reference pack. Test builds relink the delivered libraries; the
delivered folder was not changed.

**Cause.** With VSync on, the window drew and swapped the same picture again at every refresh, and the Intel driver
(32.0.101.7095) kept a lock through each swap's vsync wait. Timing every GL call of the render thread showed unrelated
calls (`glBindFramebuffer`, `glBindTexture`, `glDrawArrays`, `glFenceSync`, `glClientWaitSync`) blocking about 16 ms each,
while the GPU was about 10% busy. The same scene ran at 60 FPS with VSync off. Effects, render scale, the frame queue and
the spare shared slot made no difference.

**Fix.** Windows now uses the Android path that does not swap an unchanged picture.

| Check | Before | After |
| --- | --- | --- |
| Opening with no input, windowed | 5 to 8 FPS | 59 to 60 FPS |
| Opening with no input, full screen | 7 to 8 FPS | 59 to 60 FPS |
| Same build with `SOTC_ANDROID_HOLD_REPEATS=0`, full screen | | 7 to 8 FPS |
| Scripted route through the menu into the game, full screen | 7 to 8 FPS in the opening, then 60 | 58 to 60 FPS throughout |
| VSync off, full screen | 60 FPS | 59 to 60 FPS |
| `frame_output.cpp` native test | | Passed |
| `desktop_input.cpp` native test, compiled on Windows with rumble stubs | Stops at the gamepad mapping assert | Same; passes with that assert skipped |

Screenshots of the game window showed the opening drawn correctly. The Codex review asked for two corrections, both
made: mouse speed no longer depends on the last drawn frame's time, and a screenshot key press is not held back.

Not checked: Vulkan, another GPU or PC, Linux, the F1 menu, a physical mouse or controller, what a person sees.

Installed afterwards in the delivered folder: `libps2_runtime.a` rebuilt from `6f9901b` and `game.exe` relinked with the
launcher's link line. Launcher opened through `Jogar.cmd` and showed "Ready to play"; `--play` (the Play button itself was
not clicked) reused the build without recompiling and ran the opening at 59 to 60 FPS after the first 5 s, with sound on.
The user's settings were left as before. Previous files are in `jogar/reserva-2027-01-01`.

## First session played by the owner, 2027-01-01

Delivered folder, opened with `Jogar.cmd` and played for about 5 minutes with the game's own opening, on the reference PC.
A read-only watcher followed the process, `last-game.log` and the saved settings.

| Check | Result |
| --- | --- |
| Launch from `Jogar.cmd` to the game window | About 20 s; pack recognised; closed normally |
| First 25 s | One 516 ms gap and dips to 40 FPS; the menu was being used and files were being read meanwhile |
| First minute | 59.6 FPS on average |
| Medium preset (owner's report and log) | Constant 60 FPS outside the menu, except for the stall below |
| F1 menu open (owner's report) | Frame rate drops a lot |
| Trying High and Ultra (render scale up to 4x) | 12 to 22 FPS while changing presets |
| About 4min35 | About 8 s of 250 to 350 ms gaps, down to 4 FPS, until the Windows software pacing took over; then 60 FPS |
| Picture and sound (owner) | Perfect |
| PS4 controller over Bluetooth (owner) | Apparently not recognised by the game |

Not checked: a fight, mouse and keyboard controls, a sound device switch during this session.

## Slow F1 menu and co-op, 2027-01-01

Reference PC, OpenGL, VSync on, fullscreen, preset Medium with the reference pack, opening with no input. F1 posted to
the test window at 25 s and 50 s.

| Build | Before the menu | Menu open, nothing changed | After closing |
|---|---|---|---|
| `6f9901b` | 57 to 61 FPS | 10 to 11 FPS | 60 FPS |
| `307ff6a` | 58 to 60 FPS | 59 to 60 FPS | 59 to 60 FPS, VSync back |

The owner's play test the same day stalled at 4 FPS for 8 s at 4 min 35 s. Its log shows co-op starting to host right
before, which kept the overlay flag up: the same path as the menu. Co-op itself was not run again (hosting would open a
network port and a firewall prompt). Not checked: Vulkan, another GPU or PC, Linux, Android, tearing by eye.

Installed in the delivered folder from `95bc8d9` (previous files in `jogar/reserva-2027-01-01-abertura`); the same menu
test on the installed `game.exe` kept 59 to 60 FPS with the menu open.

## DualShock 4 over Bluetooth without buttons, 2027-01-01

Owner's controller (054C:09CC), reference PC. GLFW listed it as `PS4 Controller` but no input arrived: it was sending HID
report `0x11`. The launcher opens pads through sdl2-compat over SDL 3.4.22, where
`SDL_JOYSTICK_ENHANCED_REPORTS` defaults to on.

After turning the controller off and on (report `0x01`), its own `gamepad.py` was run for 3 s:

| Launcher code | Report afterwards |
| --- | --- |
| With the hint set to `0` | `0x01` |
| Before the change | `0x11` |

The owner then played with the installed file: the controller worked, and the report stayed `0x01` while connected.

The controller dropped twice during that run (Windows logged `HidBth` event 2, out of range or not responding), with
its battery at 15%. The game sends nothing to a DirectInput pad (rumble goes through XInput only), so the battery or the
Bluetooth link are the likely causes; neither was confirmed.

Not checked: a charged battery, DualSense, USB.
