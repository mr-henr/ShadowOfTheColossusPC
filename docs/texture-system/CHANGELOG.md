# Changelog of this fork

## Unreleased

- Took the original's keep-awake change (`c1b5bf2`): the PC no longer sleeps while the game is open.
- Menu sprites no longer show the other side of their picture at the edge: no stray "V" in the Portuguese options, and no
  hairline cuts in the title.
- Textures paired with PCSX2 dumps by an earlier launcher stay, and packs made of symbolic links are found again.
- The launcher and RecompLauncher look for updates in this fork, so an original release does not replace it.
- Windows: a PlayStation controller over Bluetooth is no longer left without buttons in the game by the launcher.
- Windows: the opening no longer drops to 5 FPS with VSync on with an Intel driver.
- Windows: the F1 menu and co-op sessions no longer drop the game to 10 FPS or less with that driver.
- Windows: the game no longer crashes when the sound moves to another output, such as an HDMI TV turning off and on.
- Added agent instructions and the texture system documentation structure.
- PCSX2 texture packs load from their file names, without `texture-map.json` (proof of concept, `SOTC_TEXTURE_MOD_DIR`).
- Texture packs load in the background, without stopping the game, and compressed textures stay compressed in memory.
- Texture memory has a limit: 1/16 of the PC's memory, from 512 MB to 4 GB, or `SOTC_TEXTURE_BUDGET_MB`.
- `SOTC_TEXTURE_MAX_SIZE` limits the texture size and `SOTC_TEXTURE_UPLOAD_MB` the data handed over in each frame.
- The 231 `0000` names and the 63 font and icon regions of the Sad Origami pack are used too.
- `tools/texture_coverage.py` reports what a pack covers, and can export the matches as a `texture-map.json`.
- F1 has a Textures page: pack, maximum size, memory limit, background loading, disk cache, preloading, reload and
  diagnostics. Everything changes during play.
- The launcher finds packs in `textures/packs` and installs them from a ZIP.
- Reduced and compressed textures are kept in a disk cache with a size limit.
- The graphics presets are Low, Original, Medium, High and Ultra, and include the size of pack textures. Settings of
  earlier versions keep their values.
- `SOTC_TEXTURE_KEY_LOG` records the textures and palettes a run uses.
- Animated palettes use the pack image at the same point of the animation, so the waterfall is replaced and does not flash.
- The staff names of the ending are drawn in the USA edition, with or without a pack.
