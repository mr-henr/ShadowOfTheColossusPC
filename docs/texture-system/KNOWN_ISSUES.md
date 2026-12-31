# Known issues

- **Source build in a folder with spaces:** `windres` cannot start its own GCC, and the build stops at `utf8.rc`.
  Pass `-DCMAKE_RC_FLAGS="--preprocessor=gcc --preprocessor-arg=-E --preprocessor-arg=-xc --preprocessor-arg=-DRC_INVOKED"`.
- **Shell scripts with CRLF:** clone with `core.autocrlf=input`.
- **The original texture shows first:** a pack texture replaces it when its file is ready. On the test route the longest
  wait was 3.2 s, in a scene that asks for some 75 textures at once. An animated palette shows originals in its first cycle.
- **Not everything stays compressed:** BC2 and BC7 files without all their mipmaps, BC1 files with transparency and without
  mipmaps, PNG files and native packs become RGBA8. The reference pack has only BC3 and PNG files.
- **One large texture can exceed the upload limit of a frame:** it is not split. The longest hand-over was 10.5 ms, on Vulkan.
- **Metal has no texture budget** and receives RGBA8, as before.
- **A new texture limit applies to textures loaded after it.** Those already in memory keep their size until evicted.
- **Menu text is not replaced:** the port rewrites that texture with its own button prompts.
- **Ignored pack files:** 63 region names and 231 `0000` names. The log reports the total.
