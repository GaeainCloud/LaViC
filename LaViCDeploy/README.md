# LaViCDeploy

Local deployment package and full-debug operator scripts for `LaViC-Mono`.

## What This Covers

- image-tar deployment with `docker compose`
- source-based full-debug startup from the monorepo
- local infra bootstrap
- gaeactor package build and runtime preparation
- smoke checks and cleanup

## Default Local Full-Debug Flow

```bash
cd LaViCDeploy
cp .env.dev.example .env.dev
./scripts/dev/start-all.sh
```

First-time machine prerequisites:

- `git`
- Docker Engine with `docker compose`
- Maven
- JDK 11
- `npm` for web-enabled startup
- Docker already logged into `ghcr.io`, or `GHCR_USERNAME` / `GHCR_PAT` set in `.env.dev`

Default dev scripts now auto-derive a browser-reachable host when `.env.dev` leaves
`LAVIC_PUBLIC_IP`, `MINIO_PUBLIC_ENDPOINT`, and static review endpoints blank.
Set `LAVIC_PREFER_LOOPBACK_PUBLIC_HOST=1` only when you intentionally want a
loopback-only local deployment. In LAN-facing mode, static gaeactor binds on
`0.0.0.0` while browser-facing URLs continue to use the derived public host.

Native startup now auto-pulls the required base image from private GHCR when it
is missing locally:

- amd64 native -> `ghcr.io/gaeaincloud/gaeactor-build-base:latest`
- arm64 native -> `ghcr.io/gaeaincloud/gaeactor-build-base:native-arm64-latest`

Set `GHCR_USERNAME` and `GHCR_PAT` in `.env.dev` only when Docker is not
already logged into `ghcr.io`. `GHCR_PAT` needs `read:packages`.

If GHCR access is unavailable, maintainers can still rebuild the base image from
repo-local tarballs:

```bash
cd ../gaeactor-build
./scripts/build_base_image.sh                # amd64 native
./scripts/build_base_image_native_arm64.sh   # arm64 native
./scripts/build_base_image_cross.sh          # amd64 host building arm64 packages
```

Shutdown:

```bash
./scripts/dev/stop-all.sh
```

Mission close check:

```bash
./scripts/dev/finish-check.sh --scope changed
```

## Workspace Contract

- `LAVIC_WORKSPACE_ROOT` must point at the monorepo root.
- `WORKSPACE_ROOT` should stay equal to `LAVIC_WORKSPACE_ROOT`.
- `GAEACTOR_BUILD_REPO_DIR` should point at `${LAVIC_WORKSPACE_ROOT}/gaeactor-build`.

## Architecture Modes

1. Local amd64 simulation run
   - `TARGET_ARCH=amd64`
   - `BUILD_MODE=native`
   - use `./scripts/dev/start-all.sh`
2. Local arm64 simulation run
   - `TARGET_ARCH=arm64`
   - `BUILD_MODE=native`
   - use `./scripts/dev/start-all.sh`
3. amd64 host building arm64 package artifacts
   - `TARGET_ARCH=arm64`
   - `BUILD_MODE=cross`
   - use `./scripts/dev/build-engine.sh`
   - do not run `start-all.sh` in this mode

Detailed command guidance lives in `../docs/ENGINE_BUILD_ARCH_GUIDE.md`.

## Image-Tar Deployment

Place the matching image tar files supplied by LaViC for your deployment in
`./images`. Run the setup commands from `LaViCDeploy` on Ubuntu.

```bash
cp .env.example .env
```

Fill in `.env` before starting. For the forest-fire scenario, set
`LAVIC_WEB_CESIUM_ION_TOKEN` to a token with read access to Cesium World
Terrain. Set `BASE_URL` and `WS_URL` to gateway addresses reachable by the
browser. With Tacview enabled, the bridge container must also reach the
gateway at those addresses. Use the Ubuntu host's IP address or DNS name
for the gateway, including when the browser runs on the Ubuntu host.

For an Ubuntu host at the example address `192.0.2.10`, use these values.

```dotenv
LAVIC_PUBLIC_IP=192.0.2.10
BASE_URL=http://192.0.2.10:7980/api/v1
WS_URL=192.0.2.10:7980/
```

