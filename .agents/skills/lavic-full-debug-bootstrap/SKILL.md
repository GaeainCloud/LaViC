---
name: lavic-full-debug-bootstrap
description: Bootstrap and operate the LaViC Linux full-debug development environment from source code (infra in Docker, backend/frontend/engine on host) using LaViCDeploy dev scripts. Use when asked to set up, start, stop, or recover the local full stack for human developers or AI agents.
---

# LaViC Full-Debug Bootstrap

Use this skill to run the default development stack:
- `lavic-gateway`
- `lavic-user`
- `lavic-core`
- `lavic-web`

Default exclusions: `lavic_gis`, `lavic_check`.
Cross-arch mode guide: `docs/ENGINE_BUILD_ARCH_GUIDE.md`.

## Preconditions

1. Confirm working directory is the LaViC-Mono root.
2. Confirm `LaViCDeploy/.env.dev` points `LAVIC_WORKSPACE_ROOT` at the monorepo root.
3. Confirm `.env.dev` exists at `LaViCDeploy/.env.dev`.
4. If `.env.dev` is missing, create it from `LaViCDeploy/.env.dev.example`.
5. Ensure effective Java runtime is JDK 11 for backend build/start (set `JAVA_HOME` to JDK 11 if needed).

## Architecture Gate (Do This Before Startup)

`start-all.sh` is for local native runtime flow only.

1. Open `LaViCDeploy/.env.dev`.
2. For local runtime startup, ensure:
   - `TARGET_ARCH=<host arch: amd64 or arm64>`
   - `BUILD_MODE=native`
3. Allowed combinations are:
   - `native:amd64:amd64`
   - `native:arm64:arm64`
   - `cross:amd64:arm64` build-only
4. If the user goal is ARM artifact build (`TARGET_ARCH=arm64`, `BUILD_MODE=cross`), do not use this skill flow for startup; use the engine build-only flow in `docs/ENGINE_BUILD_ARCH_GUIDE.md`.

## Bootstrap Order

1. Canonical startup (includes preflight + smoke):
```bash
cd LaViCDeploy
./scripts/dev/start-all.sh
```

Default startup engine build target is `Release` only.
If debug artifacts are required in the same run:
```bash
./scripts/dev/start-all.sh --with-engine-debug
```

2. Optional explicit re-check:
```bash
./scripts/dev/smoke.sh
```

If engine runtime is already prepared and build/pull should be skipped:
```bash
./scripts/dev/start-all.sh --skip-engine-build
```

Do not use `--skip-engine-build` to bypass architecture mismatch. It still expects an already-prepared native runtime for the selected arch.

## Proxy + GHCR Fallback

If GitHub/GHCR is unreachable:
```bash
export HTTP_PROXY=http://<proxy-host>:<proxy-port>
export HTTPS_PROXY=http://<proxy-host>:<proxy-port>
export NO_PROXY=127.0.0.1,localhost
echo <ghcr_pat> | docker login ghcr.io -u <github_user> --password-stdin
docker pull ghcr.io/gaeaincloud/gaeactor-build-base:latest
```

Then rerun:
```bash
cd LaViCDeploy
./scripts/dev/start-all.sh
./scripts/dev/smoke.sh
```

## Stop Order

```bash
cd LaViCDeploy
./scripts/dev/stop-all.sh
```

## Mission Close

```bash
cd LaViCDeploy
./scripts/dev/finish-check.sh --scope changed
```

## AI-Agent Execution Rules

1. Prefer non-interactive script execution over manual steps.
2. Fail fast on missing env keys; do not guess secrets.
3. Report exact failing command and log path under `${LAVIC_RUNTIME_ROOT:-$HOME/.lavic/runtime}/dev-state/logs/`.
4. If preflight or runtime scripts report cross/package-only mode, stop startup flow and switch to the cross-build workflow docs.
5. If preflight or backend reports unsupported Java version, stop and switch to JDK 11 before retrying.
6. If `run-web.sh` fails at `npm ci`, keep `WEB_NPM_INSTALL_FALLBACK=1` for local fallback install unless strict lockfile validation is explicitly required.
7. If static engine ports are occupied, prefer script-managed guarded reclaim; only use `STATIC_GAEACTOR_FORCE_PORT_RECLAIM=1` for intentional local emergency recovery.
