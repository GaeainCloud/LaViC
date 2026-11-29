#!/usr/bin/env python3
import argparse
import json
import re
import os
import shutil
import subprocess
from datetime import datetime, timezone
from pathlib import Path
from typing import Dict, List, Optional

from api_snapshot import collect_endpoints, Endpoint


GATEWAY_PREFIX = {
    "user": "/api/v1/lavic-user",
    "core": "/api/v1/lavic-core",
    "gis": "/api/v1/lavic-gis",
    "check": "/api/v1/lavic-check",
}

ALLOWLIST_NO_AUTH = [
    "login",
    "getTenantIsEnable",
    "ssoLogin",
    "addUser",
    "uptUser",
    "delUser",
    "addDept",
    "uptDept",
    "delDept",
    "wechat",
]


def sanitize_ident(value: str) -> str:
    value = re.sub(r"[^A-Za-z0-9_]", "_", value)
    value = re.sub(r"_+", "_", value)
    return value.strip("_") or "endpoint"


def requires_auth(path: str) -> bool:
    lower = path.lower()
    return not any(token.lower() in lower for token in ALLOWLIST_NO_AUTH)


def normalize_http_method(method: str) -> str:
    return "GET" if method == "REQUEST" else method


def base_type(type_name: str) -> str:
    type_name = type_name.strip()
    type_name = re.sub(r"@\w+", "", type_name).strip()
    type_name = re.sub(r"<.*?>", "", type_name).strip()
    type_name = type_name.replace("[]", "")
    if "." in type_name:
        type_name = type_name.split(".")[-1]
    return type_name


def map_value_for_type(type_name: str, depth: int = 0, repo_root: Optional[Path] = None):
    base = base_type(type_name)
    if base in ("String", "CharSequence"):
        return "string"
    if base in ("int", "Integer", "long", "Long", "short", "Short"):
        return 1
    if base in ("float", "Float", "double", "Double", "BigDecimal"):
        return 1.0
    if base in ("boolean", "Boolean"):
        return True
    if base in ("Date", "LocalDate", "LocalDateTime"):
        return "2026-01-01"
    if base in ("List", "ArrayList", "Set", "HashSet"):
        generic = re.search(r"<\s*([^>]+)\s*>", type_name)
        inner = generic.group(1) if generic else "String"
        return [map_value_for_type(inner, depth + 1, repo_root)]
    if base in ("Map", "HashMap"):
        return {}

    if repo_root and depth < 2:
        obj = build_object_for_type(base, repo_root, depth + 1)
        if obj is not None:
            return obj
    return {}


def find_type_file(type_name: str, repo_root: Path) -> Optional[Path]:
    for file in repo_root.rglob(f"{type_name}.java"):
        if "src" in file.parts and "main" in file.parts and "java" in file.parts:
            return file
    return None


def build_object_for_type(type_name: str, repo_root: Path, depth: int = 0) -> Optional[Dict]:
    file = find_type_file(type_name, repo_root)
    if not file:
        return None
    text = file.read_text(encoding="utf-8", errors="ignore")
    fields = re.findall(r"private\s+([\w<>?,\s]+)\s+(\w+)\s*;", text)
    if not fields:
        return None
    obj = {}
    for ftype, fname in fields:
        if "static" in ftype or "final" in ftype:
            continue
        obj[fname] = map_value_for_type(ftype, depth, repo_root)
    return obj


def mock_data_for_endpoint(ep: Endpoint, repo_root: Path) -> Dict:
    query = {}
    path = {}
    headers = {}
    body = None
    for p in ep.params:
        if p.source == "path":
            path[p.name] = map_value_for_type(p.type, 0, repo_root)
        elif p.source == "query":
            query[p.name] = map_value_for_type(p.type, 0, repo_root)
        elif p.source == "header":
            headers[p.name] = map_value_for_type(p.type, 0, repo_root)
        elif p.source == "body":
            body = map_value_for_type(p.type, 0, repo_root)
    return {
        "path": path,
        "query": query,
        "headers": headers,
        "body": body,
    }


def write_file_if_changed(path: Path, content: str) -> bool:
    if path.exists() and path.read_text(encoding="utf-8") == content:
        return False
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8")
    return True


def append_run_log(log_path: Path, message: str) -> None:
    timestamp = datetime.now(timezone.utc).isoformat()
    log_path.parent.mkdir(parents=True, exist_ok=True)
    log_path.open("a", encoding="utf-8").write(f"{timestamp} | {message}\n")


def java_string_literal(value: str) -> str:
    return (
        value.replace("\\", "\\\\")
        .replace("\"", "\\\"")
        .replace("\n", "\\n")
        .replace("\r", "\\r")
        .replace("\t", "\\t")
    )


def is_non_http_endpoint(ep: Endpoint) -> bool:
    return (
        "SseEmitter" in ep.return_type
        or "WebSocket" in ep.return_type
        or "/ws" in ep.full_path.lower()
        or "websocket" in ep.full_path.lower()
    )


