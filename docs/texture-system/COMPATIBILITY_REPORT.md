# Compatibility report

Sad Origami pack, USA disc, Windows, 2027-01-01. Made with `tools/texture_coverage.py` from the logs of 79 test runs.
Full coverage is **not** claimed: 127 files of the pack never appeared in the game.

## The four levels

| Level | Question | Result |
| --- | --- | --- |
| 1. The pack | What can be looked up? | 1,203 images: 908 regular names, 231 malformed, 63 regions, 1 broken name. 1,183 unique, 19 duplicates |
| 2. The game | What did the game ask for? | 1,056 files seen, 1,038 replaced by their exact name, 17 more by animation phase, 0 load failures |
| 3. By eye | Is it the right picture? | 1,055 files compared with the original, 0 wrong |
| 4. Proven | Replaced in the game and right | 1,038 of 1,183 (87.7%) by exact name. The 17 by phase are counted apart |

Level 3 compares each pack image with the game's texture, side by side, and the scenes in screenshots. It was done by the
agents, not by a player.

## By group

| Group | Files | Replaced by name | By phase | Not seen |
| --- | --- | --- | --- | --- |
| Characters | 138 | 137 | | 1 |
| Colossi | 215 | 205 | | 10 |
| Items | 11 | 9 | | 2 |
| UI/Icons | 49 | 26 | | 23 |
| UI/Map | 3 | 3 | | |
| UI/Screens | 33 | 21 | | 12 |
| UI/Subtitles | 29 | 11 | | 18 |
| UI/UI, with the credits font | 77 | 73 | | 4 |
| World | 628 | 553 | 17 | 58 |

## What did not appear

| Files | What they are | Why |
| --- | --- | --- |
| 44 | Waterfall `7d2da85cf38e5d8a` | The same animation with palettes the USA disc did not use in any run. The 50 phases it uses are all replaced, by 18 files |
| 23 | Icons: weapons, crosshair, buttons, map marks | The port draws its own button prompts. The others need items or situations no test reached |
| 18 | Hints, item descriptions and "The End" | Situations no test reached |
| 12 | Faces of the game over screen | Shown only when Wander dies in the fight. Four were reached |
| 4 | Text sheets: memory card, options, progressive scan | Situations no test reached |
| 26 | Colossi, world, items and one soldier | Not explained one by one. Nine are palettes of Kuromori's texture `71f89b0f4f54a1a2` |

## Textures of the game

| Item | Count |
| --- | --- |
| Distinct textures and palettes seen | 5,669 |
| Without any file in the pack | 3,127 |
| In the pack only with another palette | 1,514, mostly steps of animated palettes. The original stays |
| Ambiguous matches | Not counted by the log. Two regions that overlap, or two cycles that fit equally, keep the original |

## Loading

From the log of the longest Vulkan run (`v1`, eight fights): 731 images loaded, 0 failed, 0 dropped, 0 reduced for lack of
room, 913 MB of textures held at most under a limit of 1,004 MB. Over the whole test the process never took more than
2.2 GB. The cache has no hit counter, so no hit rate is given. Times are not reported, because other programs used the PC.

## Not covered

- **PAL edition:** not tested, no disc. See `KNOWN_ISSUES.md`.
- **The GS compatibility renderer** never uses packs.
- Linux, Android and macOS.
