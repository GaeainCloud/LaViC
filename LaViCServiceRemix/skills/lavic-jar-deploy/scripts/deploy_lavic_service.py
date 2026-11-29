#!/usr/bin/env python3
"""Deploy LaViC service jars to a remote host over SSH/SCP."""

from __future__ import annotations

import argparse
import json
import shlex
import shutil
import subprocess
import sys
import tempfile
from dataclasses import dataclass
from datetime import datetime
from pathlib import Path
from typing import Optional

ROOT = Path(__file__).resolve().parents[3]
SCRIPT_DIR = Path(__file__).resolve().parent
COMPARE_SCRIPT = SCRIPT_DIR / "compare_yml.py"
DEFAULT_SERVER_FILE = SCRIPT_DIR.parent / "references" / "servers.example.json"


@dataclass(frozen=True)
class ModuleMeta:
    name: str
    jar_relpath: str
    config_dir: str


MODULES = {
    "lavic_gateway": ModuleMeta(
        name="lavic_gateway",
        jar_relpath="lavic_gateway/target/gateway.jar",
        config_dir="lavic_gateway/src/main/resources",
    ),
    "lavic_user": ModuleMeta(
        name="lavic_user",
        jar_relpath="lavic_user/target/user.jar",
        config_dir="lavic_user/src/main/resources",
    ),
    "lavic_core": ModuleMeta(
        name="lavic_core",
        jar_relpath="lavic_core/target/core.jar",
        config_dir="lavic_core/src/main/resources",
    ),
    "lavic_gis": ModuleMeta(
        name="lavic_gis",
        jar_relpath="lavic_gis/target/gis.jar",
        config_dir="lavic_gis/src/main/resources",
    ),
    "lavic_check": ModuleMeta(
        name="lavic_check",
        jar_relpath="lavic_check/target/check.jar",
        config_dir="lavic_check/src/main/resources",
    ),
}

DEPLOY_MODES = ["manual", "systemd", "script", "direct", "windows-service"]
DEPLOY_ARG_KEYS = {
    "host",
    "user",
    "port",
    "remote_jar",
    "remote_config",
    "profile",
    "restart_cmd",
    "deploy_mode",
    "remote_os",
    "service_name",
    "script_path",
    "script_args",
    "run_dir",
    "start_command",
    "process_keyword",
    "health_check_url",
    "skip_build",
    "upload_merged_config",
    "mvn_cmd",
}


def require_command(name: str) -> None:
    if shutil.which(name) is None:
        raise SystemExit(f"Required command not found in PATH: {name}")


def run(cmd: list[str], *, cwd: Optional[Path] = None) -> None:
    print("+", " ".join(shlex.quote(part) for part in cmd))
    subprocess.run(cmd, cwd=str(cwd) if cwd else None, check=True)


def remote_target(user: str, host: str, path: str) -> str:
    return f"{user}@{host}:{path}"


def load_server_profile(server_file: Path, server_name: str, module: str) -> dict:
    data = json.loads(server_file.read_text(encoding="utf-8"))
    servers = data.get("servers", {})
    if server_name not in servers:
        raise SystemExit(f"Server profile not found: {server_name}")
    profile = dict(servers[server_name])
    module_overrides = profile.pop("modules", {})
    if module in module_overrides:
        profile.update(module_overrides[module])
    return profile


def apply_server_profile(args: argparse.Namespace) -> argparse.Namespace:
    if not args.server_name:
        return args
    server_file = Path(args.server_file or DEFAULT_SERVER_FILE)
    if not server_file.exists():
        raise SystemExit(f"Server file not found: {server_file}")
    profile = load_server_profile(server_file, args.server_name, args.module)
    for key, value in profile.items():
        if key not in DEPLOY_ARG_KEYS:
            continue
        current = getattr(args, key, None)
        if current in (None, "") or (isinstance(current, bool) and current is False):
            setattr(args, key, value)
    return args


def build_restart_command(args: argparse.Namespace) -> str:
    if args.restart_cmd:
        return args.restart_cmd

    mode = args.deploy_mode
    if mode == "manual":
        raise SystemExit("--restart-cmd is required when --deploy-mode manual is used")

    if mode == "systemd":
        if not args.service_name:
            raise SystemExit("--service-name is required for --deploy-mode systemd")
        return f"systemctl restart {shlex.quote(args.service_name)}"

    if mode == "script":
        if not args.script_path:
            raise SystemExit("--script-path is required for --deploy-mode script")
        if args.script_args:
            return f"{shlex.quote(args.script_path)} {args.script_args}"
        return shlex.quote(args.script_path)

    if mode == "direct":
        if not args.run_dir:
            raise SystemExit("--run-dir is required for --deploy-mode direct")
        if not args.start_command:
            raise SystemExit("--start-command is required for --deploy-mode direct")
        steps = [f"cd {shlex.quote(args.run_dir)}"]
        if args.process_keyword:
            steps.append(f"(pkill -f {shlex.quote(args.process_keyword)} || true)")
        steps.append(args.start_command)
        return " && ".join(steps)

    if mode == "windows-service":
        if not args.service_name:
            raise SystemExit("--service-name is required for --deploy-mode windows-service")
        return f'powershell -Command "Restart-Service -Name \'{args.service_name}\' -Force"'

    raise SystemExit(f"Unsupported deploy mode: {mode}")


