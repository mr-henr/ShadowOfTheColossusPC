# Known issues

- **Source build in a folder with spaces:** `windres` cannot start its own GCC, and the build stops at `utf8.rc`.
  Pass `-DCMAKE_RC_FLAGS="--preprocessor=gcc --preprocessor-arg=-E --preprocessor-arg=-xc --preprocessor-arg=-DRC_INVOKED"`. `tools/windows/package.py` calls `windres` itself and stops the same way: its call needs the same
  `--preprocessor` arguments.
- **Shell scripts with CRLF:** clone with `core.autocrlf=input`.
- **The original texture shows first:** a pack texture replaces it when its file is ready. On the test route the longest
  wait was 1.2 s at 4K, and 0.8 s with the disk cache filled, in a scene that asks for some 75 textures at once. An animated palette shows originals in its first cycle.
- **Not everything stays compressed:** BC2 and BC7 files without all their mipmaps, BC1 files with transparency and without
  mipmaps, PNG files and native packs become RGBA8. The reference pack has only BC3 and PNG files.
- **One large texture can exceed the upload limit of a frame:** it is not split. The longest hand-over was 45 ms, on
  Vulkan, with the PC shared with other programs, and 10.5 ms with the PC free.
- **Metal has no texture budget** and receives RGBA8, as before.
- **A new memory limit applies to textures loaded after it.** Another maximum size loads them all again.
- **Single pack from the environment:** a run with only `SOTC_TEXTURE_MOD_DIR` saves that pack over the player's choice.
- **Switching in a fight:** a colossus' death mask can miss one frame after a switch.
- **Sound after a failed move (Windows):** if Windows moves the sound and the new output cannot be opened, the game now
  goes on without crashing but can stay silent until it is restarted
  ([miniaudio 1194](https://github.com/mackron/miniaudio/issues/1194)). Provoked only in the test tool. Linux, Android
  and macOS keep the miniaudio 0.11.21 that raylib bundles; the crash was a WASAPI one, and they were not tested.
- **Two sound notifications at once (Windows):** miniaudio does not protect all of its rerouting against that, also in
  0.11.26. It assumes Windows delivers one at a time. Only the test tool has produced the overlap.
- **Compiler kit older than the sound crash fix:** a published kit still holds the `libraylib.a` that can crash. The
  release that carries the fix must build a fresh kit.
- **The pause on a sound switch is still there:** the fix stops the crash, not the pause. With the reference pack, each
  real switch of the test PC cost up to 1.0 to 1.5 s, not split between the sound library and Windows.
- **Endless loading in the test tool:** the game can stay on the loading screen after a game over forced outside a fight, and
  when the tool jumps from area 12 to area 18. Both happen with and without a pack. Not seen outside the tool.
- **The test tool can flood the log near a colossus:** when `texture_tour` moves Wander closer (more than 60 units away),
  its ground search can make the game jump to `0x1e0fd0`, which is not code, thousands of times. Not seen without the tool.
- **Held pictures (Windows):** the window no longer swaps an unchanged picture, because an Intel driver stalled the
  render thread through each repeat. Checked only with OpenGL on the reference PC. `SOTC_ANDROID_HOLD_REPEATS=0` brings
  the repeats back. The same driver wait can still cost up to one refresh per new picture. While something is drawn
  over the picture (F1 menu, co-op, messages) the window paces itself with VSync off, which could tear in a display
  mode that bypasses the Windows compositor.
- **Some hints say something else with the reference pack:** its author rewrote the sheets with the tutorial hints
  (`9481ab44c0c43f9f`, `ae922d4b9ab32f10`) and left several lines out, so those hints are blank or say another thing.
- **Button prompts are not replaced:** the port draws its own in the game's text textures.
- **The waterfall is brighter with the reference pack:** its images are denser than the original. The colour does not change.
- **PAL edition:** the launcher and the pack importer refuse packs there, and neither the GS compatibility renderer nor
  the native renderer replaces textures with that disc. Not tested, because it needs a European disc; how many names of the
  reference pack match that edition is unknown.
- **Bluetooth PlayStation controller switched by another program (Windows):** once any program turns on the enhanced
  reports (the launcher no longer does), the game sees the controller but gets no input until it is turned off and on.
  Steam and browsers are likely to do it (not tested). The game reads DirectInput only and does not parse report 0x11.
- **A stray "V" after "Câmera Horizontal" and "Mira Horizontal" (Brazilian Portuguese, native renderer):** not from our
  menu. The translation's layout cuts the word "Horizontal" 80 pixels wide from u = 184, 8 past the edge of its 256-pixel
  picture. The game asks for CLAMP on these sprites (`spriteInitObject`, `0x010a1d50`), which leaves those 8 pixels blank.
  The native renderer ignores that request for 2D sprites and repeats the picture, so they show the "V" that starts the
  row ("Vibração"). The same code is in 1.2.46. Found by reading the disc data, the game's code and the renderer; not
  compared in the running game yet. Fix built on `fix/menu-sprite-clamp`, not merged: it still needs the
  check in the running game.
