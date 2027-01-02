# Task board

| Task | Owner | Branch / files | State |
| --- | --- | --- | --- |
| Phase 0: tools, fork, documentation, baseline build and benchmark | Claude (preparation) | `integration/native-texture-support` | Done |
| Research: PCSX2 texture identifiers | Research thread | `RESEARCH_PCSX2.md` | Done, imported |
| Research: port texture pipeline | Research thread | `RESEARCH_SOTC_PC.md` | Done, imported |
| Research: Awakening of Mono | Research thread | `RESEARCH_AWAKENING_OF_MONO.md` | Done, imported |
| Research: Sad Origami pack and USA disc | Research thread | `RESEARCH_SAD_ORIGAMI.md` | Done, imported |
| Comparative analysis and architecture (proof of concept scope) | Proof of concept thread | `COMPARATIVE_ANALYSIS.md`, `ARCHITECTURE.md` | Done |
| Proof of concept | Proof of concept thread (Codex wrote the module, Claude reviewed and tested) | `feature/texture-identification` | Done, integrated |
| Phase 5, loading and memory | Streaming thread (Codex wrote it, Claude reviewed, corrected and tested) | `codex/texture-streaming`: renderers, `sotc_texture_stream.h`, `sotc_texture_mods.h`, `sotc_texture_dds.h`, `requestReplacement` in `sotc_native.cpp` | Done, integrated |
| Phase 4, coverage of the pack | Coverage thread | `codex/texture-pack-coverage`: `sotc_pcsx2_textures.h`, `findReplacement` in `sotc_native.cpp`, `tools/texture_coverage.py`, `tools/qa` | Done, integrated |
| Phase 6, menu, quality limits and disk cache | Menu thread (Codex writes it, Claude reviews and tests) | `codex/texture-menu`: `texture_packs.*`, `host_menu.cpp`, `sotc_texture_stream.h`, `sotc_texture_mods.h`, `sotc_texture_cache.h`, pack selection in `sotc_native.cpp`, `discardTextures` in the renderers, `tools/desktop` | Done, integrated |
| Crash with sound devices | Audio crash thread (Claude wrote it) | `claude/audio-device-crash`: `ps2xRuntime/CMakeLists.txt`, `tools/qa/audio_reroute.c` | Done, integrated |
| Slow menu and co-op | Opening thread (Claude wrote it, Codex reviewed) | `claude/overlay-vsync-stall`: `ps2_runtime.cpp`, `desktop_video.cpp`, `desktop_frame_pacing.h` | Done |
| Slow opening cinematic | Opening thread (Claude wrote it, Codex reviewed) | `claude/vsync-render-stall`: window loop in `ps2_runtime.cpp`, `desktop_input.cpp`, `achievements.*`, `tests/native/desktop_input.cpp` | Done |

## Waiting for GenissonEmilio's approval

- **Settings inside the game's own menus** (idea of the fork's owner, 2026-12-31; do not start before the port's author agrees): replace the F1 menu with
  settings reached from the title menu and from the pause menu, looking as if they were part of the original game.
  - Title menu: feasible on the USA edition. The LAN co-op work already adds a Multiplayer item with its own pages there, with the game's lettering
    (`sotc_coop_title.h`, `sotc_title_lettering.h`, `docs/TITLE-MENU-MULTIPLAYER.md`). The same way fits a settings item.
  - Pause menu: not studied. The PAL edition would need its own addresses.
  - The options do not depend on the F1 screen: the values live in `texture_packs.h`, `native_tuning.h` and `hostmenu::settings()`, and
    `valueText`/`change` in `host_menu.cpp` hold the rules apart from the drawing. Those two would move to a shared file when there is a second screen.
  - F1 would still be needed where the game's menus cannot be reached, such as Android and videos.
  - Reminder: when the texture work is finished, remind the fork's owner to talk to GenissonEmilio about this idea. Suggested proposal: add the
    built-in menu first and keep F1 as an alternative until the new one is complete.
