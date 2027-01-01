# Architecture

Scope: identification (Phase 3) and loading (Phase 5). The menu and the launcher come later.

## Decision

Strategy A: compute the PCSX2 name of a texture while the game runs, and look it up
in an index of the pack's file names. No dump, no map file, no PCSX2.

Why at run time and not from the disc: the game rewrites palettes while it runs
(`texAnim`, `texScaleClutAlpha`), and the palette is part of the name.
See `RESEARCH_SOTC_PC.md` sections 4 and 5.

## Flow

```text
decodedTexture()                    unchanged: native key, GPU cache lookup
  texSource()                       level 0 texels, active palette, PSM, TW, TH
  decodeTexture(), uploadTexture()  the original is shown at once, as without a pack
  requestReplacement()              queues one job for this texture

stream worker (one thread, below normal priority)
  findReplacement()
    1. nativeEntries()              native id or texture-map.json, as before
    2. sotc_pcsx2_textures          only without a map, only after a miss in 1
         pcsx2Key(TexSource)        key = {XXH3 texels, XXH3 palette, bits}
         find(index, key, texels)   one file for the whole texture, else the regions of it
  loadEntry() / compose()           pack file to a TextureImage, or nothing

deliverTextures()                   game thread, before each beginFrame()
  uploadTextureImage()              replaces the original under the same id
```

The native key stays the GPU cache key. The PCSX2 key only selects a file.

## Loading and memory

- **Nothing of the pack runs in the game's frame** except the upload: hashing, the folder index,
  reading, mipmaps and compression are on the worker. Without a pack, no thread starts.
- **Blocks stay compressed.** BC1, BC2, BC3 and BC7 are uploaded as they are in the file, so there is no
  second loss, and a texture takes a quarter of its RGBA8 size. The port draws with the GS alpha scale
  (0x80 is opaque), which PCSX2 packs already use, so their blocks need no change. Native packs use the
  full scale and are converted to RGBA8, as is everything on a GPU or renderer without that format.
- **Missing mipmaps** are filtered from the smallest level in the file and compressed to BC3 (`stb_dxt`).
- **Per-frame upload limit:** `SOTC_TEXTURE_UPLOAD_MB`. One texture always passes, so nothing waits for ever.
- **Budget:** all textures together, `SOTC_TEXTURE_BUDGET_MB`. By default 1/16 of the PC's memory, from
  512 MB to 4 GB. Two things enforce it:
  - the worker leaves out the largest levels of a file that does not fit beside the textures in use;
  - the renderer evicts the least recently used textures, never one drawn in the last 120 frames. The game
    asks again for an evicted texture as it does for a new one.
- **Quality limit:** the menu's maximum texture size, or `SOTC_TEXTURE_MAX_SIZE`, leaves out the levels above that size
  and never enlarges. Automatic is the smallest power of two that covers 1.5 times the height drawn: 512 at 0.5x,
  1K up to 1.5x, 2K at 2.5x and 4K at 4x.
- **Retry:** a texture that was reduced or refused for lack of room is loaded again when there is twice as much.
- **Renderers:** OpenGL and Vulkan have compressed formats and the budget. Metal receives RGBA8 and has no budget.
- **Changes during play:** `applyTextures()` compares the choices of the menu with the pack in use. Another pack, size or a
  reload starts a new generation: jobs of the old one are dropped, the renderer discards its textures, and each is asked
  for again. The originals show meanwhile. Steps through a list are joined, so passing over a size does not load it.
- `SOTC_TEXTURE_STREAM_LOG=1` prints the counters every 300 frames.

## Disk cache

`game/overrides/sotc_texture_cache.h`. It keeps results that cost work, not copies of the pack: reduced images, missing
mipmaps, and PNG files after compression. A DDS with all its mipmaps is read from the pack at any size.

- **Place:** `<data>/textures/cache`, given by the launcher in `SOTC_TEXTURE_CACHE_DIR`. Without it there is no disk cache.
- **Limit:** 2 GB by default, from 1 to 16 GB or off. The oldest files go first.
- **Key:** XXH3-128 of the pack's folder, each file's path, size and time, the region, the size limit and the formats of the
  GPU. A changed file gives another key, so its old entry is never read again and leaves by age.
- **Safety:** only files with its own names (32 hexadecimal digits and `.sotctex`) are read, counted or deleted. An entry is
  written to a temporary name first. A damaged one is a miss.
