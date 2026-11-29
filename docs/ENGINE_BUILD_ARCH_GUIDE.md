# Engine Build + Runtime Architecture Guide

Use this guide to avoid mixing three different workflows:

- local native runtime workflow on a supported host arch
- ARM package workflow (build on amd64, run on ARM)
- ARM native runtime workflow on an ARM host

## Decision Table

| Goal | Host | `TARGET_ARCH` | `BUILD_MODE` | Canonical command |
|---|---|---|---|---|
| Run local simulation end-to-end | amd64 Ubuntu dev machine | `amd64` | `native` | `cd LaViCDeploy && ./scripts/dev/start-all.sh` |
| Run local simulation end-to-end | arm64 Ubuntu dev machine | `arm64` | `native` | `cd LaViCDeploy && ./scripts/dev/start-all.sh` |
| Build ARM tarball artifacts only | amd64 Ubuntu dev machine | `arm64` | `cross` | `cd LaViCDeploy && ./scripts/dev/build-engine.sh` |

## CI: Validate the `develop` Baseline

The `Build Gaeactor Packages` workflow has a safe manual path for validating a
specific commit on `develop` or on a feature branch created from `develop`.
The selected Git ref is the source being validated; the workflow records the
resolved commit SHA in its preflight output.

Start with the zero-compilation environment check:

```bash
gh workflow run build-gaeactor-release.yml --ref <branch> -f mode=preflight
```

After that run succeeds, request one amd64 Release artifact:

```bash
gh workflow run build-gaeactor-release.yml --ref <branch> -f mode=build
```

Manual runs are intentionally constrained:

- `preflight` is the default mode.
- `build` produces amd64 `Release` only.
- Manual runs never create or overwrite a GitHub Release.
- The amd64 build image is pinned by digest.
- ARM64, Debug, and publishing remain part of the `release_*` push flow.

## Flow A: Local Native Runtime (Canonical)

```bash
cd LaViCDeploy
cp .env.dev.example .env.dev   # only once if missing
# Ensure in .env.dev:
# TARGET_ARCH=<host arch: amd64 or arm64>
# BUILD_MODE=native
./scripts/dev/start-all.sh
./scripts/dev/smoke.sh
```

Optional when you also need debug artifacts rebuilt during startup:

```bash
./scripts/dev/start-all.sh --with-engine-debug
```

Notes:

- First-time host prep requires `git`, `docker`, `docker compose`, `mvn`, and JDK 11. Web startup also requires `npm`.
- If the native base image is missing, startup now tries to pull it from private GHCR automatically:
  - amd64 native: `ghcr.io/gaeaincloud/gaeactor-build-base:latest`
  - arm64 native: `ghcr.io/gaeaincloud/gaeactor-build-base:native-arm64-latest`
- Set `GHCR_USERNAME` and `GHCR_PAT` in `.env.dev` only when Docker is not already logged into `ghcr.io`. `GHCR_PAT` needs `read:packages`.
- If GHCR access is unavailable, rebuild the native base image locally from `gaeactor-build/assets`:
  - amd64 native: `cd ../gaeactor-build && ./scripts/build_base_image.sh`
  - arm64 native: `cd ../gaeactor-build && ./scripts/build_base_image_native_arm64.sh`
- `start-all.sh` includes preflight, engine build (unless skipped), runtime prepare, backend/web start, and smoke.
- `start-all.sh` builds engine `Release` by default for local startup speed.
- `--with-engine-debug` switches startup build targets to `Release,Debug`.
- `./scripts/dev/start-all.sh --skip-engine-build` is valid only when a usable native runtime for the selected arch is already present.
- Local and CI builds now both consume third-party deps from tarballs (base image assets by default).
- Browser-facing local dev defaults now auto-derive a non-loopback host when `.env.dev` leaves `LAVIC_PUBLIC_IP`, `MINIO_PUBLIC_ENDPOINT`, and static review endpoints blank.
- Set `LAVIC_PREFER_LOOPBACK_PUBLIC_HOST=1` only when you intentionally want a machine-local browser flow.
- In LAN-facing mode, static gaeactor binds to `0.0.0.0` and smoke probes use localhost while browser-facing review URLs still use the derived public host.
- `GAEACTOR_REVIEW_URL` defaults to static review/hub HTTP on `:19088`, while `GAEACTOR_GET_PLUGINS_URL` defaults to static manager HTTP on `:19089/getPlugins`.
- Browser-facing `neo4jUrl` also derives from the public host by default; use `LAVIC_WEB_NEO4J_URL` only when an explicit override is required.
- `THIRD_DIR` and `THIRD_DIR_ARM64` are unsupported; use `THIRD_TARBALL` and `THIRD_TARBALL_ARM64` when overrides are needed.
- Backend host-run requires Java 11 (`JAVA_HOME` should point to a JDK 11 installation).
- Third-party ELF audit can use `readelf` fallback if `file` is missing in the build image.
- `run-static-engine.sh` uses guarded reclaim on critical ports (`16379`,`19088`,`19089`) and refuses unknown listeners unless `STATIC_GAEACTOR_FORCE_PORT_RECLAIM=1`.
- Native local runtime requires host arch to match `TARGET_ARCH`.
- On smaller arm64 hosts, prefer `BUILD_JOBS=1` and add swap before startup. The preflight now warns or fails early when total RAM+swap is too small for the native engine build.

