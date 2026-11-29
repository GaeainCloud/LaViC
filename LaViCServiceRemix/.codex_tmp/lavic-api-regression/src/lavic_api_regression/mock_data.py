from __future__ import annotations

import json
from pathlib import Path
from typing import Any

import yaml

from .models import Endpoint


def load_mock_data(path: str | None) -> dict[str, Any]:
    if not path:
        return {}
    file_path = Path(path)
    if not file_path.exists():
        return {}
    text = file_path.read_text(encoding="utf-8")
    if file_path.suffix.lower() == ".json":
        return json.loads(text)
    return yaml.safe_load(text) or {}


def endpoint_keys(endpoint: Endpoint) -> list[str]:
    full = endpoint.full_path
    relative = endpoint.path or endpoint.full_path
    return [
        f"{endpoint.http_method} {full}",
        f"{endpoint.http_method} {relative}",
        full,
        relative,
        endpoint.method_name,
    ]


def resolve_mock_data(endpoint: Endpoint, mock_data: dict[str, Any]) -> dict[str, Any]:
    result = {
        "query": {},
        "path": {},
        "headers": {},
        "body": None,
    }

    global_data = mock_data.get("global", {})
    for section in ("query", "path", "headers"):
        value = global_data.get(section)
        if isinstance(value, dict):
            result[section].update(value)
    if "body" in global_data:
        result["body"] = global_data["body"]

    endpoint_map = mock_data.get("endpoints", {})
    for key in endpoint_keys(endpoint):
        candidate = endpoint_map.get(key)
        if not isinstance(candidate, dict):
            continue
        for section in ("query", "path", "headers"):
            value = candidate.get(section)
            if isinstance(value, dict):
                result[section].update(value)
        if "body" in candidate:
            result["body"] = candidate["body"]
        break

    return result
