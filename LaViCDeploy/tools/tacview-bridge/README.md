# LaViC Tacview Bridge

Independent bridge for streaming LaViC running-scenario telemetry into Tacview Real-Time Telemetry.

It does not modify LaViC backend, frontend, or Gaeactor. It connects to the existing LaViC WebSocket endpoint, parses `0x0d` position packets, and exposes a Tacview-compatible TCP stream.

## Install

```bash
cd LaViCDeploy/tools/tacview-bridge
npm install
```

## Docker

The bridge can run as an independent container. It exposes two ports:

- `42673`: HTTP control API, normally reached by the frontend through an nginx reverse proxy.
- `42674`: Tacview Real-Time Telemetry TCP port. Tacview connects to the Docker host IP and this port.

Build and run only the bridge:

```bash
cd LaViCDeploy/tools/tacview-bridge
docker build -t lavic-local/tacview-bridge:latest .
docker run -d --name tacview-bridge --restart unless-stopped \
  -e LAVIC_BASE_URL=http://192.168.31.218:7980/api/v1 \
  -p 42673:42673 \
  -p 42674:42674 \
  lavic-local/tacview-bridge:latest
```

When it is deployed with the LaViC compose stack, keep the control API inside Docker and proxy it from the web container as `/tacview-bridge`. Tacview on another computer should connect to:

```text
Host: <LaViC Docker host IP>
Port: 42674
```

nginx proxy snippet:

```nginx
resolver 127.0.0.11 valid=10s ipv6=off;

location /tacview-bridge/ {
    set $tacview_bridge_upstream http://tacview-bridge:42673;
    rewrite ^/tacview-bridge/(.*)$ /$1 break;
    proxy_pass $tacview_bridge_upstream;
    proxy_http_version 1.1;
    proxy_set_header Host $host;
    proxy_set_header X-Real-IP $remote_addr;
    proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
    proxy_set_header X-Forwarded-Proto $scheme;
}
```

Useful container environment variables:

```text
LAVIC_BASE_URL=http://lavic-gateway:7980/api/v1
TACVIEW_BRIDGE_CONTROL=0.0.0.0:42673
TACVIEW_LISTEN_ADDRESS=0.0.0.0:42674
TACVIEW_TRAIL_HISTORY_SECONDS=300
TACVIEW_SMOOTHING_FACTOR=0.45
TACVIEW_ATTACHED_WEAPON_SPACING_METERS=1.5
ACMI_OUTPUT_DIR=/app/records
TACVIEW_ACMI_RETENTION_DAYS=14
TACVIEW_ACMI_MAX_TOTAL_GB=10
TACVIEW_ACMI_CLEANUP_INTERVAL_MINUTES=60
TACVIEW_ACMI_CLEANUP_DRY_RUN=true
```

## Recording retention

Recordings are written as `*.acmi.part` while a session is active and renamed
to `*.acmi` only after the stream closes. The retention job runs at startup and
then every 60 minutes by default. It removes files older than 14 days first,
then removes the oldest completed recordings until the directory is at or
below 10 GB. Active `.part` files are never removed.

For Docker deployments, mount `/app/records` to a host directory so recordings
do not accumulate in the container writable layer. Set
`TACVIEW_ACMI_CLEANUP_DRY_RUN=true` (the release-compose default) reports
candidates without deleting them. Set it to `false` after checking the first
retention report.

## Quick Start

Start LaViC and a scenario first, then run:

```bash
npm start -- --lavic http://127.0.0.1:7980 --recordSig sr_xxx --token <token>
```

Open Tacview trial/Advanced:

```text
Recording -> Real-Time Telemetry
Host: 127.0.0.1
Port: 42674
```

The bridge defaults to:

- Tacview TCP: `127.0.0.1:42674`
- Local control API: `127.0.0.1:42673`
- ACMI recording folder: `records/`
- New Tacview clients receive the last 300 seconds of telemetry so trails appear immediately
- Red/blue side metadata is auto-loaded from LaViC when a `recordSig` is available
- Tacview native trail/color rendering is used by default; synthetic trail segments are optional

## Control API

The bridge can also be started without a session:

```bash
npm start
```

Then a local webpage or manual client can start a session:

```bash
curl -X POST http://127.0.0.1:42673/api/sessions/start ^
  -H "Authorization: admin-Token=..." ^
  -H "Content-Type: application/json" ^
  -d "{\"lavicBaseUrl\":\"http://127.0.0.1:7980\",\"recordSig\":\"sr_xxx\",\"token\":\"...\"}"
```