def build_backup_command(remote_path: str, remote_os: str, timestamp: str) -> str:
    if remote_os == "windows":
        return (
            "powershell -Command "
            f"\"Copy-Item -Path '{remote_path}' -Destination '{remote_path}.bak-{timestamp}' -Force\""
        )
    quoted = shlex.quote(remote_path)
    return f"cp {quoted} {quoted}.bak-{timestamp}"


def build_replace_command(tmp_path: str, target_path: str, remote_os: str) -> str:
    if remote_os == "windows":
        return (
            "powershell -Command "
            f"\"Move-Item -Path '{tmp_path}' -Destination '{target_path}' -Force\""
        )
    return f"mv {shlex.quote(tmp_path)} {shlex.quote(target_path)}"


def resolve_local_config(module: str, profile: str) -> Path:
    meta = MODULES[module]
    config_root = ROOT / meta.config_dir
    candidates = []
    profile = (profile or "").strip().lower()
    if profile == "prd":
        candidates.append(config_root / "application-prd.yml")
    elif profile == "uat":
        candidates.append(config_root / "application-uat.yml")
    candidates.append(config_root / "application.yml")
    for candidate in candidates:
        if candidate.exists():
            return candidate
    raise SystemExit(f"No local application yml found for module {module}")


def resolve_local_jar(module: str) -> Path:
    jar_path = ROOT / MODULES[module].jar_relpath
    if not jar_path.exists():
        raise SystemExit(f"Jar not found. Build the module first: {jar_path}")
    return jar_path


def build_module(module: str, mvn_cmd: str) -> None:
    cmd = shlex.split(mvn_cmd) + ["-pl", module, "-am", "clean", "package", "-DskipTests"]
    run(cmd, cwd=ROOT)


def ssh_args(port: int) -> list[str]:
    return ["ssh", "-p", str(port), "-o", "BatchMode=yes"]


def scp_args(port: int) -> list[str]:
    return ["scp", "-P", str(port), "-o", "BatchMode=yes"]


def ssh_run(user: str, host: str, port: int, command: str) -> None:
    run(ssh_args(port) + [f"{user}@{host}", command])


def scp_fetch(user: str, host: str, port: int, remote_path: str, local_path: Path) -> None:
    run(scp_args(port) + [remote_target(user, host, remote_path), str(local_path)])


def scp_push(user: str, host: str, port: int, local_path: Path, remote_path: str) -> None:
    run(scp_args(port) + [str(local_path), remote_target(user, host, remote_path)])


def compare_config(
    module: str,
    user: str,
    host: str,
    port: int,
    remote_config: str,
    profile: str,
    output_dir: Path,
) -> dict:
    output_dir.mkdir(parents=True, exist_ok=True)
    local_config = resolve_local_config(module, profile)
    remote_copy = output_dir / f"{module}-remote.yml"
    merged_out = output_dir / f"{module}-merged.yml"
    report_out = output_dir / f"{module}-report.json"

    scp_fetch(user, host, port, remote_config, remote_copy)
    run(
        [
            sys.executable,
            str(COMPARE_SCRIPT),
            "--local",
            str(local_config),
            "--remote",
            str(remote_copy),
            "--merged-out",
            str(merged_out),
            "--report-out",
            str(report_out),
        ]
    )
    report = json.loads(report_out.read_text(encoding="utf-8"))
    report["local_config"] = str(local_config)
    report["remote_copy"] = str(remote_copy)
    report["merged_out"] = str(merged_out)
    return report


