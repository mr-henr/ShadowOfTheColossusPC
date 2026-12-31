# Architecture

Scope: the proof of concept (Phase 3). The complete system (cache, asynchronous
loading, quality, menu, launcher) is designed after the proof of concept passes.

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
  applyReplacement()
    1. loadReplacement()            unchanged: native id or texture-map.json
    2. sotc_pcsx2_textures          only without a map, only after a miss in 1
         identify(TexSource)        key = {XXH3 texels, XXH3 palette, bits}
         index.find(key)            file path
         load() / loadDds()         existing loaders, GS alpha scale
    3. false                        the original texture is decoded
```

The native key stays the GPU cache key. The PCSX2 key only selects a file.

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
| CLAMP region names (63 font glyphs) | Need composition over the full texture |
| `TEX-CLUT-0000-XXXX` names (231 files) | PCSX2 ignores them; enabling them needs visual validation |
| Asynchronous loading, memory budget, BC upload, quality limit | Phase 5 |
| Launcher and menu | Phase 6. The pack is selected with `SOTC_TEXTURE_MOD_DIR` |
| Reading the pack from its ZIP | Later |

## Diagnostics

`SOTC_TEXTURE_KEY_LOG=<file>` writes one CSV row for each distinct key seen while the
game runs, with the effective palette. It works without a pack. It answers which
textures were observed, which matched, and which palettes the game really uses.
