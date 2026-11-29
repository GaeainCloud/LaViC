# Deploy Modes

## 选择规则

- 明确知道完整重启命令：用 `manual`
- 远端是 Linux 且由 `systemctl` 管理：用 `systemd`
- 远端有现成 `restart.sh`、`start.sh`、`deploy.sh`：用 `script`
- 远端只是普通进程，没有服务管理器：用 `direct`
- 远端是 Windows 服务：用 `windows-service`

## 1. manual

适用：

- 用户已经提供完整命令
- 需要执行复杂组合命令

参数：

- `--restart-cmd`

## 2. systemd

适用：

- 服务通过 `systemctl status xxx` 管理

参数：

- `--service-name`

生成命令：

```bash
systemctl restart <service-name>
```

## 3. script

适用：

- 远端已有单独重启脚本

参数：

- `--script-path`
- 可选 `--script-args`

生成命令：

```bash
<script-path> <script-args>
```

## 4. direct

适用：

- 没有 `systemd`
- 没有统一脚本
- 直接后台运行 `java -jar`

参数：

- `--run-dir`
- `--start-command`
- 可选 `--process-keyword`

生成逻辑：

- 如果给了 `--process-keyword`，先执行 `pkill -f`
- 然后切到 `run-dir`
- 最后执行 `start-command`

## 5. windows-service

适用：

- 服务已注册为 Windows Service

参数：

- `--service-name`
- 同时设置 `--remote-os windows`

生成命令：

```powershell
powershell -Command "Restart-Service -Name '<service-name>' -Force"
```

## 远端系统约束

- Linux 默认使用 `cp`、`mv`
- Windows 默认使用 `Copy-Item`、`Move-Item`
- 如果远端是 Windows，必须加 `--remote-os windows`

## 结合服务器清单

如果部署参数长期固定，优先把以下字段写进 `servers.example.json` 同结构的实际文件：

- `host`
- `user`
- `port`
- `remote_os`
- `deploy_mode`
- 各模块的 `remote_jar`
- 各模块的 `remote_config`
- `service_name` 或脚本参数

然后执行：

```powershell
python skills/lavic-jar-deploy/scripts/deploy_lavic_service.py deploy `
  --module lavic_core `
  --server-file skills/lavic-jar-deploy/references/servers.example.json `
  --server-name prd-core-01
```
