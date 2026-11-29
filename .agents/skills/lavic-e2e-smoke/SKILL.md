---
name: lavic-e2e-smoke
description: Validate LaViC full-debug environment health and core connectivity with deterministic smoke checks for infra, backend ports, and optional frontend dev server. Use when asked to verify readiness, triage startup failures, or provide a quick pass/fail status.
---

# LaViC E2E Smoke

Use this skill after startup or after environment changes.

Architecture note:
- This smoke assumes local static runtime ports are expected (`19088`, `19089`), which applies to local amd64 startup flow.
- For ARM package-only build sessions (`TARGET_ARCH=arm64`, `BUILD_MODE=cross`), use build artifact checks instead of local runtime smoke.

## Primary Smoke Command

```bash
cd LaViCDeploy
./scripts/dev/smoke.sh
```

## Optional Web Check

Enable frontend port validation:
```bash
CHECK_WEB_DEV=1 ./scripts/dev/smoke.sh
```

## Manual Follow-Up Checks

If smoke fails, run:

```bash
cd LaViCDeploy
docker compose --env-file .env.dev -f docker-compose.dev-infra.yml ps
```

and inspect relevant logs under:
- `${LAVIC_RUNTIME_ROOT:-$HOME/.lavic/runtime}/dev-state/logs/`

## Expected Ports

- Infra: `27017`, `8848`, `9000`, `7474`, `7687`
- Backend: `7980`, `7981`, `7982`
- Optional web dev: `5173` (or `WEB_DEV_PORT`)

## AI-Agent Rules

1. Return concise pass/fail with first failing dependency.
2. Include exact failed host:port and script/log reference.
3. Avoid broad restarts before identifying the first concrete failure.
