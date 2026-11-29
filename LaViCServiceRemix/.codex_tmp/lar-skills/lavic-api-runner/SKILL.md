---
name: lavic-api-runner
description: Run gateway-based API regression tests for the standalone `lavic-api-regression` project using YAML config and optional endpoint-specific `mockData`. Use when users ask to execute API regression, validate a deployed LaViC environment through its gateway, troubleshoot failing endpoints, or run tests with a dedicated `mock-data.json` file.
---

# LaViC 回归执行

## 概述

Use this skill to execute regression requests through the gateway with config-driven auth, headers, service prefixes, and mock data. It can also record real request/response pairs and emit a reusable mock-data template.

Read `references/runner-recipes.md` when you need the exact command forms.

## 工作流

1. Work in the `lavic-api-regression` project root.
2. Read `examples/lavic-config.yaml`.
3. If explicit endpoint overrides are needed, read `examples/mock-data.json`.
4. Install dependencies if needed.
5. Run regression with `--mock-data` when the user wants custom request values.
6. Use `record` when the user wants to capture request/response pairs and generate a mock-data template from a live environment.
7. Report total, passed, failed, skipped, and the output file paths.

## 命令

Install:

```powershell
pip install -e .
```

Run regression:

```powershell
lavic-api-regression run --config .\examples\lavic-config.yaml --endpoints .state\endpoints.json --report .state\run-report.json
```

Run regression with mock data:

```powershell
lavic-api-regression run --config .\examples\lavic-config.yaml --endpoints .state\endpoints.json --report .state\run-report.json --mock-data .\examples\mock-data.json
```

Record and generate mock data:

```powershell
lavic-api-regression record --config .\examples\lavic-config.yaml --endpoints .state\endpoints.json --record-output .state\record-report.json --mock-output .state\mock-data.generated.json --mock-data .\examples\mock-data.json
```

## 执行规则

- Prefer environment variables for login credentials.
- Use `mock-data.json` for endpoint-specific overrides instead of hardcoding values in code.
- Use `record` to bootstrap a new `mock-data.json` from a real environment, then trim or sanitize the generated file before committing it.
- Explain clearly when an endpoint is skipped because it is WebSocket, SSE, or matched a skip keyword.
- If auth fails, report that first before discussing endpoint failures.

## 输出要求

- Report the report or record file path.
- Report the generated mock-data path when `record` is used.
- Report total, passed, failed, and skipped counts.
- If failures exist, include the failing endpoint and the first actionable reason.
