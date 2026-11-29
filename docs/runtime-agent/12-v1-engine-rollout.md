# V1 引擎守卫部署与阵营配置修复

## 目的

让已经完成阵营识别的 runtime-agent 连接到实际包含 V1 执行守卫的引擎。`/RuntimeCapabilities` 和 `/RuntimeControl` 属于 V1，不启用 V2。只更新 TypeScript 服务不能给旧引擎二进制增加这些接口。

## 启动配置

- 本机 amd64 使用 `TARGET_ARCH=amd64`、`BUILD_MODE=native`，通过 `LaViCDeploy/scripts/dev/build-engine.sh` 构建 Release。
- 将管理员凭据放在权限为 `0600` 的私有环境文件中，通过 `.env.dev` 的 `GAEACTOR_RUNTIME_ENV_FILE` 引用。文件必须位于忽略目录或仓库外，不能提交。
- 文件定义 `GAEACTOR_RUNTIME_ADMIN_TOKEN`（至少 32 字符）和 `GAEACTOR_RUNTIME_GUARD_DIR`。若同 runtime-agent 共用文件，还可定义独立的 `RUNTIME_AGENT_API_TOKEN`。
- `common.sh` 加载并导出该文件，使静态启动脚本和 Core 启动的动态引擎继承相同的管理员配置。改变配置后需要重启 Core，已有进程不会自动取得新环境。
- 包内 `run_group_cmd.sh` 为每个引擎组生成 `${GAEACTOR_RUNTIME_GUARD_DIR}/${group_name}.json`。Hub 与 Manager 使用同一文件，不同组各自隔离；非法组名或过短凭据拒绝启动。
- `runtime-agent/scripts/start-daemon.sh` 默认读取 `.runtime/runtime-control.env`，也可通过 `RUNTIME_AGENT_ENV_FILE` 指定文件。管理员凭据与浏览器 operator 凭据职责不同，不能互换。
- 无凭据的部署保持旧的非守卫启动方式；即便能力接口返回 200，仍须确认 `factionGuard`、`atomicCommandReservation` 和 `persistentCommands` 都为 true 才能使用 Active。

更新产物前，先通过 LaViC 停止动态想定，再停止静态引擎，备份原运行目录，执行 `prepare-engine-runtime.sh`。不要跳过脚本的动态组占用检查。重新启动同一想定会产生新的运行记录和 recordSig；旧进度不会恢复成一次连续运行。

## 蓝方识别码修复

本次发现阵营 `camp_227416402158235648` 的 `iffCode` 错误地重复了红方值 `227416399215669249`。当前引擎的蓝方实例实际使用 `227416402158235649`。历史实例可能保留不同识别码，不能直接全库统一改写。

修复命令：

```bash
./LaViCDeploy/scripts/dev/repair-camp-iffcode.sh \
  camp_227416402158235648 227416399215669249 227416402158235649 \
  http://127.0.0.1:30001
```

脚本读取当前 Hub 实例，将 ID 与 MongoDB 的实例阵营关联，确认该阵营的实时识别码唯一且等于目标值，并检查目标值未被其他阵营占用。只对目标 Camp 的 `iffCode` 字段执行条件更新，不改模型或实例。旧值不匹配时拒绝；已修正时无操作。

更新前在 `LavicConfigBackups` 写入不可覆盖的原记录，备份 ID 为 `camp-iffcode:<campSig>:<旧值>:<新值>`。回退应同样做字段级条件更新：仅当现值仍等于本次新值时恢复备份中的旧值，避免覆盖后续人工修改。

## 验收

1. 新二进制包含两个 V1 接口，`RuntimeCapabilities` 返回 200 且三个守卫能力为 true。
2. 原生守卫测试验证阵营隔离、引用检查、控制器代次、原子预占、持久化与执行归档。
3. 中性双实例集成测试仅在空的独立引擎组执行，不能向用户想定注入测试对象。
4. 重新加载用户想定后，只读检查实例数量、红蓝归属、实时识别码、运行组及能力接口。
5. `smoke.sh` 与 `finish-check.sh --scope changed` 通过。

## 本机执行结果（2026-09-21）

- amd64/native Release 构建、安装完成；Hub/Manager 已使用新产物。旧目录备份在 `/home/node2/.lavic/runtime/upgrade-backups/v1-20260921/`。
- 原运行 `sr_234391631730774018` 通过 LaViC 正常停止；同一想定重新启动为 `sr_234391994697236480`。
- 新动态 Hub `http://127.0.0.1:30001` 与静态 Hub `http://127.0.0.1:19088` 的三个守卫能力均为 true。
- 当前动态想定共 103 个实例：红方 30、蓝方 73；全部完成实例归属关联。阵营表冲突与接口 404 告警消失。
- 中性双阵营真实集成测试通过：两条命令生效，跨阵营控制/查询被拒绝，重复提交幂等，响应丢失后对账成功，控制器失效检查与目标证据闭环通过。测试结束后静态引擎已重启清空测试实例，动态想定保持运行。
- `CHECK_WEB_DEV=1 ./scripts/dev/smoke.sh`、runtime-agent 带认证健康检查均通过。
- 本机凭据保存在 `runtime-agent/.runtime/runtime-control.env`（0600），已被部署脚本和 daemon 加载。页面管理凭据使用其中的 `RUNTIME_AGENT_API_TOKEN`，不要使用引擎管理员凭据。
- 初次建立 Active 绑定之前，`battleValid=false` 且 recordSig 取自动​​态进程组名属于正常状态；实际绑定时由引擎保存并验证运行身份。本次验证未为用户想定创建任务或启动模型决策。

## 页面出现 OPERATOR_AUTH_REQUIRED

此状态表示请求未携带有效的 runtime-agent operator Token，不表示引擎断连。在项目根目录执行以下命令，复制输出的纯 Token 到页面“管理凭据”后点击“连接 / 刷新”：

```bash
bash runtime-agent/scripts/start-daemon.sh token
```

该命令只输出配置中的 `RUNTIME_AGENT_API_TOKEN`，不会输出引擎管理员凭据。不要复制私有环境文件的整行 shell 赋值表达式。页面兼容粘贴 `Bearer <Token>` 及首尾空白；认证失败会给出中文提示并暂停自动重试，手动连接成功后恢复。凭据仍仅保留在页面内存，刷新页面需要重新填写。
