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
| Phase 5, loading and memory | Streaming thread (Codex wrote it, Claude reviewed, corrected and tested) | `codex/texture-streaming`: renderers, `sotc_texture_stream.h`, `sotc_texture_mods.h`, `sotc_texture_dds.h`, `requestReplacement` in `sotc_native.cpp` | In review |
| Phase 4, coverage of the pack | Coverage thread | `codex/texture-pack-coverage`: `sotc_pcsx2_textures.h`, `findReplacement` in `sotc_native.cpp`, `tools/texture_coverage.py`, `tools/qa` | In review |
| Phase 6, menu and launcher | Menu thread | `codex/texture-menu` | In review, after phase 4 |
| Crash with sound devices | Unassigned | `KNOWN_ISSUES.md` | Ready |
