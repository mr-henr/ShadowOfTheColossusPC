# Comparative analysis

Sources: the four `RESEARCH_*.md` files, which cite code lines and commits. Read from
code and from offline checks against the USA disc. `TEST_REPORT.md` has the later checks in a running game.

| | PCSX2 | ShadowOfTheColossusPC | Awakening of Mono |
| --- | --- | --- | --- |
| Texture identity | Texel hash, palette hash, optional region, format bits | Content hash of all levels, palette and format | Same names as PCSX2 |
| Hash | XXH3-64 | Own 58-bit FNV-like mix | XXH3-64 |
| Input data | GS memory blocks, level 0 (plus mipmaps with `HWMipmap`) | `NTO2` resource in game RAM | `NTO2` resource of the PAL disc |
| Palette | Active CLUT, 16 or 256 colours | Active CLUT, part of the same hash | CLUT of the draw |
| Source formats | All GS formats | PSMCT32, PSMT8, PSMT4 | PSMCT32, PSMT8, PSMT4 |
| Automatic replacement | Yes, by file name | Only by native id or an imported map | Yes, by PCSX2 file name |
| Pack formats | PNG, DDS (BC1, BC2, BC3, BC7, RGBA) | PNG, DDS (BC1, BC2, BC3, BC7) | PNG, DDS |
| GPU format | Keeps BC | Always RGBA8 | Keeps BC, ASTC on phones |
| Memory limit | None for decoded files | None by default on desktop | 2048 MB for packs by default |
| Asynchronous loading | Yes, original shown meanwhile | Off by default on desktop; a pending texture is not drawn | Prepared copies, see its research file |
| Sad Origami pack | Reference | 1,106 of 1,203 identifiers reproduced offline | Declared by the project for the PAL pack |
| Regions | Any | USA; packs disabled for PAL by the launcher | PAL only |
| License | GPL-3.0+ | GPL-3.0, launcher MIT | GPL-3.0 |

## Conclusion

The port already holds every input of a PCSX2 name at the point where it loads a
replacement. Computing the name there removes the manual step without changing the
renderer. This is Strategy A. Strategies B and C are not needed for textures drawn from
`NTO2` resources.