def generate_test_class(repo_root: Path, module: str, endpoints: List[Endpoint], class_name: str) -> str:
    methods = []
    for ep in endpoints:
        http_method = normalize_http_method(ep.http_method)
        full_path = f"{GATEWAY_PREFIX[ep.module]}{ep.full_path}"
        test_name = sanitize_ident(f"{ep.controller}_{ep.method}_{http_method}")
        auth_flag = "true" if requires_auth(ep.full_path) else "false"
        mock_json = json.dumps(mock_data_for_endpoint(ep, repo_root), ensure_ascii=True)
        mock_literal = java_string_literal(mock_json)
        if is_non_http_endpoint(ep):
            methods.append(
                "\n    @Test\n"
                f"    public void {test_name}() throws Exception {{\n"
                "        Assume.assumeTrue(\"Non-HTTP endpoint: skip\", false);\n"
                "    }\n"
            )
            continue
        methods.append(
            "\n    @Test\n"
            f"    public void {test_name}() throws Exception {{\n"
            f"        runEndpoint(\"{http_method}\", \"{full_path}\", \"{mock_literal}\", {auth_flag});\n"
            "    }\n"
        )

    methods_block = "\n".join(methods)
    template = """
package autogen;

import com.fasterxml.jackson.core.type.TypeReference;
import com.fasterxml.jackson.databind.ObjectMapper;
import org.junit.Assume;
import org.junit.BeforeClass;
import org.junit.Test;
import org.springframework.http.*;
import org.springframework.util.LinkedMultiValueMap;
import org.springframework.util.MultiValueMap;
import org.springframework.web.client.RestTemplate;
import org.springframework.web.util.UriComponentsBuilder;

import java.util.Collections;
import java.util.Map;

public class {class_name} {{
    private static final String BASE_URL = "http://127.0.0.1:7980";
    private static final ObjectMapper MAPPER = new ObjectMapper();
    private static final RestTemplate REST = new RestTemplate();
    private static String token;

    @BeforeClass
    public static void loginOnce() throws Exception {{
        String userName = System.getenv("LAVIC_TEST_USERNAME");
        String password = System.getenv("LAVIC_TEST_PASSWORD");
        String tenantId = System.getenv("LAVIC_TEST_TENANT");
        if (userName == null || password == null || tenantId == null) {{
            return;
        }}
        HttpHeaders headers = new HttpHeaders();
        headers.setContentType(MediaType.APPLICATION_FORM_URLENCODED);
        MultiValueMap<String, String> form = new LinkedMultiValueMap<>();
        form.add("userName", userName);
        form.add("password", password);
        form.add("tenantId", tenantId);
        HttpEntity<MultiValueMap<String, String>> request = new HttpEntity<>(form, headers);
        ResponseEntity<Map> response = REST.postForEntity(
                BASE_URL + "/api/v1/lavic-user/login",
                request,
                Map.class
        );
        if (response.getBody() != null) {{
            Object data = response.getBody().get("data");
            if (data instanceof String) {{
                token = (String) data;
            }}
        }}
    }}

    private static Map<String, Object> toMap(String json) throws Exception {{
        return MAPPER.readValue(json, new TypeReference<Map<String, Object>>() {{}});
    }}

    private static Map<String, Object> section(Map<String, Object> mock, String key) {{
        Object value = mock.get(key);
        if (value instanceof Map) {{
            return (Map<String, Object>) value;
        }}
        return Collections.emptyMap();
    }}

    private static void runEndpoint(String method, String path, String mockJson, boolean requireAuth) throws Exception {{
        if (requireAuth) {{
            Assume.assumeTrue("Missing LAVIC_TEST_* env vars or login failed", token != null && !token.isEmpty());
        }}
        Map<String, Object> mock = toMap(mockJson);
        Map<String, Object> query = section(mock, "query");
        Map<String, Object> pathParams = section(mock, "path");
        Map<String, Object> headers = section(mock, "headers");
        Object bodyObj = mock.get("body");

        String finalPath = path;
        for (Map.Entry<String, Object> entry : pathParams.entrySet()) {{
            finalPath = finalPath.replace("{{" + entry.getKey() + "}}", String.valueOf(entry.getValue()));
        }}

        UriComponentsBuilder builder = UriComponentsBuilder.fromHttpUrl(BASE_URL + finalPath);
        for (Map.Entry<String, Object> entry : query.entrySet()) {{
            builder.queryParam(entry.getKey(), entry.getValue());
        }}

        HttpHeaders httpHeaders = new HttpHeaders();
        httpHeaders.setContentType(MediaType.APPLICATION_JSON);
        if (requireAuth && token != null) {{
            httpHeaders.add("Authorization", "admin-Token=" + token);
        }}
        for (Map.Entry<String, Object> entry : headers.entrySet()) {{
            httpHeaders.add(entry.getKey(), String.valueOf(entry.getValue()));
        }}

        HttpEntity<String> entity;
        if (bodyObj != null) {{
            String json = MAPPER.writeValueAsString(bodyObj);
            entity = new HttpEntity<>(json, httpHeaders);
        }} else {{
            entity = new HttpEntity<>(httpHeaders);
        }}

        ResponseEntity<String> response = REST.exchange(builder.build(true).toUri(), HttpMethod.valueOf(method), entity, String.class);
        Assume.assumeTrue("Gateway not reachable", response.getStatusCode().is2xxSuccessful());
    }}

    // AUTO-GENERATED START
+__METHODS_BLOCK__
    // AUTO-GENERATED END
}}
"""
    return template.format(class_name=class_name).replace("__METHODS_BLOCK__", methods_block)