def deploy(args: argparse.Namespace) -> int:
    require_command("ssh")
    require_command("scp")
    if not args.skip_build:
        require_command(shlex.split(args.mvn_cmd)[0])
        build_module(args.module, args.mvn_cmd)

    jar_path = resolve_local_jar(args.module)
    timestamp = datetime.now().strftime("%Y%m%d%H%M%S")
    remote_tmp_jar = f"{args.remote_jar}.upload-{timestamp}"
    merged_config_path: Optional[Path] = None
    restart_command = build_restart_command(args)
    report = None

    with tempfile.TemporaryDirectory(prefix="lavic-deploy-") as tmpdir:
        temp_dir = Path(tmpdir)
        if args.remote_config:
            report = compare_config(
                args.module,
                args.user,
                args.host,
                args.port,
                args.remote_config,
                args.profile,
                temp_dir,
            )
            merged_config_path = Path(report["merged_out"])
            print(json.dumps(
                {
                    "missing_on_remote": report["missing_on_remote"],
                    "remote_only": report["remote_only"],
                    "value_conflicts": report["value_conflicts"],
                },
                ensure_ascii=False,
                indent=2,
            ))

        ssh_run(
            args.user,
            args.host,
            args.port,
            build_backup_command(args.remote_jar, args.remote_os, timestamp),
        )
        if args.remote_config:
            ssh_run(
                args.user,
                args.host,
                args.port,
                build_backup_command(args.remote_config, args.remote_os, timestamp),
            )

        scp_push(args.user, args.host, args.port, jar_path, remote_tmp_jar)
        ssh_run(
            args.user,
            args.host,
            args.port,
            build_replace_command(remote_tmp_jar, args.remote_jar, args.remote_os),
        )

        if args.upload_merged_config and args.remote_config and merged_config_path:
            scp_push(args.user, args.host, args.port, merged_config_path, args.remote_config)

        ssh_run(args.user, args.host, args.port, restart_command)

        if args.health_check_url:
            run(["curl", "-fsS", args.health_check_url])

    print(
        json.dumps(
            {
                "module": args.module,
                "jar": str(jar_path),
                "host": args.host,
                "remote_jar": args.remote_jar,
                "remote_config": args.remote_config,
                "deploy_mode": args.deploy_mode,
                "remote_os": args.remote_os,
                "restart_command": restart_command,
                "uploaded_merged_config": bool(args.upload_merged_config and args.remote_config),
                "config_missing_on_remote": [] if report is None else report["missing_on_remote"],
                "config_value_conflicts": [] if report is None else report["value_conflicts"],
            },
            ensure_ascii=False,
            indent=2,
        )
    )
    return 0


def do_compare(args: argparse.Namespace) -> int:
    require_command("scp")
    with tempfile.TemporaryDirectory(prefix="lavic-config-") as tmpdir:
        report = compare_config(
            args.module,
            args.user,
            args.host,
            args.port,
            args.remote_config,
            args.profile,
            Path(tmpdir),
        )
        print(json.dumps(report, ensure_ascii=False, indent=2))
    return 0


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Deploy LaViC service jars.")
    subparsers = parser.add_subparsers(dest="command", required=True)

    compare_parser = subparsers.add_parser("compare-config")
    compare_parser.add_argument("--module", choices=sorted(MODULES), required=True)
    compare_parser.add_argument("--server-file")
    compare_parser.add_argument("--server-name")
    compare_parser.add_argument("--host")
    compare_parser.add_argument("--user")
    compare_parser.add_argument("--port", type=int)
    compare_parser.add_argument("--remote-config")
    compare_parser.add_argument("--profile")
    compare_parser.set_defaults(func=do_compare)

    deploy_parser = subparsers.add_parser("deploy")
    deploy_parser.add_argument("--module", choices=sorted(MODULES), required=True)
    deploy_parser.add_argument("--server-file")
    deploy_parser.add_argument("--server-name")
    deploy_parser.add_argument("--host")
    deploy_parser.add_argument("--user")
    deploy_parser.add_argument("--port", type=int)
    deploy_parser.add_argument("--remote-jar")
    deploy_parser.add_argument("--remote-config")
    deploy_parser.add_argument("--profile")
    deploy_parser.add_argument("--restart-cmd")
    deploy_parser.add_argument("--deploy-mode", choices=DEPLOY_MODES)
    deploy_parser.add_argument("--remote-os", choices=["linux", "windows"])
    deploy_parser.add_argument("--service-name")
    deploy_parser.add_argument("--script-path")
    deploy_parser.add_argument("--script-args")
    deploy_parser.add_argument("--run-dir")
    deploy_parser.add_argument("--start-command")
    deploy_parser.add_argument("--process-keyword")
    deploy_parser.add_argument("--mvn-cmd")
    deploy_parser.add_argument("--skip-build", action="store_true")
    deploy_parser.add_argument("--upload-merged-config", action="store_true")
    deploy_parser.add_argument("--health-check-url")
    deploy_parser.set_defaults(func=deploy)

    return parser.parse_args()


def main() -> int:
    args = parse_args()
    if args.command in {"deploy", "compare-config"}:
        args = apply_server_profile(args)
    if args.command == "compare-config":
        if not args.host:
            raise SystemExit("--host is required")
        if not args.user:
            raise SystemExit("--user is required")
        if not args.remote_config:
            raise SystemExit("--remote-config is required")
    if args.command == "deploy":
        if args.port is None:
            args.port = 22
        if not args.profile:
            args.profile = "dev"
        if not args.deploy_mode:
            args.deploy_mode = "manual"
        if not args.remote_os:
            args.remote_os = "linux"
        if not args.mvn_cmd:
            args.mvn_cmd = "mvn"
        for field in ("host", "user", "remote_jar"):
            if not getattr(args, field):
                raise SystemExit(f"--{field.replace('_', '-')} is required")
    if args.command == "compare-config":
        if args.port is None:
            args.port = 22
        if not args.profile:
            args.profile = "dev"
    return args.func(args)


if __name__ == "__main__":
    raise SystemExit(main())
