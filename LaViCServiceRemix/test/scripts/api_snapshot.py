#!/usr/bin/env python3
import argparse
import hashlib
import json
import re
from dataclasses import dataclass, asdict
from datetime import datetime, timezone
from pathlib import Path
from typing import List, Optional, Tuple


MAPPING_ANN = {
    "GetMapping": "GET",
    "PostMapping": "POST",
    "PutMapping": "PUT",
    "DeleteMapping": "DELETE",
    "PatchMapping": "PATCH",
    "RequestMapping": "REQUEST",
}


@dataclass
class ParamInfo:
    name: str
    type: str
    source: str


@dataclass
class Endpoint:
    module: str
    controller: str
    method: str
    http_method: str
    path: str
    full_path: str
    params: List[ParamInfo]
    request_body_type: Optional[str]
    return_type: str
    source_file: str
    signature_hash: str
    signature: str


def remove_comments(text: str) -> str:
    text = re.sub(r"/\\*.*?\\*/", "", text, flags=re.DOTALL)
    text = re.sub(r"//.*?$", "", text, flags=re.MULTILINE)
    return text


def extract_annotation_args(ann: str) -> str:
    m = re.search(r"@\w+\((.*?)\)", ann, flags=re.DOTALL)
    return m.group(1) if m else ""


def extract_path_from_args(args: str) -> Optional[str]:
    # Prefer value/path if present; otherwise use the first quoted string
    m = re.search(r"(?:value|path)\s*=\s*\{?\s*\"([^\"]+)\"", args)
    if m:
        return m.group(1)
    m = re.search(r"\"([^\"]+)\"", args)
    if m:
        return m.group(1)
    return None


def extract_http_method(args: str) -> Optional[str]:
    m = re.search(r"RequestMethod\.([A-Z]+)", args)
    return m.group(1) if m else None


def normalize_path(prefix: str, path: str) -> str:
    if not prefix:
        prefix = ""
    if not path:
        path = ""
    if prefix and not prefix.startswith("/"):
        prefix = "/" + prefix
    if path and not path.startswith("/"):
        path = "/" + path
    full = (prefix + path) or "/"
    return re.sub(r"//+", "/", full)


def split_params(params: str) -> List[str]:
    parts = []
    buf = []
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


def parse_param(param: str) -> Optional[ParamInfo]:
    source = "unknown"
    if "@RequestBody" in param:
        source = "body"
    elif "@RequestParam" in param:
        source = "query"
    elif "@PathVariable" in param:
        source = "path"
    elif "@RequestHeader" in param:
        source = "header"

    # remove annotations and modifiers
    param = re.sub(r"@\w+(?:\([^)]*\))?\s*", "", param)
    param = re.sub(r"\bfinal\b\s*", "", param)
    param = re.sub(r"\b@\w+\b\s*", "", param)
    tokens = param.strip().split()
    if len(tokens) < 2:
        return None
    name = tokens[-1].strip()
    ptype = " ".join(tokens[:-1]).strip()
    return ParamInfo(name=name, type=ptype, source=source)


def parse_controller_file(path: Path, module: str) -> List[Endpoint]:
    text = path.read_text(encoding="utf-8", errors="ignore")
    class_match = re.search(r"\bclass\s+(\w+)\b", text)
    if not class_match:
        return []
    controller = class_match.group(1)
    class_block = text[: class_match.start()]
    class_mapping = ""
    for ann in re.findall(r"@RequestMapping\([^)]*\)", class_block):
        args = extract_annotation_args(ann)
        candidate = extract_path_from_args(args)
        if candidate:
            class_mapping = candidate
            break

    endpoints = []
    lines = text.splitlines()
    pending_mapping = None  # (ann_name, args)
    method_sig_buf = []
    paren_balance = 0
    paren_started = False

    def consume_method(signature: str, ann_name: str, args: str):
        nonlocal endpoints
        method_match = re.search(
            r"(public|protected|private)\s+([^\s]+(?:\s*<[^>]+>)?)\s+(\w+)\s*\((.*)\)",
            signature,
            re.DOTALL,
        )
        if not method_match:
            return
        return_type = method_match.group(2)
        method_name = method_match.group(3)
        params_raw = method_match.group(4)
        param_list = [p for p in (parse_param(x) for x in split_params(params_raw)) if p]
        request_body_type = None
        for p in param_list:
            if p.source == "body":
                request_body_type = p.type
                break

        path_part = extract_path_from_args(args) or ""
        http_method = MAPPING_ANN.get(ann_name, "REQUEST")
        if ann_name == "RequestMapping":
            http_method = extract_http_method(args) or http_method

        full_path = normalize_path(class_mapping, path_part)
        signature_payload = {
            "module": module,
            "controller": controller,
            "method": method_name,
            "http_method": http_method,
            "path": path_part,
            "full_path": full_path,
            "params": [asdict(p) for p in param_list],
            "request_body_type": request_body_type,
            "return_type": return_type,
        }
        signature_str = (
            f"{http_method} {full_path} "
            f"params={[(p.name, p.type, p.source) for p in param_list]} "
            f"body={request_body_type or ''} return={return_type}"
        )
        signature_hash = hashlib.sha1(
            json.dumps(signature_payload, sort_keys=True).encode("utf-8")
        ).hexdigest()
        endpoints.append(
            Endpoint(
                module=module,
                controller=controller,
                method=method_name,
                http_method=http_method,
                path=path_part,
                full_path=full_path,
                params=param_list,
                request_body_type=request_body_type,
                return_type=return_type,
                source_file=str(path),
                signature_hash=signature_hash,
                signature=signature_str,
            )
        )

    for line in lines:
        stripped = line.strip()
        if stripped.startswith("//") or stripped.startswith("/*") or stripped.startswith("*") or stripped.startswith("*/"):
            continue

        ann_match = re.match(r"@(\w+)(?:\((.*)\))?", stripped)
        if ann_match and ann_match.group(1) in MAPPING_ANN:
            pending_mapping = (ann_match.group(1), ann_match.group(2) or "")
            method_sig_buf = []
            paren_balance = 0
            paren_started = False
            continue

        if pending_mapping:
            if stripped.startswith("@"):
                continue
            method_sig_buf.append(stripped)
            if "(" in stripped:
                paren_started = True
            if paren_started:
                paren_balance += stripped.count("(") - stripped.count(")")
                if paren_balance <= 0:
                    signature = " ".join(method_sig_buf)
                    consume_method(signature, pending_mapping[0], pending_mapping[1])
                    pending_mapping = None
                    method_sig_buf = []
                    paren_balance = 0
                    paren_started = False

    return endpoints


