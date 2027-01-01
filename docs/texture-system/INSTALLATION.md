# Installation

The fork publishes no release. A development package is built with the upstream packager, `tools/windows/package.py`,
after the configure and build steps of `.github/workflows/windows.yml`; that makes a new compiler kit with this branch's
runtime and libraries. The package keeps its data in `data` next to the launcher. The launcher's update check looks at
the upstream releases, and installing one replaces the fork: start with `--no-update-check`.

With a build of this branch:

1. Start the launcher and prepare the game from your USA disc, as in the port's README.
2. Open **Textures**. **Install ZIP…** installs a PCSX2 pack, or **Open packs folder** opens `textures/packs` for
   a pack already extracted. No dumps, no `texture-map.json` and no PCSX2 are needed.
3. Choose the pack there, or during play in **F1 > Textures**.
4. Choose a preset in **F1 > Graphics quality**. On an Iris Xe, Medium kept 60 FPS with the pack on.

The disk cache is in `textures/cache` of the same data folder. **Clear cache** empties it.
