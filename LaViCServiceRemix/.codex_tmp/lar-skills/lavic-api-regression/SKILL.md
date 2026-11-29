---
name: lavic-api-regression
description: Discover API endpoints, build endpoint snapshots, compare snapshot diffs, and run gateway-based API regression tests for the standalone `lavic-api-regression` project. Use when users ask to run regression tests, generate or refresh endpoint inventories, diff old and new API surfaces, validate a deployed LaViC service through its gateway, or operate the `lavic-api-regression` tool in a local or remote environment.
---

# LaViC 接口回归

## 概述

Use the standalone `lavic-api-regression` Python project to discover APIs from Java controllers or OpenAPI specs, save endpoint snapshots, compare changes, and execute regression requests through a configured gateway.

Prefer this skill over ad hoc shell commands when the user wants repeatable API regression work tied to this project.

## 工作流

1. Confirm the project root is the standalone repository, not the old LaViC Java monorepo.
2. Read `README.md` and `examples/lavic-config.yaml` first.
3. Decide whether the user needs discovery, diff, regression execution, or some combination.
4. If dependencies are missing, install the package in editable mode before running commands.
5. Save machine-readable outputs under a `.state/` directory in the project root unless the user asked for another location.
6. Report the command used, output file paths, and pass/fail summary.

## 核心任务

### 从 Java 发现接口

- Use this when the target service source code is available.
- Run:

```powershell
lavic-api-regression discover-java --source-dir <repo-or-module-dir> --output .state/endpoints.json
```

- The scanner looks for Spring controller mappings and produces a normalized endpoint snapshot.

### 从 OpenAPI 发现接口

- Use this when the user has a Swagger/OpenAPI file but not the Java source.
- Run:

```powershell
lavic-api-regression discover-openapi --spec <openapi.yaml|json> --service <service-name> --output .state/endpoints.json
```

### 对比两份快照

- Use this after a code change, deployment, or version upgrade.
- Run:

```powershell
lavic-api-regression diff --old .state/endpoints-old.json --new .state/endpoints.json --output .state/endpoints-diff.json
```

### 执行网关回归

- Use this when the target environment is reachable and `examples/lavic-config.yaml` or another config file has been filled in.
- Check `base_url`, auth settings, service prefixes, default headers, and env-var placeholders before running.
- Run:

```powershell
lavic-api-regression run --config .\examples\lavic-config.yaml --endpoints .state\endpoints.json --report .state\run-report.json
```

## 执行规则

- If `pip install -e .` has not been run, install dependencies before execution.
- Prefer environment variables for credentials instead of hardcoding secrets in YAML.
- Keep the config file generic so the same project can run against another machine or environment.
- For LaViC-style deployments, verify that gateway prefixes match the deployed gateway, not assumptions from the old repo.
- If a request path is WebSocket, SSE, or another non-standard HTTP endpoint, explain that this tool skips or only partially covers it.
- If a command fails because of missing dependencies such as `PyYAML`, report the missing package and fix the environment before continuing.

## 参考资料

- Read `references/command-recipes.md` for the common command patterns and decision points.
- Read `examples/lavic-config.yaml` when the user needs to adjust login headers, prefixes, or default mock values.

## 输出要求

- For discovery: report endpoint count and snapshot path.
- For diff: report added, changed, and removed counts.
- For regression: report total, passed, failed, skipped, and the report path.
- If the user asks for diagnosis, include the failing endpoint, status code, and the first actionable reason.
