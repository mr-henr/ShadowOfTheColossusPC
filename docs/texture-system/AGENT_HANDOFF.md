# Agent handoff

Newest entry first. Each entry: goal, findings, files and functions, tests and results, problems, commit, next steps.

## 2026-12-31: phase 0, preparation

- **Goal:** tools, fork, documentation, baseline build and benchmark.
- **Findings:** a runtime change does not need the 26-minute preparation. Rebuild the runtime, then relink the
  compiled game objects in seconds. Changes to generated game code still need a new preparation.
- **How to build:** the local workspace has the scripts. Load `tools/env.sh` in Git Bash, then:
  1. `ucrt "bash '$SOTC_ROOT_W/tools/build-port.sh' '<worktree>' '<build dir>' 4"` runs the CI configure and build.
     The full build took about 20 minutes on this PC. Use one build folder per worktree.
  2. `bash "$SOTC_ROOT/tools/link-game.sh" '<build dir>' '<output>/game.exe'` links the game.
  3. `python tools/desktop_render_benchmark.py --game '<output>/game.exe' ...` runs it. See `BENCHMARKS.md`.
- **Files changed:** documentation only.
- **Tests and results:** `TEST_REPORT.md` and `BENCHMARKS.md`.
- **Problems:** `KNOWN_ISSUES.md`.
- **Next steps:** proof of concept, then the comparative analysis and architecture. Measure higher internal resolutions
  before judging the cost of 4K textures.