Stop a session:

```bash
curl -X POST http://127.0.0.1:42673/api/sessions/stop ^
  -H "Authorization: admin-Token=..." ^
  -H "Content-Type: application/json" ^
  -d "{\"recordSig\":\"sr_xxx\"}"
```

Inspect status:

```bash
curl -H "Authorization: admin-Token=..." http://127.0.0.1:42673/api/sessions
```

Except for `/health`, the control API requires the LaViC `admin-Token` authorization header. A session can only be inspected, updated, replaced, or stopped with the token that created it. The Tacview add-on uses a separate per-session capability for intelligence-target paging; that capability is not returned by the status API.

When the frontend accesses the bridge through the default same-origin `/tacview-bridge` proxy, no CORS setting is needed. For an explicitly configured cross-origin bridge URL, set a comma-separated allowlist, for example:

```bash
TACVIEW_CONTROL_ALLOWED_ORIGINS=http://192.168.31.218:8080,https://lavic.example
```

## Frontend Auto Connect

LaViC Web can start and stop bridge sessions through the bridge control API. Start the bridge once without a session on the tool machine:

```bash
npm start -- --control 0.0.0.0:42673 --listen 0.0.0.0:42674
```

After that, the running scenario toolbar automatically tries to connect Tacview when a scenario starts or the selected run record changes. The webpage sends the current `recordSig`, `simulationSig`, browser token, LaViC `BaseUrl`, and Tacview listen address to:

```text
http://<tool-machine-ip>:42673/api/sessions/start
```

The frontend defaults can be changed after packaging by editing `dist/js/config/tacview-runtime.js`:

```js
window.tacviewRuntimeConfig = Object.assign(
  {
    bridgeControlUrl: '/tacview-bridge',
    listenAddress: '0.0.0.0:42674',
    autoConnectEnabled: true
  },
  window.tacviewRuntimeConfig || {}
);
```

`/tacview-bridge` expects nginx to proxy that path to the bridge container's control API. If the tool runs outside the web host, set `bridgeControlUrl` to `http://<tool-machine-ip>:42673`, or set browser `localStorage.lavicTacviewBridgeControlUrl` to the same value.

When using `LaViC3DWEB`'s Docker image, these environment variables generate the same runtime config at container start:

```text
TACVIEW_BRIDGE_CONTROL_URL=/tacview-bridge
TACVIEW_LISTEN_ADDRESS=0.0.0.0:42674
TACVIEW_AUTO_CONNECT_ENABLED=true
```

Browsers cannot launch a local executable directly, so the bridge process must already be running. You no longer need to pass `--recordSig` or `--ws` manually for each scenario when using the webpage auto-connect path.

## Trails and Display

Tacview draws object trails from continuous position samples. The bridge keeps a rolling telemetry buffer and replays it to each newly connected Tacview client, so you do not have to wait several minutes before seeing a useful track line.

The bridge sends `Color`, `Coalition`, `Type`, and `Name` for each object whenever metadata is available, so red/blue sides and native trail colors stay consistent. Tacview's native trail renderer is the default display path; the ACMI real-time protocol does not expose a reliable `TrailWidth`/ribbon-style field.

Useful options:

```bash
npm start -- --recordSig sr_xxx --token <token> --trailHistorySeconds 600
```

- `--trailHistorySeconds 600` replays the last 10 minutes to newly connected Tacview clients.
- `--colors Blue,Red` assigns fallback Tacview colors only when metadata cannot resolve a side.

The bridge still has an experimental synthetic fallback, but it is disabled by default because Tacview renders those objects as lines/blocks rather than the native smooth ribbon seen in some Tacview views:

```bash
npm start -- --recordSig sr_xxx --token <token> --tacticalTrails --tacticalTrailWidthMeters 300
```

This emits colored static segments along each entity path in addition to Tacview's native trail. Tune `--tacticalTrailWidthMeters`, `--tacticalTrailHeightMeters`, and `--tacticalTrailMaxSegments` only when you intentionally want the experimental fallback.

Altitude is sent to Tacview in meters. The bridge keeps normal meter-scale `PARAM_amsl` values unchanged and only divides very large raw values by `1000`, which handles millimeter telemetry without flattening meter telemetry onto the ground.

## Attached Weapons and Motion Smoothness