## Flow B: Build ARM Packages On amd64 Host (No Local Runtime Start)

```bash
cd LaViCDeploy
# Ensure in .env.dev:
# TARGET_ARCH=arm64
# BUILD_MODE=cross
./scripts/dev/preflight.sh
./scripts/dev/build-engine.sh
```

If the cross base image is missing, build it locally first:

```bash
cd ../gaeactor-build
./scripts/build_base_image_cross.sh
```

`build-engine.sh` keeps full package behavior by default (`Release,Debug`).
To build only release packages in any mode:

```bash
BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh
```

Optional tarball override for deterministic local asset selection:

```bash
TARGET_ARCH=amd64 BUILD_MODE=native THIRD_TARBALL=/path/to/3rd_linux_amd64_YYYYMMDD.tar.gz ./scripts/dev/build-engine.sh
TARGET_ARCH=arm64 BUILD_MODE=cross THIRD_TARBALL_ARM64=/path/to/3rd_linux_arm64_YYYYMMDD.tar.gz ./scripts/dev/build-engine.sh
```

Output tarballs are under:

- `gaeactor-build/dist/gaeactor_release_*_linux_arm64.tar.gz`
- `gaeactor-build/dist/gaeactor_debug_*_linux_arm64.tar.gz`

Important:

- Do **not** run `./scripts/dev/start-all.sh` in cross mode.
- Cross mode is supported only for `amd64` hosts producing `arm64` packages.
- Cross mode does not assume a published GHCR base image.

## Flow C: Local Native Runtime On ARM Host

```bash
cd LaViCDeploy
# Ensure in .env.dev:
# TARGET_ARCH=arm64
# BUILD_MODE=native
./scripts/dev/start-all.sh
./scripts/dev/smoke.sh
```

## Common Failure Signatures and Fixes

- Error: `start-all.sh is for local native runtime flow only.`
  - Cause: runtime-start script called while in cross/package mode.
  - Fix: run only `build-engine.sh` for cross package flow, or switch to `BUILD_MODE=native` with `TARGET_ARCH` matching the host arch.

- Error: local `start-all.sh` fails after ARM build attempts.
  - Cause: `.env.dev` remained in cross mode or target/host arch no longer match.
  - Fix: restore `BUILD_MODE=native` and set `TARGET_ARCH` to the current host arch, then rerun `start-all.sh`.

- Error: backend startup fails with `JCTree$JCImport`/Lombok-related compile exception.
  - Cause: Java version is not 11.
  - Fix: set `JAVA_HOME` to JDK 11 and rerun preflight/startup.

- Error: static gaeactor cannot start because port is occupied by an unknown process.
  - Cause: guarded reclaim refuses non-LaViC listeners.
  - Fix: stop that process manually, or set `STATIC_GAEACTOR_FORCE_PORT_RECLAIM=1` only for intentional local recovery.

- Error: web startup stops at `npm ci`.
  - Cause: lockfile mismatch and/or registry instability.
  - Fix: keep `WEB_NPM_INSTALL_FALLBACK=1` (default) for local fallback install, or fix lockfile/network and enforce `npm ci`.

## AI Agent Checklist

1. Read `.env.dev` and confirm target mode before running scripts.
2. Use one mode per session unless explicitly switching.
3. If switching from cross-build mode back to local run mode, reset:
   - `TARGET_ARCH=<host arch>`
   - `BUILD_MODE=native`
4. Run mission close check:
   - `./LaViCDeploy/scripts/dev/finish-check.sh --scope changed`