- **Preloading** fills it with the whole pack while nothing else is waiting.

## Choices of the player

`texture_packs.{h,cpp}` in the runtime library stands between the F1 menu, the settings file and the game. The launcher
finds the packs in `<data>/textures/packs`, writes their list and gives its path in `SOTC_TEXTURE_PACKS`. The
launcher shares no code with the port (it is MIT).

The graphics presets (Low, Original, Medium, High, Ultra) leave the texture size on Automatic. Another size, like any other
change on the Graphics quality page, makes the preset Custom. Without a pack the size does not count.

## Module

`game/overrides/sotc_pcsx2_textures.h`, header only like its neighbours.

| Function | Job |
| --- | --- |
| `parseEntry` | File name to a key, and to a rectangle for region names. Everything else is rejected. |
| `buildIndex` | Walk the pack folder once, names only, no image is opened. |
| `find` | The file of a key. Without one, the region files whose texels are equal inside their rectangle. |
| `writePackReport` | One CSV row for each file: kind, name, indexed, duplicate or ignored. |
| `makeKey` | Level 0 texels, palette and size to a key. |
| `formatName` | Key to PCSX2 name, for logs. |

`third_party` xxHash 0.8.3 (BSD-2, unmodified) provides XXH3-64.
GS block layouts come from the port's own `addrPSMCT32`, `addrPSMT8`, `addrPSMT4`.
No PCSX2 or Awakening of Mono code is used.

## Rules

- A match needs equal texel hash, palette hash, and PSM, TW and TH. Nothing approximate, except the next rule.
- **Animated palettes** (`Cycles`): the game animates some textures by turning a range of palette entries, and the
  pack can hold the same animation made over another range. When the exact name is missing, the pack has every rotation
  of one such cycle, and the game's palette is a state of its own cycle, the pack image at the nearest phase is used.
  Two cycles that fit equally well are ambiguous and keep the original. The log says `cycle`, never `replaced`, and the
  report counts them apart. It covers 16-colour palettes that turn one entry at a time, and names no texture.
- The key uses level 0 only: the reference pack was made with mipmapping off.
- Files are indexed in sorted path order and the first file of a key wins, as in PCSX2
  on Windows (`Mods` sorts before `Texture Pack`). Duplicates are counted in the log.
- **Malformed names** (`TEX-CLUT-0000-XXXX`, 231 files of the reference pack): the last field is the low half
  of BITS, with a height that is eight times too large in some of them. The key is corrected, and a file with a
  regular name wins over it. PCSX2 ignores these names; they are safe here because the texel and palette hashes
  must still be equal.
- **Region names** (`-rXXXX-`, 63 files): PCSX2 hashes only the CLAMP rectangle. The port draws the whole texture,
  so it hashes that rectangle of the whole texture and pastes the file there. Two regions may share the one row
  or column that the bilinear filter reads. A larger overlap is ambiguous and both are dropped.
- Names with TEXA bits, sizes above 1024 or impossible rectangles are ignored.
- Any failure keeps the original texture.
- Existing native packs and `texture-map.json` keep their behaviour.

## Not done

| Item | Why |
| --- | --- |
| Reading the pack from its ZIP | Later |

## Diagnostics

**F1 > Textures > Diagnostics** shows the pack, replacements, failures, memory, cache and longest wait of the running game.

`SOTC_TEXTURE_KEY_LOG=<file>` writes one CSV row for each distinct key seen while the
game runs, with the effective palette. It works without a pack. It answers which
textures were observed, which matched, and which palettes the game really uses. With a pack, the
index is written next to it as `texture_pack.csv`. A row that uses several region files joins them with `|`,
and says `replaced` when at least one of them loaded.

`tools/texture_coverage.py --pack texture_pack.csv texture_keys.csv...` joins the pack and any number of runs.
It keeps four things apart: what the pack has, what the game showed, what a person looked at (`--validated`,
a CSV with `file,verdict`), and what is proven, which needs both a replacement in the game and that verdict.
`--json` and `--csv` write the report. `--map` writes an optional `texture-map.json` of the replacements that
were made; the port does not need it.

`tools/qa/texture_tour.cpp` is linked into a private test build only. It takes Wander to any arena or area,
because no scripted walk reaches them. It can also start a time attack (`fight`), mark a colossus dead and return to
the shrine (`win`), give a reward (`item`) and ask for the game over screen or the ending (`event`).