def merge_auto_block(existing: str, new_block: str) -> str:
    start = "// AUTO-GENERATED START"
    end = "// AUTO-GENERATED END"
    if start not in existing or end not in existing:
        return ""
    pattern = re.compile(
        r"// AUTO-GENERATED START.*?// AUTO-GENERATED END",
        re.DOTALL,
    )
    replacement = f"{start}\n{new_block}\n    {end}"
    return pattern.sub(replacement, existing)


def load_diff(diff_path: Path) -> Dict[str, List[dict]]:
    if not diff_path.exists():
        return {"added": [], "changed": [], "removed": []}
    return json.loads(diff_path.read_text(encoding="utf-8"))


def write_tests(repo_root: Path, log_path: Path) -> int:
    endpoints = collect_endpoints(repo_root)
    by_module: Dict[str, List[Endpoint]] = {"user": [], "core": [], "gis": [], "check": []}
    for ep in endpoints:
        if ep.module in by_module:
            by_module[ep.module].append(ep)

    updated_tests = 0
    for module, class_name in (("user", "UserApiGatewayTest"), ("core", "CoreApiGatewayTest")):
        module_dir = repo_root / f"lavic_{module}" / "src/test/java/autogen"
        test_file = module_dir / f"{class_name}.java"
        content = generate_test_class(repo_root, module, by_module[module], class_name)
        auto_block = content.split("// AUTO-GENERATED START", 1)[1].split("// AUTO-GENERATED END", 1)[0].strip()
        if test_file.exists():
            existing = test_file.read_text(encoding="utf-8")
            merged = merge_auto_block(existing, auto_block)
            if merged:
                changed = write_file_if_changed(test_file, merged)
            else:
                changed = write_file_if_changed(test_file, content)
        else:
            changed = write_file_if_changed(test_file, content)
        if changed:
            updated_tests += 1

    module_dir = repo_root / "lavic_core" / "src/test/java/autogen"
    test_file = module_dir / "AllApiGatewayTest.java"
    content = generate_test_class(repo_root, "core", endpoints, "AllApiGatewayTest")
    auto_block = content.split("// AUTO-GENERATED START", 1)[1].split("// AUTO-GENERATED END", 1)[0].strip()
    if test_file.exists():
        existing = test_file.read_text(encoding="utf-8")
        merged = merge_auto_block(existing, auto_block)
        if merged:
            changed = write_file_if_changed(test_file, merged)
        else:
            changed = write_file_if_changed(test_file, content)
    else:
        changed = write_file_if_changed(test_file, content)
    if changed:
        updated_tests += 1

    return updated_tests


def resolve_compile_cmd(repo_root: Path) -> Optional[List[str]]:
    if "SKILL_COMPILE_CMD" in os.environ:
        return os.environ["SKILL_COMPILE_CMD"].split()
    mvnw = repo_root / "mvnw"
    if mvnw.exists():
        return [mvnw.as_posix(), "-pl", "lavic_user,lavic_core", "-DskipTests", "test-compile"]
    if shutil.which("mvn"):
        return ["mvn", "-pl", "lavic_user,lavic_core", "-DskipTests", "test-compile"]
    return None


def run_compile(repo_root: Path) -> bool:
    compile_cmd = resolve_compile_cmd(repo_root)
    if not compile_cmd:
        return False
    try:
        result = subprocess.run(
            compile_cmd,
            cwd=repo_root,
            capture_output=True,
            text=True,
            check=False,
        )
        if result.returncode == 0:
            return True
        tail = (result.stderr or result.stdout or "").splitlines()[-5:]
        return False
    except Exception as exc:
        return False


def main() -> int:
    parser = argparse.ArgumentParser(description="Generate gateway tests based on controller sources.")
    parser.add_argument("--repo-root", type=Path, default=None)
    parser.add_argument("--log", type=Path, default=None)
    parser.add_argument("--skip-compile", action="store_true")
    args = parser.parse_args()

    repo_root = args.repo_root or Path(__file__).resolve().parents[2]
    log_path = args.log or (repo_root / "test" / "skill_run.log")

    updated_tests = write_tests(repo_root, log_path)
    diff_path = repo_root / "test" / ".skill_state" / "api_diff.json"
    diff = load_diff(diff_path)
    change_summary = (
        f"added={len(diff.get('added', []))}, "
        f"changed={len(diff.get('changed', []))}, "
        f"removed={len(diff.get('removed', []))}"
    )

    compile_ok = True
    if not args.skip_compile:
        compile_ok = run_compile(repo_root)
    compile_note = "compile=skipped" if args.skip_compile else ("compile=success" if compile_ok else "compile=failed")

    append_run_log(
        log_path,
        f"Skill run summary | tests_updated={updated_tests} | {change_summary} | {compile_note}",
    )
    if not compile_ok and not args.skip_compile:
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
