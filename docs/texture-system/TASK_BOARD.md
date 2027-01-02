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
| Settings in the game's own Options screen | In-game settings thread (Claude wrote it, Codex reviewed) | `feature/in-game-settings`, on top of `feature/pcsx2-texture-packs`: `sotc_game_settings.h`, `sotc_menu_font.h`, `game_settings.h`, `host_menu.cpp`, a hook in `sotc_native.cpp` | Done, merged upstream in pull request 217 (2027-01-02) |

The fork's owner decided on 2027-01-02 to build the in-game settings before talking to GenissonEmilio, in a branch of their own, so that the port's
author can take the texture packs with or without them. F1 stays. The PAL edition would need its own addresses.
