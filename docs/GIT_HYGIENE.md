# Git Workspace Hygiene

This document defines a strict but non-destructive hygiene policy for human developers and AI agents.

## Goal

Keep `git status` predictable after each mission without risking accidental loss of important code changes.

## End-State Contract

At mission end:

1. Important changes are tracked and staged or committed.
2. Temporary outputs exist only under documented ignored paths.
3. The monorepo has no unexplained leftovers.

## Mandatory Checks

Run before saying "done":

```bash
./LaViCDeploy/scripts/dev/finish-check.sh --scope changed
```

## Non-Destructive Rule

- Never use broad cleanup (`git clean -fdx`, `git reset --hard`) unless explicitly requested.
- Cleanup scripts should remove only known generated paths.
- Untracked source-like files are never auto-deleted.

## .gitignore Governance

When adding ignore patterns:

1. Target repeatable generated artifacts, not one-off filenames.
2. Scope the pattern as narrowly as possible.
3. Do not hide source or config files.
4. Add a short comment when the pattern intent is not obvious.
5. Prefer cleanup guidance over new ignore rules when the artifact is one-time noise.

## Current Runtime And Generated Path Allowlist

- Monorepo root:
  - none by default
- Runtime root (outside the repo):
  - `${LAVIC_RUNTIME_ROOT:-$HOME/.lavic/runtime}/dev-state/`
  - `${LAVIC_RUNTIME_ROOT:-$HOME/.lavic/runtime}/serviceData/`
- `LaViCDeploy`:
  - `.env.dev`
- `LaViC3DWEB`:
  - `node_modules/`
  - `dist/`, `dist-ssr/`
  - tool logs (`*.log`, npm/yarn/pnpm debug logs)
- `LaViCServiceRemix`:
  - Maven `target/` outputs
- `gaeactor-build`:
  - `3rd/`, `build_*/`, `build_bin/`, `deploy_bin/`, `dist/`

## Rollout Plan

1. Keep generation paths centralized in scripts.
2. Periodically run the mandatory checks after startup and shutdown flows.
3. If new recurring artifacts appear, update:
   - script output location first
   - then the narrowest possible `.gitignore` pattern
4. Record rationale in commit history so the ignore helps all users.
