from __future__ import annotations

import json
import re
from pathlib import Path
from typing import Any

import yaml

from .models import Endpoint, ParamInfo


MAPPING_ANN = {
    "GetMapping": "GET",
    "PostMapping": "POST",
    "PutMapping": "PUT",
    "DeleteMapping": "DELETE",
    "PatchMapping": "PATCH",
    "RequestMapping": "REQUEST",
}


def normalize_path(prefix: str, path: str) -> str:
    prefix = prefix or ""
    path = path or ""
    if prefix and not prefix.startswith("/"):
        prefix = "/" + prefix
    if path and not path.startswith("/"):
        path = "/" + path
    return re.sub(r"//+", "/", f"{prefix}{path}" or "/")


def split_params(params: str) -> list[str]:
    parts: list[str] = []
    buf: list[str] = []
    depth = 0
    for ch in params:
        if ch == "<":
            depth += 1
        elif ch == ">" and depth > 0:
            depth -= 1
        elif ch == "," and depth == 0:
            part = "".join(buf).strip()
            if part:
                parts.append(part)
            buf = []
            continue
        buf.append(ch)
    tail = "".join(buf).strip()
    if tail:
        parts.append(tail)
    return parts


def extract_annotation_args(annotation: str) -> str:
    match = re.search(r"@\w+\((.*?)\)", annotation, flags=re.DOTALL)
    return match.group(1) if match else ""


def extract_path_from_args(args: str) -> str:
    named = re.search(r"(?:value|path)\s*=\s*\{?\s*\"([^\"]+)\"", args)
    if named:
        return named.group(1)
    plain = re.search(r"\"([^\"]+)\"", args)
    return plain.group(1) if plain else ""


def extract_http_method(args: str) -> str | None:
    match = re.search(r"RequestMethod\.([A-Z]+)", args)
    return match.group(1) if match else None


def parse_java_param(raw: str) -> ParamInfo | None:
    source = "unknown"
    required = False
    if "@RequestBody" in raw:
        source = "body"
    elif "@RequestParam" in raw:
        source = "query"
        required = "required = true" in raw or "required=true" in raw
    elif "@PathVariable" in raw:
        source = "path"
        required = True
    elif "@RequestHeader" in raw:
        source = "header"

    cleaned = re.sub(r"@\w+(?:\([^)]*\))?\s*", "", raw)
    cleaned = re.sub(r"\bfinal\b\s*", "", cleaned)
    tokens = cleaned.strip().split()
    if len(tokens) < 2:
        return None
    return ParamInfo(name=tokens[-1], type=" ".join(tokens[:-1]), source=source, required=required)


def infer_service(path: Path) -> str | None:
    for module in ("lavic_user", "lavic_core", "lavic_gis", "lavic_check"):
        if module in path.parts:
            return module.replace("lavic_", "")
    return None


def parse_java_controller(path: Path) -> list[Endpoint]:
    text = path.read_text(encoding="utf-8", errors="ignore")
    class_match = re.search(r"\bclass\s+(\w+)\b", text)
    if not class_match:
        return []
    controller = class_match.group(1)
    service = infer_service(path)
    if not service:
        return []

    class_mapping = ""
    class_block = text[: class_match.start()]
    for ann in re.findall(r"@RequestMapping\([^)]*\)", class_block):
        candidate = extract_path_from_args(extract_annotation_args(ann))
        if candidate:
            class_mapping = candidate
            break
    if not class_mapping:
        for ann in re.findall(r"@Controller\([^)]*\)", class_block):
            candidate = extract_path_from_args(extract_annotation_args(ann))
            if candidate:
                class_mapping = candidate
                break

    endpoints: list[Endpoint] = []
    pending: tuple[str, str] | None = None
    method_lines: list[str] = []
    balance = 0
    started = False

    def flush(signature: str, ann_name: str, args: str) -> None:
        method_match = re.search(
            r"(public|protected|private)\s+([^\s]+(?:\s*<[^>]+>)?)\s+(\w+)\s*\((.*)\)",
            signature,
            re.DOTALL,
        )
        if not method_match:
            return
        method_name = method_match.group(3)
        params = [item for item in (parse_java_param(piece) for piece in split_params(method_match.group(4))) if item]
        request_body = next((item.type for item in params if item.source == "body"), None)
        path_part = extract_path_from_args(args)
        http_method = MAPPING_ANN.get(ann_name, "REQUEST")
        if ann_name == "RequestMapping":
            http_method = extract_http_method(args) or http_method
        endpoints.append(
            Endpoint(
                service=service,
                controller=controller,
                method_name=method_name,
                http_method=http_method,
                path=path_part,
                full_path=normalize_path(class_mapping, path_part),
                params=params,
                request_body_type=request_body,
                source_file=str(path),
            )
        )

    for line in text.splitlines():
        stripped = line.strip()
        ann = re.match(r"@(\w+)(?:\((.*)\))?", stripped)
        if ann and ann.group(1) in MAPPING_ANN:
            pending = (ann.group(1), ann.group(2) or "")
            method_lines = []
            balance = 0
            started = False
            continue
        if not pending:
            continue
        if stripped.startswith("@"):
            continue
        method_lines.append(stripped)
        if "(" in stripped:
            started = True
        if started:
            balance += stripped.count("(") - stripped.count(")")
            if balance <= 0:
                flush(" ".join(method_lines), pending[0], pending[1])
                pending = None

    return endpoints


def discover_from_java(source_dir: str | Path) -> list[Endpoint]:
    root = Path(source_dir)
    endpoints: list[Endpoint] = []
    for file_path in root.rglob("*Controller*.java"):
        if "lavic_gateway" in file_path.parts:
            continue
        endpoints.extend(parse_java_controller(file_path))
    return endpoints


def _schema_to_params(schema: dict[str, Any], location: str) -> list[ParamInfo]:
    items: list[ParamInfo] = []
    for item in schema.get("parameters", []):
        name = item.get("name", "param")
        source = item.get("in", location)
        schema_type = ((item.get("schema") or {}).get("type")) or "string"
        required = bool(item.get("required", False))
        items.append(ParamInfo(name=name, type=schema_type, source=source, required=required))
    return items


def _body_schema(operation: dict[str, Any]) -> tuple[str | None, dict[str, Any] | None]:
    request_body = operation.get("requestBody") or {}
    content = request_body.get("content") or {}
    for content_type, spec in content.items():
        schema = spec.get("schema")
        if schema:
            return content_type, schema
    return None, None


def _load_spec(path: Path) -> dict[str, Any]:
    text = path.read_text(encoding="utf-8")
    if path.suffix.lower() == ".json":
        return json.loads(text)
    return yaml.safe_load(text)


def discover_from_openapi(spec_path: str | Path, service: str = "unknown") -> list[Endpoint]:
    spec = _load_spec(Path(spec_path))
    endpoints: list[Endpoint] = []
    for path, path_item in (spec.get("paths") or {}).items():
        for method, operation in path_item.items():
            lower = method.lower()
            if lower not in {"get", "post", "put", "delete", "patch"}:
                continue
            params = _schema_to_params(operation, "query")
            body_type, body_schema = _body_schema(operation)
            endpoints.append(
                Endpoint(
                    service=service,
                    controller=(operation.get("tags") or ["OpenAPI"])[0],
                    method_name=operation.get("operationId", path.strip("/").replace("/", "_") or "root"),
                    http_method=lower.upper(),
                    path=path,
                    full_path=path,
                    params=params,
                    request_body_type=body_type,
                    request_body_schema=body_schema,
                    source_file=str(spec_path),
                )
            )
    return endpoints
