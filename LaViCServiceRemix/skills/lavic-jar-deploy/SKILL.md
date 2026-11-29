---
name: lavic-jar-deploy
description: 为当前 LaViC 多模块 Maven 项目执行 JAR 部署、远端配置校验和上线操作。用于把指定模块打包成 jar、上传到目标服务器、备份并替换远端 jar、执行远端启动或重启命令，或比较服务器上的 application.yml、application-prd.yml、application-uat.yml 与本地配置差异，并在保留服务器现有值的前提下补齐缺失配置。
---

# Lavic Jar Deploy

## Overview

- Support `lavic_gateway`, `lavic_user`, `lavic_core`, `lavic_gis`, and `lavic_check`.
- Compare remote Spring YAML with local `application*.yml` before deployment.
- Keep remote values, only add keys that exist locally but are missing remotely.
- Support deployment by explicit restart command or by reusable deployment mode.
- Support loading deployment defaults from a server inventory JSON file.

## Decision Flow

1. Identify the target module and environment.
2. Load defaults from a server inventory when available.
3. Compare remote config before uploading anything.
4. Build the jar.
5. Upload jar, optionally upload merged config, then restart the service.

If the user did not provide these values, ask for them or load them from the inventory:

- module
- host
- user
- SSH port
- remote jar path
- remote config path
- restart mode or restart command

## Project Conventions

Read [references/project-service-map.md](references/project-service-map.md) for module-to-artifact mapping.
Read [references/deploy-modes.md](references/deploy-modes.md) when the user only describes how the service is hosted.
Read [references/servers.example.json](references/servers.example.json) when the deployment target is stable and should be driven by aliases.
Use [references/servers.local.json](references/servers.local.json) as the local placeholder file that will later be filled with real server values.

Confirmed module outputs in this repo:

- `lavic_gateway` -> `lavic_gateway/target/gateway.jar`
- `lavic_user` -> `lavic_user/target/user.jar`
- `lavic_core` -> `lavic_core/target/core.jar`
- `lavic_gis` -> `lavic_gis/target/gis.jar`
- `lavic_check` -> `lavic_check/target/check.jar`

Local config resolution order:

- `prd` -> `application-prd.yml` -> `application.yml`
- `uat` -> `application-uat.yml` -> `application.yml`
- anything else -> `application.yml`

## Workflow

### 1. Resolve module and config

- Pick the module from [references/project-service-map.md](references/project-service-map.md).
- Resolve the local config file by profile.
- If the user gives an explicit remote path, do not override it.
- If the user gives a server alias, load defaults from the inventory first.
- Prefer `servers.local.json` for real internal values and keep `servers.example.json` as a sanitized example.

### 2. Compare remote YAML first

Use `scripts/deploy_lavic_service.py compare-config` or `scripts/compare_yml.py`.

Goals:

- download the current remote YAML
- list keys missing on the remote server
- list keys that only exist on the remote server
- list value conflicts
- generate a merged YAML that keeps remote values and only fills missing keys

Do not overwrite remote config by default unless the user explicitly asks for it.

### 3. Build the jar

Preferred command:

```powershell
mvn -pl <module> -am clean package -DskipTests
```

Only use `build.bat` or `package.bat` when the user explicitly wants those project scripts.

### 4. Upload and deploy

Use `scripts/deploy_lavic_service.py deploy`:

- back up the remote jar
- optionally back up the remote YAML
- upload the new jar to a temporary remote path
- replace the remote jar atomically
- optionally upload the merged YAML
- restart the service
- optionally run a health check

If the user only says "this is a systemd service" or "this is a restart.sh deployment", prefer `--deploy-mode` over a hand-written `--restart-cmd`.

### 5. Report the result

At minimum report:

- module
- local jar path
- target server
- remote jar path
- config diff summary
- whether merged config was uploaded
- restart command used

## Commands

Compare config with explicit connection parameters:

```powershell
python skills/lavic-jar-deploy/scripts/deploy_lavic_service.py compare-config `
  --module lavic_core `
  --host 192.168.31.252 `
  --user deploy `
  --remote-config /opt/lavic/core/application-prd.yml `
  --profile prd
