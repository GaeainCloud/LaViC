---
name: lavic-engine-build-run
description: Build and run LaViC gaeactor engine for local full-debug development using gaeactor-build base image, local sources, and static gaeactor startup scripts. Use when asked to compile engine artifacts, configure GAEACTOR_* paths, or troubleshoot gaeactor startup/runtime failures.
---

# LaViC Engine Build and Run

Use this skill when engine build/run is part of local development.
The package build now consumes monorepo-local sources rather than cloned sibling repositories.
For full cross-arch decision flow, see `docs/ENGINE_BUILD_ARCH_GUIDE.md`.

## Mode Matrix

1. Local native runtime + simulation run on amd64 host:
   - `TARGET_ARCH=amd64`
   - `BUILD_MODE=native`
   - Can run `prepare-engine-runtime.sh` and `run-static-engine.sh`
2. Local native runtime + simulation run on arm64 host:
   - `TARGET_ARCH=arm64`
   - `BUILD_MODE=native`
   - Can run `prepare-engine-runtime.sh` and `run-static-engine.sh`
3. amd64 host ARM package build:
   - `TARGET_ARCH=arm64`
   - `BUILD_MODE=cross`
   - Build/package only; do not run local static runtime scripts

## Build Engine (Base Image, Local Sources)

From `LaViCDeploy`:
```bash
./scripts/dev/build-engine.sh
```

This runs `gaeactor-build/scripts/build_packages.sh` inside the configured base image.
Default package targets for direct `build-engine.sh` are `Release,Debug`.
To restrict build to release only:
```bash
BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh
```

For ARM package build on amd64 host:
```bash
TARGET_ARCH=arm64 BUILD_MODE=cross ./scripts/dev/build-engine.sh
```

Third-party dependency source parity:
- Local and CI both resolve third-party dependencies from tarballs.
- `THIRD_DIR` and `THIRD_DIR_ARM64` are unsupported; use `THIRD_TARBALL` and `THIRD_TARBALL_ARM64` when you need overrides.
- ELF arch audit automatically falls back to `readelf` when `file` is unavailable.
- No external repo clone token is required for the monorepo local-source flow.

Artifacts:
- `gaeactor-build/dist/gaeactor_release_*_linux_arm64.tar.gz`
- `gaeactor-build/dist/gaeactor_debug_*_linux_arm64.tar.gz`

## Configure Runtime Paths

Set these in `LaViCDeploy/.env.dev`:
- `GAEACTOR_WORK_DIR`
- `GAEACTOR_START_SCRIPT`
- `GAEACTOR_KILL_SCRIPT`
- `GAEACTOR_LOG_DIR`
- `GAEACTOR_GET_PLUGINS_URL`
- `GAEACTOR_REVIEW_URL`

If package extraction is needed, unpack the debug package and point the variables to the extracted `gaeactor_linux` directory.
Local full-debug runtime scripts support native runtime on either supported host arch when `TARGET_ARCH` matches the host.

## Start/Stop Static Gaeactor

Start:
```bash
cd LaViCDeploy
./scripts/dev/run-static-engine.sh
```

Stop:
```bash
./scripts/dev/stop-static-engine.sh
```

If `BUILD_MODE=cross`, startup scripts intentionally fail with a package-build-only message.
`run-static-engine.sh` performs guarded reclaim on critical ports (`16379`,`19088`,`19089`) for known local LaViC listeners.
If unknown listeners block startup, stop them manually or set `STATIC_GAEACTOR_FORCE_PORT_RECLAIM=1` only for intentional local recovery.

## Diagnose Failures

1. Check engine-related logs in `${LAVIC_RUNTIME_ROOT:-$HOME/.lavic/runtime}/dev-state/logs/`.
2. Validate configured ports are reachable (`19088`, `19089` by default).
3. Validate `REDIS_PASSWORD` and script executability.
4. Validate `GAEACTOR_WORK_DIR` and binary/runtime files exist.
5. Validate backend Java runtime is JDK 11 before starting Java services.

## AI-Agent Rules

1. Use scripts first; avoid ad-hoc process management unless scripts fail.
2. Prefer deterministic retries with exact error reporting.
3. When runtime path mismatch is detected, stop and request corrected env values.
4. Before switching from cross package build back to local startup, reset `.env.dev` to `TARGET_ARCH=<host arch>` and `BUILD_MODE=native`.
5. For local startup via `start-all.sh`, remember it builds `Release` by default; use `--with-engine-debug` only when debug artifacts are needed.
