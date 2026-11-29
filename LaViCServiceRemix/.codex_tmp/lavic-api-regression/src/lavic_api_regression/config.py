from __future__ import annotations

import os
import re
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

import yaml


ENV_PATTERN = re.compile(r"\$\{([^}]+)\}")


def _expand_env(value: Any) -> Any:
    if isinstance(value, str):
        def replace(match: re.Match[str]) -> str:
            return os.getenv(match.group(1), "")

        return ENV_PATTERN.sub(replace, value)
    if isinstance(value, dict):
        return {k: _expand_env(v) for k, v in value.items()}
    if isinstance(value, list):
        return [_expand_env(item) for item in value]
    return value


@dataclass
class AuthConfig:
    enabled: bool = True
    base_url: str | None = None
    login_path: str = "/api/v1/lavic-user/login"
    method: str = "POST"
    content_type: str = "form"
    token_field_path: str = "data"
    token_header_name: str = "Authorization"
    token_prefix: str = ""
    static_headers: dict[str, str] = field(default_factory=dict)
    credentials: dict[str, Any] = field(default_factory=dict)


@dataclass
class AppConfig:
    base_url: str
    default_timeout_seconds: int = 20
    verify_tls: bool = False
    auth: AuthConfig = field(default_factory=AuthConfig)
    mock_data_file: str | None = None
    default_headers: dict[str, str] = field(default_factory=dict)
    service_prefixes: dict[str, str] = field(default_factory=dict)
    auth_exempt_keywords: list[str] = field(default_factory=list)
    skip_keywords: list[str] = field(default_factory=list)
    default_query_values: dict[str, Any] = field(default_factory=dict)
    default_body_values: dict[str, Any] = field(default_factory=dict)


def load_config(path: str | Path) -> AppConfig:
    raw = yaml.safe_load(Path(path).read_text(encoding="utf-8")) or {}
    raw = _expand_env(raw)
    raw["base_url"] = os.getenv("LAVIC_BASE_URL", raw.get("base_url", "http://127.0.0.1:7980"))
    auth = AuthConfig(**raw.get("auth", {}))
    return AppConfig(
        base_url=raw["base_url"].rstrip("/"),
        default_timeout_seconds=int(raw.get("default_timeout_seconds", 20)),
        verify_tls=bool(raw.get("verify_tls", False)),
        auth=auth,
        mock_data_file=raw.get("mock_data_file"),
        default_headers=raw.get("default_headers", {}),
        service_prefixes=raw.get("service_prefixes", {}),
        auth_exempt_keywords=raw.get("auth_exempt_keywords", []),
        skip_keywords=raw.get("skip_keywords", []),
        default_query_values=raw.get("default_query_values", {}),
        default_body_values=raw.get("default_body_values", {}),
    )
