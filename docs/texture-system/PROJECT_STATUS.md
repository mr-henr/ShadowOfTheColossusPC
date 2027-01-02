# Project status

Updated: 2027-01-02. **Upstream merged the fork's work** (pull request 217, with the in-game settings) on 2027-01-02. Phases 0 to 6 done: the pack loads by file name, in the background, with known coverage
(`COMPATIBILITY_REPORT.md`), and is chosen in the menu and the launcher, with sizes, presets and a disk cache. Full validation
by a player and the PAL edition are not done.

| Item | Value |
| --- | --- |
| Upstream | https://github.com/GenissonEmilio/ShadowOfTheColossusPC |
| Fork | https://github.com/mr-henr/ShadowOfTheColossusPC |
| Base commit | `b06394888d0b4c906f7034771782749ea8fd6231` (tag `v1.2.46`, 2026-12-30) |
| Last upstream commit taken | `d2e6376` (2027-01-02, after `v1.2.46`, not in a release) |
| Upstream `main` | `ea21a0f`: pull request 217 (`6ea799e`) and its follow-up 218, neither released yet. The fork has not taken 218 |
| Integration branch | `integration/native-texture-support` |
| Upstream license | GPL-3.0 (launcher under `tools/desktop`: MIT) |

## Why this is the official repository

- It is not a GitHub fork, and it is owned by GenissonEmilio, the developer named by the project owner.
- Its releases (up to v1.2.46) are published by the same account, with SHA-256 files.
- The README credits its own upstream, HenryKun55/celosia, and links the developer's store pages.
- Similarly named projects are different: AjncSystem/ShadowOfTheColossus-PC ports the PS4 remake,
  and awakening-of-mono/awakening-of-mono is a separate PS2 port.

## Known facts for the next phases

- The port already loads PCSX2 packs through `texture-map.json`. Building that map
  needs dumps from both PCSX2 and the port. Removing that step is the goal of this fork.
- `SOTC_DATA_DIR` or `--data-dir` moves saves, settings and the compiled game out of `%LOCALAPPDATA%`.
