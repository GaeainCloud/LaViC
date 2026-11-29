#!/usr/bin/env python3
"""A small YAML reader/writer for common Spring application.yml structures."""

from __future__ import annotations

import re
from pathlib import Path
from typing import Any, List, Optional, Tuple


Line = Tuple[int, str]
ANCHOR_OR_ALIAS_RE = re.compile(r"(^|[\s\[{,])([&*][A-Za-z0-9_-]+)(?=$|[\s\]},,:])")
BLOCK_SCALAR_SUFFIXES = (": |", ": >", ": |-", ": |+", ": >-", ": >+")


def _strip_comments(raw: str) -> str:
    in_single = False
    in_double = False
    result: List[str] = []
    for char in raw:
        if char == "'" and not in_double:
            in_single = not in_single
        elif char == '"' and not in_single:
            in_double = not in_double
        elif char == "#" and not in_single and not in_double:
            break
        result.append(char)
    return "".join(result).rstrip()


def _prepare_lines(text: str) -> List[Line]:
    prepared: List[Line] = []
    for raw_line in text.splitlines():
        stripped = raw_line.strip()
        if stripped.endswith(BLOCK_SCALAR_SUFFIXES) or stripped.startswith(("- |", "- >", "|", ">")):
            raise ValueError("Block scalar YAML syntax is not supported by this tool")
        if ANCHOR_OR_ALIAS_RE.search(raw_line):
            raise ValueError("YAML anchors and aliases are not supported by this tool")
        cleaned = _strip_comments(raw_line)
        if not cleaned.strip():
            continue
        indent = len(cleaned) - len(cleaned.lstrip(" "))
        prepared.append((indent, cleaned.strip()))
    return prepared


def _split_key_value(content: str) -> Tuple[str, Optional[str]]:
    if ":" not in content:
        return content, None
    key, value = content.split(":", 1)
    return key.strip(), value.strip()


def _parse_scalar(value: str) -> Any:
    if value == "":
        return ""
    lowered = value.lower()
    if lowered == "true":
        return True
    if lowered == "false":
        return False
    if lowered in {"null", "~"}:
        return None
    if value.startswith(("'", '"')) and value.endswith(("'", '"')) and len(value) >= 2:
        return value[1:-1]
    try:
        if value.startswith("0") and value not in {"0", "0.0"} and not value.startswith("0."):
            raise ValueError
        return int(value)
    except ValueError:
        pass
    try:
        return float(value)
    except ValueError:
        return value


def _parse_block(lines: List[Line], index: int, indent: int) -> Tuple[Any, int]:
    if lines[index][1].startswith("- "):
        return _parse_list(lines, index, indent)
    return _parse_dict(lines, index, indent)


def _parse_dict(lines: List[Line], index: int, indent: int) -> Tuple[Any, int]:
    result = {}
    while index < len(lines):
        current_indent, content = lines[index]
        if current_indent < indent:
            break
        if current_indent > indent:
            raise ValueError(f"Unexpected indentation near: {content}")
        if content.startswith("- "):
            break
        key, raw_value = _split_key_value(content)
        index += 1
        if raw_value is None:
            result[key] = content
            continue
        if raw_value != "":
            result[key] = _parse_scalar(raw_value)
            continue
        if index < len(lines) and lines[index][0] > indent:
            child, index = _parse_block(lines, index, lines[index][0])
            result[key] = child
        else:
            result[key] = None
    return result, index


def _parse_list(lines: List[Line], index: int, indent: int) -> Tuple[Any, int]:
    result = []
    while index < len(lines):
        current_indent, content = lines[index]
        if current_indent < indent:
            break
        if current_indent != indent or not content.startswith("- "):
            break
        item_content = content[2:].strip()
        index += 1
        if item_content == "":
            if index < len(lines) and lines[index][0] > indent:
                child, index = _parse_block(lines, index, lines[index][0])
                result.append(child)
            else:
                result.append(None)
            continue
        key, raw_value = _split_key_value(item_content)
        if raw_value is None:
            result.append(_parse_scalar(item_content))
            continue
        item = {}
        if raw_value != "":
            item[key] = _parse_scalar(raw_value)
        elif index < len(lines) and lines[index][0] > indent:
            child, index = _parse_block(lines, index, lines[index][0])
            item[key] = child
        else:
            item[key] = None
        if index < len(lines) and lines[index][0] > indent:
            child, index = _parse_block(lines, index, lines[index][0])
            if isinstance(child, dict):
                item.update(child)
            else:
                item["_items"] = child
        result.append(item)
    return result, index


def load_yaml(path: Path) -> Any:
    text = path.read_text(encoding="utf-8")
    lines = _prepare_lines(text)
    if not lines:
        return {}
    data, _ = _parse_block(lines, 0, lines[0][0])
    return data


def _format_scalar(value: Any) -> str:
    if value is None:
        return "null"
    if isinstance(value, bool):
        return "true" if value else "false"
    if isinstance(value, (int, float)):
        return str(value)
    text = str(value)
    if text == "" or any(ch in text for ch in [":", "#", "{", "}", "[", "]"]) or text != text.strip():
        return '"' + text.replace('"', '\\"') + '"'
    return text


def _dump(data: Any, indent: int = 0) -> List[str]:
    prefix = " " * indent
    if isinstance(data, dict):
        lines: List[str] = []
        for key, value in data.items():
            if isinstance(value, (dict, list)):
                lines.append(f"{prefix}{key}:")
                lines.extend(_dump(value, indent + 2))
            else:
                lines.append(f"{prefix}{key}: {_format_scalar(value)}")
        return lines
    if isinstance(data, list):
        lines = []
        for item in data:
            if isinstance(item, dict):
                first = True
                for key, value in item.items():
                    if first and not isinstance(value, (dict, list)):
                        lines.append(f"{prefix}- {key}: {_format_scalar(value)}")
                        first = False
                    elif first:
                        lines.append(f"{prefix}- {key}:")
                        lines.extend(_dump(value, indent + 4))
                        first = False
                    elif isinstance(value, (dict, list)):
                        lines.append(f"{prefix}  {key}:")
                        lines.extend(_dump(value, indent + 4))
                    else:
                        lines.append(f"{prefix}  {key}: {_format_scalar(value)}")
                if first:
                    lines.append(f"{prefix}- {{}}")
            elif isinstance(item, list):
                lines.append(f"{prefix}-")
                lines.extend(_dump(item, indent + 2))
            else:
                lines.append(f"{prefix}- {_format_scalar(item)}")
        return lines
    return [f"{prefix}{_format_scalar(data)}"]


def dump_yaml(path: Path, data: Any) -> None:
    text = "\n".join(_dump(data)) + "\n"
    path.write_text(text, encoding="utf-8")
