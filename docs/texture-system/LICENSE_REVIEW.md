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

## Fork release 1.2.4601

The ZIP is made by the upstream packager and holds the GPL-3.0 license, the port's source (`compiler/source`), the
sources of the CMake dependencies (`compiler/upstream`) and the notices (`compiler/licenses`). It also ships binaries
of MSYS2 packages: the release carries `third-party-sources.txt`, with the source package of each version listed in
`compiler/packages.txt` on repo.msys2.org. The Brazilian Portuguese patch `pt-BR.xdelta` is the file upstream ships;
the permission recorded in `README.md` was given to the original project.