LaViC reports carried weapons as independent entities with `PARAM_attached` and `PARAM_attached_agentid`. While a weapon is attached, the bridge places it near the carrier aircraft instead of trusting the weapon's independent longitude/latitude. When LaViC marks it detached, Tacview switches back to the weapon's own telemetry so launch/release remains visible.

The bridge also emits Tacview packets on a fixed 20 Hz timer and smooths between incoming LaViC samples by default. This reduces visible stepping when the source WebSocket updates at a lower or uneven rate.

Useful tuning options:

```bash
npm start -- --control 0.0.0.0:42673 --listen 0.0.0.0:42674 --smoothingFactor 0.35 --attachedWeaponSpacingMeters 1.2
```

- `--smoothingFactor <0..1>` controls how quickly Tacview catches up to the latest source position. Smaller values look smoother but add more visual lag; default is `0.45`.
- `--frameRateHz <n>` controls bridge output rate; default is `20`.
- `--attachedWeaponSpacingMeters <n>` controls compact visual spacing between weapons carried by the same platform. Use `0` to draw attached weapons exactly at the carrier position.
- `--no-smoothMotion` disables bridge-side smoothing for debugging raw telemetry.

## Red/Blue Sides

When started with `--recordSig`, the bridge tries to load LaViC run metadata from `/api/v1/lavic_doe/getDoeInstData?recordSig=...`. If that record metadata is unavailable and both `simulationSig` and `campSig` are provided, it falls back to the same scenario instance-tree source used by the webpage: `/api/v1/lavic-core/getInstanceBySId`. If that is also unavailable, it falls back to `/api/v1/lavic-core/getRunPatternBySId` plus `/api/v1/lavic-core/getAllCamp`. If metadata contains camp or instance fields such as `agentCampName`, `agentCamp`, `iffcode`, `agentId`, or `agentKey`, Tacview objects are named with `[Red]` or `[Blue]`, colored red/blue, and assigned matching Tacview coalitions.

For offline testing or manual correction:

```bash
npm start -- --recordSig sr_xxx --token <token> --metadata ./record-metadata.json
npm start -- --recordSig sr_xxx --token <token> --sideMap agent_1=Red,agent_2=Blue
```

- `--metadata <path|url>` loads a local or remote metadata JSON file instead of auto-fetching.
- `--simulationSig <id>` enables scenario metadata fallback when `recordSig` metadata cannot be loaded.
- `--campSig <id>` enables instance-tree metadata fallback and should match the current webpage participant/camp.
- `--sideMap <id=Red|Blue,...>` overrides metadata for specific telemetry IDs.
- `--no-metadata-fetch` disables the automatic backend metadata request.
- `--no-side-name` keeps object names unchanged while preserving side colors.

## Built-In Tacview Models

Tacview selects built-in models from object identity fields, especially `Type` and `Name`. LaViC instance names often contain copy labels, timestamps, and random suffixes, so the bridge normalizes common names before sending them to Tacview. Examples:

- `J16_0422130952_实例SR52B9` -> `Name=Su-30`, `Type=Air+FixedWing` by default, because Tacview's public database does not list `J-16`
- `M60A3_TTS_Main_Battle_Tank_副本...` -> `Name=M60A3`, `Type=Ground+Vehicle`
- `military_house_...` -> `Name=Building`, `Type=Ground+Static+Building`

If Tacview still cannot match a built-in model, override names/types explicitly:

```bash
npm start -- --recordSig sr_xxx --token <token> \
  --nameMap agent_1=F-14B,agent_2=Type052D \
  --typeMap agent_1=Air+FixedWing,agent_2=Sea+Watercraft
```

- `--nameMap <id=name,...>` sets the Tacview object name used for built-in model matching.
- `--typeMap <id=type,...>` sets the Tacview object type per telemetry ID.
- Common useful Tacview types include `Air+FixedWing`, `Air+Rotorcraft`, `Ground+Vehicle`, `Sea+Watercraft`, and `Weapon+Missile`.
- Keep names close to Tacview-recognized equipment names, for example `F-14B`, `F-16C`, `MiG-29`, or ship/vehicle class names available in the local Tacview database.
- If a platform is not in Tacview's database, add a Tacview database entry or provide a custom `Shape`; the bridge cannot make Tacview display a built-in model it does not have.

## Notes

- Tacview real-time viewing requires Tacview Advanced or an active trial.
- The token is kept in memory only and is not written to logs or `.acmi` files.
- The bridge defaults unknown entities to `Air+FixedWing`; use metadata or `--typeMap` for mixed aircraft, ground, sea, and weapon scenes.
