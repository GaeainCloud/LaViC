---
name: lavic-api-diff
description: Compare two endpoint snapshots for the standalone `lavic-api-regression` project and output added, changed, and removed APIs. Use when users ask to compare two versions of a service, inspect API drift after a deployment, or generate a machine-readable diff from two `endpoints.json` files.
---

# LaViC 接口对比

## 概述

Use this skill to compare two endpoint snapshots and produce a structured diff file.

Read `references/diff-recipes.md` when you need the exact command form.

## 工作流

1. Work in the `lavic-api-regression` project root.
2. Confirm the two snapshot paths.
3. Run the diff command.
4. Save the result under `.state/` unless the user asked for another path.
5. Report added, changed, and removed counts.

## 命令

```powershell
lavic-api-regression diff --old .state/endpoints-old.json --new .state/endpoints.json --output .state/endpoints-diff.json
```

## 输出要求

- Report both input files.
- Report the output diff path.
- Report counts for `added`, `changed`, and `removed`.
