# License review

| Project | License found | Evidence | Reuse decision |
| --- | --- | --- | --- |
| ShadowOfTheColossusPC | GPL-3.0; launcher MIT | `LICENSE`, `tools/desktop/LICENSE` at the base commit | This fork keeps both |
| PS2Recomp (bundled) | GPL-3.0 | `PS2Recomp/LICENSE` | Already part of the port |
| PCSX2 | GPL-3.0-or-later (LGPL-3.0-or-later up to v2.0.0) | `RESEARCH_PCSX2.md`, section 11 | Compatible with GPL-3.0, but prefer an independent implementation |
| Awakening of Mono | GPL-3.0 | `RESEARCH_AWAKENING_OF_MONO.md`, section 2 | Reference only; do not copy code |
| Sad Origami texture pack | No license in `Credits.txt`. The author's product description was read on 2026-12-31: it names PCSX2, Android emulators and Awakening of Mono as compatible, and has no terms of use or redistribution | `RESEARCH_SAD_ORIGAMI.md`, `RESEARCH_AWAKENING_OF_MONO.md` section 6, the description supplied by the project owner | Never redistribute, embed or download it from the port |
| stb_dxt 1.13 | MIT or public domain | End of `stb_dxt.h`, nothings/stb commit `21866938` | Vendored unmodified in `PS2Recomp/ps2xRuntime/third_party/stb_dxt`, notice kept |
| miniaudio 0.11.26 | Public domain or MIT No Attribution | End of `miniaudio.h`, mackron/miniaudio commit `877ea4a` | Fetched by tag and compiled on Windows in place of the 0.11.21 that raylib bundles, with one guard added by `cmake/RaylibWindowsAudio.cmake` |
| xxHash 0.8.3 | BSD 2-Clause | `RESEARCH_PCSX2.md`, section 11 | Vendored unmodified in `PS2Recomp/ps2xRuntime/third_party/xxhash`, notice kept |
