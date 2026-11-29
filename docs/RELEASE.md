# Release Process

This document defines how milestone releases are prepared and published from the monorepo.

## Principles

- `develop` is the integration branch for day-to-day work.
- `main` is the protected release branch.
- `release_*` branches are temporary release staging branches created from `main`.
- CI/CD runs from the monorepo root and uses path-aware workflows.

## Branching Policy

1. Create feature branches from `develop`.
2. Merge back to `develop` via pull request.
3. Merge `develop` into `main` only via pull request.
4. Create `release_*` branches only from `main`.

## Release Naming Policy

- Release branches use `release_X.Y.Z_alpha.N` for alpha milestones and `release_X.Y.Z` for stable milestones.
- Canonical tags use `vX.Y.Z-alpha.N` for alpha milestones and `vX.Y.Z` for stable milestones.
- Do not create tags with a `release_` prefix.
- The canonical tag must point at the merged `main` release commit.

## CI Behavior

- Release workflows are triggered by `push` to `release_*` branches.
- Workflows live under root `.github/workflows/`.
- Path filters limit builds to affected subsystems.

## Recommended Manual Checks

- Before merging to `develop` or `main`, run a quick local sanity check when feasible for the touched subsystem.

## Milestone Flow

1. Teams complete and merge required work into `develop`.
2. Create a temporary `release_*` branch from `main`.
3. Apply release-only fixes and run the required release workflows.
4. Merge the release branch back to `main`.
5. Create the canonical release tag on the merged `main` commit.

## Post-Release Hygiene

This checklist is release-only. It is not part of normal bug-fix or feature missions.

1. Back-merge `main` into `develop` when the release includes changes not already present there.
2. Delete merged `codex/*` branches (remote and local).
3. Verify `origin/release_*` HEAD equals the canonical release tag commit when the branch remains available during closeout.

## Notes

- The monorepo release commit is the single source of truth for all project roots.
- Component-specific workflows should stay path-scoped, but release authority is branch-based, not repo-based.
