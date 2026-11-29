from __future__ import annotations

import time
from dataclasses import asdict
from dataclasses import dataclass
from typing import Any

import requests

from .auth import login
from .config import AppConfig
from .models import Endpoint
from .mock_data import load_mock_data, resolve_mock_data


@dataclass
class RunResult:
    endpoint: str
    status: str
    http_status: int | None
    duration_ms: int
    reason: str = ""
    request: dict[str, Any] | None = None
    response: dict[str, Any] | None = None


def _fill_path(path: str, values: dict[str, Any]) -> str:
    output = path
    for key, value in values.items():
        output = output.replace("{" + key + "}", str(value))
    return output


def _safe_json(response: requests.Response) -> Any:
    try:
        return response.json()
    except Exception:
        return None


def _default_value(param_type: str, defaults: dict[str, Any]) -> Any:
    normalized = param_type.lower()
    if normalized in {"string", "charsequence"}:
        return defaults.get("string", "string")
    if normalized in {"int", "integer", "long", "short"}:
        return defaults.get("integer", 1)
    if normalized in {"number", "double", "float", "bigdecimal"}:
        return defaults.get("number", 1.0)
    if normalized in {"bool", "boolean"}:
        return defaults.get("boolean", True)
    if normalized in {"array", "list"}:
        return defaults.get("array", [])
    return defaults.get("object", {})


def _build_request(
    endpoint: Endpoint,
    config: AppConfig,
    mock_data: dict[str, Any],
) -> tuple[str, dict[str, Any], dict[str, Any], dict[str, str], Any]:
    query: dict[str, Any] = {}
    path_params: dict[str, Any] = {}
    headers = dict(config.default_headers)
    body: Any = None
    overrides = resolve_mock_data(endpoint, mock_data)

    for param in endpoint.params:
        value = config.default_query_values.get(param.name, _default_value(param.type, config.default_body_values))
        if param.source in {"query", "unknown"}:
            query[param.name] = value
        elif param.source == "path":
            path_params[param.name] = value
        elif param.source == "header":
            headers[param.name] = str(value)

    if endpoint.request_body_schema:
        schema_type = endpoint.request_body_schema.get("type", "object")
        body = _default_value(schema_type, config.default_body_values)
    elif endpoint.request_body_type:
        body = _default_value(endpoint.request_body_type, config.default_body_values)

    query.update(overrides.get("query", {}))
    path_params.update(overrides.get("path", {}))
    headers.update({k: str(v) for k, v in overrides.get("headers", {}).items()})
    if overrides.get("body") is not None:
        body = overrides["body"]

    final_path = _fill_path(endpoint.full_path, path_params)
    return final_path, query, path_params, headers, body


def _full_endpoint_path(endpoint: Endpoint, config: AppConfig) -> str:
    prefix = config.service_prefixes.get(endpoint.service, "")
    if endpoint.full_path.startswith(prefix):
        return endpoint.full_path
    if endpoint.full_path.startswith("/api/"):
        return endpoint.full_path
    return f"{prefix}{endpoint.full_path}"


def _should_skip(endpoint: Endpoint, config: AppConfig) -> str | None:
    lower_path = endpoint.full_path.lower()
    for keyword in config.skip_keywords:
        if keyword.lower() in lower_path:
            return f"matched skip keyword: {keyword}"
    return endpoint.skip_reason


def _requires_auth(endpoint: Endpoint, config: AppConfig) -> bool:
    lower_path = endpoint.full_path.lower()
    return not any(item.lower() in lower_path for item in config.auth_exempt_keywords)


def _request_payload(
    endpoint: Endpoint,
    url: str,
    query: dict[str, Any],
    headers: dict[str, str],
    body: Any,
) -> dict[str, Any]:
    return {
        "endpoint": f"{endpoint.http_method} {endpoint.full_path}",
        "method": endpoint.http_method,
        "url": url,
        "query": query,
        "headers": headers,
        "body": body,
    }


def generate_mock_template(results: list[RunResult]) -> dict[str, Any]:
    endpoints: dict[str, Any] = {}
    for result in results:
        if result.status == "skipped" or not result.request:
            continue
        endpoints[result.endpoint] = {
            "query": result.request.get("query", {}),
            "path": result.request.get("path", {}),
            "headers": result.request.get("headers", {}),
            "body": result.request.get("body"),
        }
        if result.response:
            endpoints[result.endpoint]["_recorded_response"] = {
                "http_status": result.response.get("http_status"),
                "json": result.response.get("json"),
                "text_preview": result.response.get("text_preview"),
            }
    return {
        "global": {
            "headers": {},
            "query": {},
        },
        "endpoints": endpoints,
    }


def results_to_dict(results: list[RunResult]) -> list[dict[str, Any]]:
    return [asdict(item) for item in results]


def run_endpoints(config: AppConfig, endpoints: list[Endpoint], mock_data_file: str | None = None) -> list[RunResult]:
    session = requests.Session()
    token = login(session, config) if config.auth.enabled else None
    results: list[RunResult] = []
    mock_data = load_mock_data(mock_data_file or config.mock_data_file)

    for endpoint in endpoints:
        skip_reason = _should_skip(endpoint, config)
        if skip_reason:
            results.append(
                RunResult(
                    endpoint=f"{endpoint.http_method} {endpoint.full_path}",
                    status="skipped",
                    http_status=None,
                    duration_ms=0,
                    reason=skip_reason,
                    request=None,
                    response=None,
                )
            )
            continue

        path, query, path_params, headers, body = _build_request(endpoint, config, mock_data)
        full_path = _full_endpoint_path(endpoint, config)
        final_url_path = full_path[: -len(endpoint.full_path)] + path if full_path.endswith(endpoint.full_path) else path
        url = f"{config.base_url}{final_url_path}"
        if _requires_auth(endpoint, config):
            if not token:
                results.append(
                    RunResult(
                        endpoint=f"{endpoint.http_method} {endpoint.full_path}",
                        status="failed",
                        http_status=None,
                        duration_ms=0,
                        reason="missing auth token",
                        request=_request_payload(endpoint, url, query, headers, body),
                        response=None,
                    )
                )
                continue
            headers[config.auth.token_header_name] = f"{config.auth.token_prefix}{token}"

        request_info = _request_payload(endpoint, url, query, headers, body)
        request_info["path"] = path_params

        start = time.perf_counter()
        try:
            response = session.request(
                method=endpoint.http_method,
                url=url,
                params=query,
                headers=headers,
                json=body if isinstance(body, (dict, list, bool, int, float)) else None,
                data=body if isinstance(body, str) else None,
                timeout=config.default_timeout_seconds,
                verify=config.verify_tls,
            )
            duration_ms = int((time.perf_counter() - start) * 1000)
            status = "passed" if response.ok else "failed"
            results.append(
                RunResult(
                    endpoint=f"{endpoint.http_method} {endpoint.full_path}",
                    status=status,
                    http_status=response.status_code,
                    duration_ms=duration_ms,
                    reason="" if response.ok else response.text[:500],
                    request=request_info,
                    response={
                        "http_status": response.status_code,
                        "headers": dict(response.headers),
                        "json": _safe_json(response),
                        "text_preview": response.text[:1000],
                    },
                )
            )
        except Exception as exc:
            duration_ms = int((time.perf_counter() - start) * 1000)
            results.append(
                RunResult(
                    endpoint=f"{endpoint.http_method} {endpoint.full_path}",
                    status="failed",
                    http_status=None,
                    duration_ms=duration_ms,
                    reason=str(exc),
                    request=request_info,
                    response=None,
                )
            )

    return results
