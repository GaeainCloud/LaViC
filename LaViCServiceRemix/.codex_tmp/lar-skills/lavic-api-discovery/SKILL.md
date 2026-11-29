---
name: lavic-api-discovery
description: Discover API endpoints for the standalone `lavic-api-regression` project from Java Spring controller source or OpenAPI files and output endpoint snapshots. Use when users ask to scan a service, refresh an endpoint inventory, generate `endpoints.json`, or prepare input for later diff or regression work.
---

# LaViC 接口发现

## 概述

Use this skill to produce an endpoint snapshot from either Java controller source or OpenAPI input.

Read `references/discovery-recipes.md` when you need the exact command forms.

## 工作流

1. Work in the `lavic-api-regression` project root.
2. Ensure dependencies are installed if the CLI has not been installed yet.
3. Choose `discover-java` when source code is available.
4. Choose `discover-openapi` when only a spec file is available.
5. Save output under `.state/` unless the user asked for another path.
6. Report the endpoint count and snapshot file path.

## 命令

Install:

```powershell
pip install -e .
```

Discover from Java:

```powershell
lavic-api-regression discover-java --source-dir <repo-or-module-dir> --output .state/endpoints.json
```

Discover from OpenAPI:

```powershell
lavic-api-regression discover-openapi --spec <openapi.yaml|json> --service <service-name> --output .state/endpoints.json
```

## 输出要求

- Report which discovery mode was used.
- Report the output snapshot path.
- Report the endpoint count.
