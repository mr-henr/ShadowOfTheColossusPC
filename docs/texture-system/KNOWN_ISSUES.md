# Known issues

- **Source build in a folder with spaces:** `windres` cannot start its own GCC, and the build stops at `utf8.rc`.
  Pass `-DCMAKE_RC_FLAGS="--preprocessor=gcc --preprocessor-arg=-E --preprocessor-arg=-xc --preprocessor-arg=-DRC_INVOKED"`.
- **Shell scripts with CRLF:** clone with `core.autocrlf=input`.
