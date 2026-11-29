# Agent Instructions

These instructions apply to any AI agent working in this repository.

## Repo Model

- `LaViC-Mono` is a single Git repository.
- There are no submodules and no `.gitmodules` policy in this repo.
- Feature work can touch any project directory in the monorepo when it is in scope.

## Release Governance

- Create feature branches from `develop`.
- Merge back to `develop` through pull requests.
- Merge `develop` into `main` only through a reviewed pull request.
- Create `release_*` branches only from `main`.
- If the task includes release branching, tagging, or merges to `main`, follow `docs/RELEASE.md`.

## References

- Workflow: `docs/SUBMODULE_WORKFLOW.md` (retained filename, monorepo content)
- Subproject map: `docs/SUBPROJECTS.md`
- Release process: `docs/RELEASE.md`
- Workspace hygiene: `docs/GIT_HYGIENE.md`
- Engine arch modes: `docs/ENGINE_BUILD_ARCH_GUIDE.md`

## Skills (if available)

- Use `$lavic-full-debug-bootstrap` for local full-stack bootstrap/recovery.
- Use `$lavic-engine-build-run` for engine build/package/runtime triage, especially cross-arch tasks.
- Use `$lavic-e2e-smoke` for health checks after startup or fixes.
- Use `$lavic-ooda-chain-debug` for OODA echo add/update/remove chain debugging, H3 coverage checks, and targetinfo remove closure validation.
- `$superproject-guardrails` is now only a legacy alias for release-governance guidance in this monorepo.

## Default Local Dev Path (Humans + AI Agents)

When the user asks to set up, run, debug, or recover local LaViC and does not provide a custom flow:

1. `cd LaViCDeploy`
2. Ensure `.env.dev` exists (`cp .env.dev.example .env.dev` if missing).
3. Point `LAVIC_WORKSPACE_ROOT` at the monorepo root.
4. Keep `WORKSPACE_ROOT` equal to `LAVIC_WORKSPACE_ROOT` (or leave `WORKSPACE_ROOT` defaulted).
5. Ensure effective Java runtime is JDK 11 for backend build/start (`JAVA_HOME` should point to JDK 11).
6. Canonical startup command (includes preflight + smoke):
   - `./scripts/dev/start-all.sh`
7. Canonical shutdown command:
   - `./scripts/dev/stop-all.sh`
8. Mission finish check:
   - `./scripts/dev/finish-check.sh --scope changed`

If engine runtime already exists and build/pull should be skipped:

- `./scripts/dev/start-all.sh --skip-engine-build`

## Architecture Decision Gate (Must Decide First)

Before running engine-related scripts, choose one mode and keep commands consistent with that mode:

1. Local native simulation run on amd64 host:
   - `TARGET_ARCH=amd64`
   - `BUILD_MODE=native`
   - Use `./scripts/dev/start-all.sh` / `./scripts/dev/stop-all.sh`
2. Local native simulation run on arm64 host:
   - `TARGET_ARCH=arm64`
   - `BUILD_MODE=native`
   - Use `./scripts/dev/start-all.sh` / `./scripts/dev/stop-all.sh`
3. amd64 host building ARM package artifacts:
   - `TARGET_ARCH=arm64`
   - `BUILD_MODE=cross`
   - Use `./scripts/dev/build-engine.sh` only (do not use `start-all.sh`)

Full command-level flow: `docs/ENGINE_BUILD_ARCH_GUIDE.md`.

## Proxy and GHCR Fallback (Restricted Networks)

If GitHub/GHCR access fails, set proxy and retry:

```bash
export HTTP_PROXY=http://<proxy-host>:<proxy-port>
export HTTPS_PROXY=http://<proxy-host>:<proxy-port>
export NO_PROXY=127.0.0.1,localhost
echo <ghcr_pat> | docker login ghcr.io -u <github_user> --password-stdin
# Pull the tag that matches the selected TARGET_ARCH/BUILD_MODE combination if needed.
```

Then rerun:

```bash
./scripts/dev/start-all.sh
```

## Mission Finish Contract

Before marking a mission complete, agents must ensure:

1. Important code/config changes are tracked and either staged or committed.
2. Temporary/runtime outputs are only in documented ignored paths.
3. No unexplained dirty files remain in the monorepo.

Required checks:

```bash
./LaViCDeploy/scripts/dev/finish-check.sh --scope changed
```

Rules:

- Do not run broad destructive cleanup (`git clean -fdx`, `git reset --hard`) unless explicitly requested.
- If a new temporary artifact appears repeatedly, update the correct path-scoped `.gitignore` with a reusable pattern and short rationale.
- Ignore updates must help all users and agents, not just a single machine or session.

## Commit Gate (Human Approval Required)

Before any `git commit`:

1. Review staged files and ensure each file is necessary for the mission scope.
2. Ensure staged set excludes temporary/generated/unrelated files.
3. Present staged file list + short rationale and wait for explicit human approval.

Before any `git push`:

- Confirm human approval for the commit(s) being pushed.
