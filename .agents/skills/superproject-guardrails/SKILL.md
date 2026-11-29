---
name: superproject-guardrails
description: Legacy alias for monorepo release-governance guardrails. Use when a task touches branch or release policy and the old superproject skill name is still referenced.
---

# Release Guardrails

## Overview

This repository is now a monorepo. The old submodule-pointer guardrails no longer apply.
Use this skill only as a legacy alias for branch and release-governance reminders.

## Workflow

1. Work on a feature branch from `develop` for normal code changes.
2. Make changes directly in the affected monorepo directories.
3. If the task requires release branching, release tagging, or merge-to-`main` work, follow `docs/RELEASE.md`.
4. Run `./LaViCDeploy/scripts/dev/finish-check.sh --scope changed` before concluding work.

## Guardrails

- Do not add nested Git repositories under project roots.
- Do not perform release-only branching or tagging unless the task explicitly includes release work.
- Do not bypass branch protections on `main` or `release_*`.

## Preflight Checks

- Confirm the monorepo working tree is in the expected branch.
- Confirm the relevant project directories exist in the monorepo root.
- Use normal repo-root git commands for status, diff, commit, and push.

## Escalation

If the task requires release branching, release tagging, or merge-to-`main` work outside the stated task scope, stop and confirm the intended release action.

## References

- For the full human workflow, read `docs/SUBMODULE_WORKFLOW.md`.
- For a system map, read `docs/SUBPROJECTS.md`.
