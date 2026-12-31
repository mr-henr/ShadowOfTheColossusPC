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
         index.find(key)            file path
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
- **Quality limit:** `SOTC_TEXTURE_MAX_SIZE` leaves out the levels above that size.
- **Retry:** a texture that was reduced or refused for lack of room is loaded again when there is twice as much.
- **Renderers:** OpenGL and Vulkan have compressed formats and the budget. Metal receives RGBA8 and has no budget.
- `Stream::setLimits()` changes the three limits while the game runs, for the future menu. Textures that are
  already loaded keep their size until they are evicted.
- `SOTC_TEXTURE_STREAM_LOG=1` prints the counters every 300 frames.

## Module

`game/overrides/sotc_pcsx2_textures.h`, header only like its neighbours.

| Function | Job |
| --- | --- |
| `parseName` | `TEX-CLUT-BITS` and `TEX-BITS` file names to a key. Everything else is rejected. |
| `buildIndex` | Walk the pack folder once, names only, no image is opened. |
| `makeKey` | Level 0 texels, palette and size to a key. |
| `formatName` | Key to PCSX2 name, for logs. |

`third_party` xxHash 0.8.3 (BSD-2, unmodified) provides XXH3-64.
GS block layouts come from the port's own `addrPSMCT32`, `addrPSMT8`, `addrPSMT4`.
No PCSX2 or Awakening of Mono code is used.

## Rules

- A match needs equal texel hash, palette hash, and PSM, TW and TH. Nothing approximate.
- The key uses level 0 only: the reference pack was made with mipmapping off.
- Files are indexed in sorted path order and the first file of a key wins, as in PCSX2
  on Windows (`Mods` sorts before `Texture Pack`). Duplicates are counted in the log.
- Any failure keeps the original texture.
- Existing native packs and `texture-map.json` keep their behaviour.

## Not in the proof of concept

| Item | Why |
| --- | --- |
| CLAMP region names (63 font glyphs) | Need composition over the full texture (`compose()` is ready for it) |
| `TEX-CLUT-0000-XXXX` names (231 files) | PCSX2 ignores them; enabling them needs visual validation |
| Launcher and menu | Phase 6. The pack is selected with `SOTC_TEXTURE_MOD_DIR` |
| Reading the pack from its ZIP | Later |

## Diagnostics

`SOTC_TEXTURE_KEY_LOG=<file>` writes one CSV row for each distinct key seen while the
game runs, with the effective palette. It works without a pack. It answers which
textures were observed, which matched, and which palettes the game really uses.