```bash
./scripts/install.sh ./images
```

For a new deployment, initialize the first local account after installation
completes and before opening the sign-in page.

```bash
./scripts/init-local-account.sh
```

Enter a tenant name, username, and password when prompted. The command prints
the tenant ID for sign-in and assigns the account to the existing **导调方**
camp so it can view scenario instances. A deployment with existing tenants
or users is skipped. If initialization is interrupted after the tenant is
created, rerun the command to finish creating the same account.

The Web UI uses host port `8080` by default. Set `LAVIC_WEB_PORT` in `.env`
when that port is already occupied, for example `LAVIC_WEB_PORT=7991`.

Required image tar names:

- `mongo.tar`
- `nacos-server.tar`
- `minio.tar`
- `neo4j.tar`
- `lavic-gateway.tar`
- `lavic-user.tar`
- `lavic-core.tar`
- `lavic-web.tar`
- `gaeactor-hub.tar`
- `tacview-bridge.tar`

Update with new tar files:

```bash
./scripts/load-images.sh ./images
docker compose --env-file .env up -d --pull never --no-build
```

### Forest-fire browser check

Keep the original filename of an exported scenario ZIP. The importer uses that
filename to locate assets bundled with the archive.

If the browser needs a proxy, configure it to reach Cesium ion and
`tile.openstreetmap.org`.

1. Sign in to the Web UI. In the scenario list, choose **导入想定** and upload
   [forest-fire-lavic-scenario.zip](../runtime-agent/examples/workspace-forest-fire/lavic-scenario/forest-fire-lavic-scenario.zip).
2. Choose **进入态势页** for the imported scenario and check that the base map
   and entities appear.
3. In **运行模式**, choose **启动**. Check that the simulation clock advances
   and then choose **停止**.

### Runtime data retention

Release compose persists the two high-growth recording paths on the host:

- Gaeactor: `GAEACTOR_ORIGINAL_DATA_DIR` (30-day retention)
- Tacview: `TACVIEW_RECORDS_DIR` (14-day retention and 10 GB ceiling)

Gaeactor cleanup starts in report-only mode. Review `lavic-core` log lines that
contain `OriginalData retention`, then set
`GAEACTOR_ORIGINAL_DATA_RETENTION_DRY_RUN=false`. Only finished/failed record
directories and unreferenced top-level directories with no writes inside the
retention window are eligible; MongoDB run/evaluation records are retained.

Tacview writes active recordings as `.acmi.part`, finalizes them to `.acmi` on
session close, and never removes an active file. Its cleanup runs hourly by
default. It also starts in report-only mode; set
`TACVIEW_ACMI_CLEANUP_DRY_RUN=false` after reviewing its retention log. When
upgrading an existing installation, point both host-directory variables at the
existing data paths before recreating containers so the old recordings remain
visible.

## Source-Based Development Notes

- backend build and host-run require Java 11
- first-time engine build also requires `git`
- frontend dev server defaults to port `5173`
- native first-run now prefers GHCR base-image pull; repo-local tarballs are fallback only
- local dev startup auto-rewrites browser-facing web config away from loopback unless `LAVIC_PREFER_LOOPBACK_PUBLIC_HOST=1`
- browser-facing `neo4jUrl` now derives from the public host unless `LAVIC_WEB_NEO4J_URL` is set explicitly
- `GAEACTOR_REVIEW_URL` defaults to static review/hub HTTP on `:19088`
- `GAEACTOR_GET_PLUGINS_URL` defaults to static manager HTTP on `:19089/getPlugins`
- infra bootstrap uses `docker-compose.dev-infra.yml`
- gaeactor build and package scripts operate against monorepo-local sources
- small arm64 hosts may require `BUILD_JOBS=1` and extra swap for the native engine compile

Useful commands:

```bash
./scripts/dev/preflight.sh
./scripts/dev/up-infra.sh
./scripts/dev/build-engine.sh
./scripts/dev/prepare-engine-runtime.sh
./scripts/dev/run-static-engine.sh
./scripts/dev/run-backend.sh all
./scripts/dev/run-web.sh --background
./scripts/dev/smoke.sh
```
