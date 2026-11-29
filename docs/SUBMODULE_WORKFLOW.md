# Monorepo Workflow

This file keeps its historical filename for compatibility, but the repository is now a single monorepo.

## Daily Developer Workflow

1. Create or switch to a feature branch from `develop`.
2. Work directly in the project directories that are in scope.
3. Run the relevant local checks for the changed subsystem.
4. Run `./LaViCDeploy/scripts/dev/finish-check.sh --scope changed` before declaring the task complete.
5. Open a pull request back to `develop`.

## Release Workflow

1. Merge approved feature work into `develop`.
2. When a release window opens, cut `release_*` from `main`.
3. Apply release-only fixes on the release branch if needed.
4. Merge the release branch back into `main`.
5. Tag the merged `main` commit with the canonical release tag.
6. Back-merge release changes into `develop` when needed.

## Working Rules

- There are no submodule pointer updates in this repo.
- Do not add nested Git repositories under project roots.
- Keep generated outputs in ignored paths and runtime roots, not in tracked source directories.
- Prefer path-scoped CI and validation over repo-splitting workarounds.