def infer_module(path: Path) -> Optional[str]:
    for module in ("lavic_user", "lavic_core", "lavic_gis", "lavic_check"):
        if module in path.parts:
            return module.replace("lavic_", "")
    return None


def collect_endpoints(repo_root: Path) -> List[Endpoint]:
    endpoints: List[Endpoint] = []
    for file in repo_root.rglob("*Controller*.java"):
        if "lavic_gateway" in file.parts:
            continue
        module = infer_module(file)
        if not module:
            continue
        endpoints.extend(parse_controller_file(file, module))
    return endpoints


def diff_snapshots(old: dict, new: dict) -> Tuple[List[dict], List[dict], List[dict]]:
    def key_of(ep: dict) -> str:
        return f"{ep['module']}|{ep['http_method']}|{ep['full_path']}|{ep['controller']}"

    old_map = {key_of(ep): ep for ep in old.get("endpoints", [])}
    new_map = {key_of(ep): ep for ep in new.get("endpoints", [])}

    added, changed, removed = [], [], []
    for key, ep in new_map.items():
        if key not in old_map:
            added.append(ep)
        else:
            if ep.get("signature_hash") != old_map[key].get("signature_hash"):
                changed.append(ep)
    for key, ep in old_map.items():
        if key not in new_map:
            removed.append(ep)
    return added, changed, removed


def main() -> int:
    parser = argparse.ArgumentParser(description="Generate API snapshot from controller sources.")
    parser.add_argument("--repo-root", type=Path, default=None)
    parser.add_argument(
        "--out",
        type=Path,
        default=None,
        help="Snapshot output file (default: test/.skill_state/api_snapshot.json)",
    )
    parser.add_argument("--log", type=Path, default=None, help="Append change log entries")
    parser.add_argument(
        "--diff-out",
        type=Path,
        default=None,
        help="Write diff JSON (default: test/.skill_state/api_diff.json)",
    )
    args = parser.parse_args()

    repo_root = args.repo_root or Path(__file__).resolve().parents[2]
    out_path = args.out or (repo_root / "test" / ".skill_state" / "api_snapshot.json")
    diff_out = args.diff_out or (repo_root / "test" / ".skill_state" / "api_diff.json")

    endpoints = collect_endpoints(repo_root)
    endpoints_sorted = sorted(
        endpoints, key=lambda e: (e.module, e.http_method, e.full_path, e.controller, e.method)
    )
    snapshot = {
        "signature_version": 1,
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "endpoints": [asdict(e) for e in endpoints_sorted],
    }

    previous = None
    if out_path.exists():
        previous = json.loads(out_path.read_text(encoding="utf-8"))

    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(snapshot, ensure_ascii=True, indent=2), encoding="utf-8")

    if previous:
        added, changed, removed = diff_snapshots(previous, snapshot)
        print(f"added: {len(added)}, changed: {len(changed)}, removed: {len(removed)}")
        diff_payload = {
            "generated_at": datetime.now(timezone.utc).isoformat(),
            "added": added,
            "changed": changed,
            "removed": removed,
        }
        diff_out.parent.mkdir(parents=True, exist_ok=True)
        diff_out.write_text(json.dumps(diff_payload, ensure_ascii=True, indent=2), encoding="utf-8")
    else:
        print(f"snapshot created with {len(endpoints_sorted)} endpoints")
        diff_payload = {
            "generated_at": datetime.now(timezone.utc).isoformat(),
            "added": snapshot.get("endpoints", []),
            "changed": [],
            "removed": [],
        }
        diff_out.parent.mkdir(parents=True, exist_ok=True)
        diff_out.write_text(json.dumps(diff_payload, ensure_ascii=True, indent=2), encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
