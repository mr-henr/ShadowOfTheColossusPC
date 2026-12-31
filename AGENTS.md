# Agent instructions

This fork of [GenissonEmilio/ShadowOfTheColossusPC](https://github.com/GenissonEmilio/ShadowOfTheColossusPC)
adds automatic support for PCSX2 texture packs, without PCSX2, manual dumps or a
hand-made map. Existing documentation in `README.md` and `docs/` still applies.

## Before starting

1. Read `docs/texture-system/PROJECT_STATUS.md`, `TASK_BOARD.md` and `AGENT_HANDOFF.md`.
2. Run `git status` and `git worktree list`. Claim your task and its files in `TASK_BOARD.md`.
3. Work on your own branch and worktree. Two agents never edit the same module at once.

## Rules

- Branch from `integration/native-texture-support`. Never commit to `main`: it mirrors upstream.
- Make small commits. Never force push, rewrite history or discard someone else's changes.
- Never commit game data, disc images, BIOS files, texture packs, credentials or personal paths.
- Everything an agent creates (sessions, caches, temporary files, builds, port data) stays in the
  owner's two project folders, listed in the local, untracked `CLAUDE.md`. Load the local `env.sh`
  first and call Codex only through its `codexp` helper. Reading the existing sign-in is allowed;
  copying it is not. The owner decided on 2026-12-31 to keep that sign-in: do not ask for another.
  Codex still refreshes `models_cache.json` and a sandbox log in its own home folder. That folder
  serves other projects, so never clean it.
- Delete what this project generated once it has no further use. Never delete the owner's files.
- The original disc image, texture pack, BIOS and mods are read-only.
- Do not open a pull request against upstream without the owner's explicit approval.
- Do not copy code from another project before its entry in `LICENSE_REVIEW.md` allows it.
- When a texture match is uncertain or ambiguous, keep the original texture.
- Preserve the existing native packs, `texture-map.json` support and PAL behaviour.
- Code written by one agent is reviewed by a different one (Claude reviews Codex and vice versa).
- Report only tests that were actually run. Separate facts, hypotheses and limitations.
- Code, commits and documentation are in English. Talk to the owner in Brazilian Portuguese.

## After finishing

Add an entry to `AGENT_HANDOFF.md` with goal, findings, files and functions changed,
tests and results, problems, commit hash and next steps. Update `TASK_BOARD.md`.
