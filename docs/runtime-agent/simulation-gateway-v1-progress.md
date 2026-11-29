# SimulationGateway v1 实施记录

> 最后更新：2026-10-27。此文档是本轮架构调整的中间审计记录；规范优先级为 `contracts/simulation-gateway/v1/` > 本记录 > README。未列为“已验证”的事项不得据此宣称生产可用。

## 1. Spec 不变量

1. runtime 只依赖 SimulationGateway v1；Gaeactor 的 URL、字段、动作关键字和 IFF 映射留在 CLI/Provider。
2. active 必须同时具备九项 required capability，任一缺失即 fail closed；readonly 不得静默升级为 active。
3. 阵营观测在引擎侧按租约凭据投影后才可跨出 CLI 边界；runtime 再做一层防御性阵营投影。
4. runtime 在首次网络写入前持久化意图、资源锁、稳定 `commandId`、稳定 `traceId` 和完整 provenance。
5. 重试、状态对账和 `retire-if-absent` 使用同一命令 ID；retire 携带原始 portable command，由 Provider 重建完全相同的原生命令摘要。
6. CLI 的 ACK、缓存与内存账本不构成权威成功；命令状态、墓碑、settle 和事件均来自引擎。
7. 事件推送只触发加速 tick；权威恢复来自按阵营独立游标的 HTTP replay 和命令状态查询。
8. 引擎成功与 TaskGoal 效果成功是两个状态。即使效果判断失败并触发重规划，也必须 settle 已成功的引擎命令，随后才释放对应资源。

## 2. 本轮已落地

| 层 | 改动 | 当前证据 |
| --- | --- | --- |
| 共享契约 | v1 OpenAPI、错误码、required capabilities、完整 command provenance、observation/event/operation Schema | JSON 语法检查；TS 端 schema/e2e |
| runtime-agent | 默认 v1 客户端；run/side 绑定；Bearer 透传；逐阵营观测与事件游标；稳定命令上下文；送达未知对账；成功命令 settle | Vitest 全量通过 |
| gaeactor-cli | v1 路由和 GaeactorProvider；签名 `contextRef`；严格观测投影；原生命令上下文无损映射；原生错误归一；禁止 active 旧派发回退 | Vitest 全量通过 |
| Gaeactor 引擎 | 能力声明；`/RuntimeObservation`；`/RuntimeEvents`；命令事件持久日志；阵营授权；原子预占、墓碑和 settle | 源码已修改；编译结果见下节 |

## 3. 端点映射

| Gateway v1 | Gaeactor 原生端点 | 权威来源 |
| --- | --- | --- |
| handshake / readiness | `/RuntimeCapabilities` | 引擎 guard 状态与仿真时钟 |
| bind / control | `/RuntimeControl` | 引擎持久绑定、controller epoch 与 token hash |
| observation | CLI snapshot + `/RuntimeObservation` | 引擎返回 owned/visible 集合和 live agent 数据，CLI 只保留允许实体 |
| actions list/describe/check | `/AgentExecutors*`、`/AgentCommand/validate` | 引擎动态契约和最终校验 |
| command submit/status/events | `/AgentCommand*` | 引擎持久命令记录 |
| retire / settle | `/RuntimeControl` 的 `retire_if_absent` / `settle` | 引擎原子墓碑与资源解除 |
| event replay | `/RuntimeEvents` | 引擎持久有序日志，按凭据阵营过滤 |

## 4. 验证记录

| 检查 | 结果 |
| --- | --- |
| `runtime-agent`: `npx vitest run --reporter=dot` | 708 passed，1 skipped（2026-10-27） |
| `gaeactor-cli`: `npx vitest run --reporter=dot` | 21 passed（2026-10-27，串行复跑 0.89s） |
| 两项目 TypeScript build | 均通过（2026-10-27） |
| 共享 JSON Schema | JSON 语法通过；Draft 2020-12 strict AJV 组合校验通过 |
| Gaeactor C++ native build | amd64/native/Release 标准脚本通过；`gaeactor-hub` 编译链接及 Release 包生成完成 |
| runtime + CLI + 真实引擎 active smoke | 未执行，不视为完成 |
| `finish-check.sh --scope changed` | 通过；全部任务变更已跟踪并暂存（未提交） |

## 5. 未闭环与风险

- runtime 的逐阵营事件游标目前是进程内状态；重启会从 `0` 重放。命令安全仍由权威状态/墓碑保证，但长离线可能遇到 `EVENT_GAP`，发布前应持久化游标。
- CLI 到 runtime 的传输层仍依赖部署环境；跨主机必须由反向代理或服务网格提供 TLS/双向身份，Bearer 不能替代链路加密。
- `/RuntimeObservation` 当前授权集合只覆盖引擎所有权和 sensing connection；其他平台级公共目标/地形情报需要先定义明确可见性来源，不能直接放行全量快照。
- 第二平台 Provider 和独立黑盒一致性套件尚未交付，因此“runtime 无需修改即可支持任意平台”仍只是 v1 兼容平台的条件性承诺。
- 在真实引擎构建和三进程 smoke 通过前，`readyForActive` 仅代表接口能力声明满足，不代表本分支已完成发布验收。
