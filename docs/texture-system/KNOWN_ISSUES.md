# Known issues

- **Source build in a folder with spaces:** `windres` cannot start its own GCC, and the build stops at `utf8.rc`.
  Pass `-DCMAKE_RC_FLAGS="--preprocessor=gcc --preprocessor-arg=-E --preprocessor-arg=-xc --preprocessor-arg=-DRC_INVOKED"`.
- **Shell scripts with CRLF:** clone with `core.autocrlf=input`.
- **Stutter when a pack texture loads (proof of concept):** files are decoded in the game's frame. The longest pause was
  3.9 s at 1x, against 0.3 s without a pack. Asynchronous loading is Phase 5.
- **Memory with the complete pack (proof of concept):** peak working set of 2.9 GB, against 0.6 GB. Textures are expanded
  to RGBA8 instead of staying compressed. Phase 5.
- **Menu text is not replaced:** the port rewrites that texture with its own button prompts.
- **Ignored pack files:** 63 region names and 231 `0000` names. The log reports the total.
