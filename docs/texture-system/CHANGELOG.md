# Changelog of this fork

## Unreleased

- Added agent instructions and the texture system documentation structure.
- PCSX2 texture packs load from their file names, without `texture-map.json` (proof of concept, `SOTC_TEXTURE_MOD_DIR`).
- Texture packs load in the background, without stopping the game, and compressed textures stay compressed in memory.
- Texture memory has a limit: 1/16 of the PC's memory, from 512 MB to 4 GB, or `SOTC_TEXTURE_BUDGET_MB`.
- `SOTC_TEXTURE_MAX_SIZE` limits the texture size and `SOTC_TEXTURE_UPLOAD_MB` the data handed over in each frame.
- `SOTC_TEXTURE_KEY_LOG` records the textures and palettes a run uses.
