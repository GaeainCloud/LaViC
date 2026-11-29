#!/usr/bin/env python3
"""Compare local and remote Spring YAML files and generate a merged result."""

from __future__ import annotations

import argparse
import copy
import json
from pathlib import Path
from typing import Any, Dict, Iterable, List

from simple_yaml import dump_yaml, load_yaml as load_simple_yaml


JsonDict = Dict[str, Any]


def load_yaml(path: Path) -> Any:
    return load_simple_yaml(path)


def flatten_keys(data: Any, prefix: str = "") -> Iterable[str]:
    if isinstance(data, dict):
        for key, value in data.items():
            current = f"{prefix}.{key}" if prefix else str(key)
            yield current
            yield from flatten_keys(value, current)
    elif isinstance(data, list):
        if prefix:
            yield prefix


def collect_conflicts(local: Any, remote: Any, prefix: str = "") -> List[str]:
    conflicts: List[str] = []
    if isinstance(local, dict) and isinstance(remote, dict):
        for key in sorted(set(local) & set(remote)):
            current = f"{prefix}.{key}" if prefix else str(key)
            conflicts.extend(collect_conflicts(local[key], remote[key], current))
        return conflicts
    if isinstance(local, list) and isinstance(remote, list):
        if local != remote and prefix:
            conflicts.append(prefix)
        return conflicts
    if local != remote and prefix:
        conflicts.append(prefix)
    return conflicts


def merge_server_first(local: Any, remote: Any) -> Any:
    if isinstance(local, dict) and isinstance(remote, dict):
        merged = copy.deepcopy(remote)
        for key, local_value in local.items():
            if key not in merged:
                merged[key] = copy.deepcopy(local_value)
            else:
                merged[key] = merge_server_first(local_value, merged[key])
        return merged
    return copy.deepcopy(remote)


def key_set(data: Any) -> set[str]:
    return set(flatten_keys(data))


def build_report(local_data: Any, remote_data: Any) -> JsonDict:
    local_keys = key_set(local_data)
    remote_keys = key_set(remote_data)
    missing_on_remote = sorted(local_keys - remote_keys)
    remote_only = sorted(remote_keys - local_keys)
    conflicts = sorted(set(collect_conflicts(local_data, remote_data)))
    merged = merge_server_first(local_data, remote_data)
    return {
        "missing_on_remote": missing_on_remote,
        "remote_only": remote_only,
        "value_conflicts": conflicts,
        "merged": merged,
    }


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Compare local and remote YAML config files."
    )
    parser.add_argument("--local", required=True, help="Local YAML path")
    parser.add_argument("--remote", required=True, help="Remote YAML path")
    parser.add_argument(
        "--merged-out",
        help="Optional output path for merged YAML result",
    )
    parser.add_argument(
        "--report-out",
        help="Optional output path for JSON report",
    )
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    local_path = Path(args.local).resolve()
    remote_path = Path(args.remote).resolve()

    local_data = load_yaml(local_path)
    remote_data = load_yaml(remote_path)
    report = build_report(local_data, remote_data)

    print(json.dumps(
        {
            "missing_on_remote": report["missing_on_remote"],
            "remote_only": report["remote_only"],
            "value_conflicts": report["value_conflicts"],
        },
        ensure_ascii=False,
        indent=2,
    ))

    if args.merged_out:
        dump_yaml(Path(args.merged_out), report["merged"])
    if args.report_out:
        report_out = dict(report)
        report_out["merged"] = None
        Path(args.report_out).write_text(
            json.dumps(report_out, ensure_ascii=False, indent=2),
            encoding="utf-8",
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
