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

## Commits, branches and releases

Follow GenissonEmilio's conventions, taken from the upstream history up to v1.2.46.

- **Subject:** English, imperative, capitalized, no final period, about 55 characters and at most 72.
  Say what changes for the player or the code: `Keep animated palettes matched to their pack files`.
  No `feat:` or `fix:` prefix. A platform or feature name may lead: `Android: ...`, `Co-op: ...`.
- **Body:** optional, wrapped at about 76 columns. Explain the cause and the effect, with measurements
  when there are any. Keep the `Co-Authored-By` trailer when an agent wrote the change.
- **Branches:** `claude/<topic>` or `codex/<topic>`, by the agent that writes the code, in short
  kebab-case. `integration/native-texture-support` is the only exception. Branches published before
  this rule keep their names.
- **Merging:** a merge commit for each topic branch. Do not squash or rebase published work.
  Topic branches reach `integration/native-texture-support` through a pull request inside the fork. GitHub
  suggests upstream as the base: always pass and check `mr-henr/ShadowOfTheColossusPC` (owner, 2026-12-31).
  Merge it with `git merge --no-ff` and push, not with the site's button, which signs the commit with the
  owner's personal e-mail address. Use GitHub's message, `Merge pull request #N from mr-henr/<branch>`.
- **Pull requests:** what changes, measurements, what was checked and what was not checked.
- **Versions:** a `claude/bump-X.Y.Z` branch with one commit, `Version X.Y.Z`, that edits only
  `VERSION` in `tools/desktop/model.py`. The tag is `vX.Y.Z`. Do not bump it without the owner's approval.
- **Release notes:** titled `Colossus vX.Y.Z`, with `## Português` first and `## English` second.
  Each bullet starts with a bold topic, describes the effect for the player and ends with `(#PR)`.
  Upstream has no changelog file: `docs/texture-system/CHANGELOG.md` only feeds these notes.

## After finishing

Add an entry to `AGENT_HANDOFF.md` with goal, findings, files and functions changed,
tests and results, problems, commit hash and next steps. Update `TASK_BOARD.md`.