```

Compare config by server alias:

```powershell
python skills/lavic-jar-deploy/scripts/deploy_lavic_service.py compare-config `
  --module lavic_core `
  --server-file skills/lavic-jar-deploy/references/servers.local.json `
  --server-name replace-with-your-alias
```

Deploy with explicit restart command:

```powershell
python skills/lavic-jar-deploy/scripts/deploy_lavic_service.py deploy `
  --module lavic_core `
  --host 192.168.31.252 `
  --user deploy `
  --remote-jar /opt/lavic/core/core.jar `
  --remote-config /opt/lavic/core/application-prd.yml `
  --profile prd `
  --restart-cmd "systemctl restart lavic-core" `
  --upload-merged-config
```

Deploy with `systemd`:

```powershell
python skills/lavic-jar-deploy/scripts/deploy_lavic_service.py deploy `
  --module lavic_gateway `
  --host 192.168.31.250 `
  --user deploy `
  --remote-jar /opt/lavic/gateway/gateway.jar `
  --remote-config /opt/lavic/gateway/application-prd.yml `
  --profile prd `
  --deploy-mode systemd `
  --service-name lavic-gateway `
  --upload-merged-config
```

Deploy with a restart script:

```powershell
python skills/lavic-jar-deploy/scripts/deploy_lavic_service.py deploy `
  --module lavic_user `
  --host 192.168.31.251 `
  --user root `
  --remote-jar /data/lavic/user/user.jar `
  --remote-config /data/lavic/user/application.yml `
  --deploy-mode script `
  --script-path /data/lavic/user/restart.sh
```

Deploy with direct `java -jar` startup:

```powershell
python skills/lavic-jar-deploy/scripts/deploy_lavic_service.py deploy `
  --module lavic_core `
  --host 192.168.31.252 `
  --user deploy `
  --remote-jar /opt/lavic/core/core.jar `
  --remote-config /opt/lavic/core/application-prd.yml `
  --deploy-mode direct `
  --run-dir /opt/lavic/core `
  --process-keyword core.jar `
  --start-command "nohup java -jar /opt/lavic/core/core.jar --spring.profiles.active=prd > core.log 2>&1 &"
```

Deploy by server alias:

```powershell
python skills/lavic-jar-deploy/scripts/deploy_lavic_service.py deploy `
  --module lavic_core `
  --server-file skills/lavic-jar-deploy/references/servers.local.json `
  --server-name replace-with-your-alias
```

## Script Notes

### `scripts/deploy_lavic_service.py`

Subcommands:

- `compare-config`
- `deploy`

`deploy` restart options:

- `manual`: requires `--restart-cmd`
- `systemd`: requires `--service-name`
- `script`: requires `--script-path`
- `direct`: requires `--run-dir` and `--start-command`
- `windows-service`: requires `--service-name` and usually `--remote-os windows`

Inventory options:

- `--server-file`
- `--server-name`

Command-line values override inventory values.

Recommended inventory files:

- `references/servers.example.json`: sanitized example
- `references/servers.local.json`: local working copy to be filled with real values

Minimum fill rules for `servers.local.json`:

- replace the alias with a real environment name
- fill `host`, `user`, `port`, and `remote_os`
- set the default `deploy_mode`
- keep only the modules that actually live on that host
- fill `remote_jar`, `remote_config`, and restart-mode-specific fields
- avoid storing secrets unless repository policy explicitly allows it

### `scripts/compare_yml.py`

Local YAML comparison tool that outputs:

- keys missing on remote
- remote-only keys
- value conflicts
- merged YAML

## Safety Boundaries

- Always back up remote files before overwrite.
- Keep remote secrets and environment-specific values by default.
- Do not delete remote-only keys unless the user explicitly requests cleanup.
- Lists are preserved as whole blocks, not merged item-by-item.
- The YAML helper is intentionally limited to common Spring YAML.
- If YAML uses block scalars, anchors, or aliases, the tool should stop and report that the file is unsupported instead of producing a risky merge.
- If SSH or SCP is unavailable, stop automated deployment and output manual commands instead.
