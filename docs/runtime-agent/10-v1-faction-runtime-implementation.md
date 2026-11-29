# V1 阵营与最终目标运行时：实现与运行说明

本次变更落实 [设计方案](09-v1-faction-goal-driven-design.md) 中的 V1 接入、最终目标、阵营隔离、执行协调、持久化恢复和管理入口。支持 `shadow` 与 `active`。active 必须连接启用了持久化阵营守卫的新版 Hub，不能通过旧引擎或 V2 兼容路径降级执行。

## 设计目标与实现对应

| 目标 | 实现 |
| --- | --- |
| G1：固定 V1 接入 | 服务启动、工厂与重连统一验证 V1；Hub/Manager 显式配置；baseUrl 是 Hub 别名且必须一致；daemon 不启动或依赖 gaeactor-cli。 |
| G2–G3：最终目标驱动动态子目标 | MissionGoal 的验收条件进入每次规划；supervisor/coordinator/frontline 按各自权限生成 action/milestone，支持父子关系、依赖、分解封闭和贡献说明。 |
| G4：独立判定最终结果 | 注册指标和结构化谓词给出 satisfied/not_satisfied/unknown；失败、约束、截止时间优先；根目标经过 finalizing 屏障，不能由 LLM、ACK 或成功子节点数量直接完成。 |
| G5：两层控制隔离 | runtime 按 campSig/iffcode 准入；Hub 验证控制凭据、battle/session/epoch、实例归属、版本、参数引用及合同。Legacy HTTP、Manager 写操作和脚本动作通道受控制所有权约束。 |
| G6：独立阵营生命周期 | 每方独立图、目录、规划器和控制凭据；单方停止撤销其 epoch，新方接管推进 epoch，另一方不重启。 |
| G7：信息隔离 | 先投影再规划；仅保留本方平台和本方传感器原始观测，不从敌方真值补漏；过期观测被移除。 |
| G8：执行反馈与预算 | 独立异步执行协调器、资源锁、命令反馈、合同结果与任务附加判据；失败进入 replan_required，修订方案重新准入；限制规划次数、图深度、活动目标和重规划次数。 |
| G9：崩溃与不确定发送 | SQLite WAL/FULL 原子保存目标、规划预算、命令意图和资源锁；网络发送前落盘；响应丢失进入 delivery_unknown，恢复先查询 Hub 持久账本，不直接重发。 |
| G10：可检查的产品入口 | `/runtime/factions` 展示双方目标树、判据、命令和诊断，提供创建、修订、激活、取消及单方启停；配套单元、故障与真实 V1 集成测试。 |

## 代码结构

- `runtime-agent/src/runtime/battle-runtime.ts`：固定 V1 传输、世界采集、目录刷新、控制者登记/接管、恢复和 battle 生命周期。
- `faction-runtime.ts`、`faction-registry.ts`、`faction-view-projector.ts`：阵营状态、映射、隔离视图和规划准入。
- `mission-goal.ts`、`task-goal-graph.ts`：最终任务求值、条件版本、连续证据窗口、原子目标图及依赖校验。
- `execution-coordinator.ts`、`runtime-state-store.ts`：持久发送意图、并发预算、资源互斥、反馈核对和 SQLite 单写者控制。
- `src/control-plane/runtime-control.ts`、`v1-dispatch-guard.ts`：V1 控制协议和实体引用检查。
- `src/api/http/faction-routes.ts`、`faction-console.ts`：管理 API 与中文管理页。
- `GaeactorEngineDynaModex/dyniel/runtime-control/`：跨 Hub/Manager/实例动作入口的原生守卫，私有持久文件和原子命令预占。

## 部署配置

Node.js 需要支持 `node:sqlite`（本轮使用 Node 22.22.2）。运行时默认数据库为启动目录的 `.runtime/faction-state.sqlite`，可用 `RUNTIME_AGENT_STATE_DB` 指定绝对路径。文件属于私有运行数据，不能提交 Git。

引擎组的所有进程必须在启动前继承：

```bash
export GAEACTOR_RUNTIME_GUARD_FILE=/absolute/private/path/group-a/runtime-guard.json
export GAEACTOR_RUNTIME_ADMIN_TOKEN='<至少 32 字符的随机管理凭据>'
```

一个 guard 文件只对应一个引擎组；Hub 持有排他进程锁，Manager/实例从配套 `.ownership` 文件读取控制所有权。不同引擎组必须配置不同路径。守卫未启用、目录不可写、锁冲突或状态不完整时，active 不会开放。

runtime-agent 进程配置：

```bash
export CONTROL_PLANE_MODE=v1
export CONTROL_PLANE_HUB_URL=http://127.0.0.1:19088
export CONTROL_PLANE_BASE_URL=http://127.0.0.1:19088
export CONTROL_PLANE_HUB_MANAGER_URL=http://127.0.0.1:19089
export CONTROL_PLANE_WS_URL=ws://127.0.0.1:31769
export GAEACTOR_RUNTIME_ADMIN_TOKEN='<与对应引擎组一致的管理凭据>'
export RUNTIME_AGENT_API_TOKEN='<另一个至少 32 字符的随机管理 API 凭据>'
export RUNTIME_AGENT_STATE_DB=/absolute/private/path/runtime-agent/faction-state.sqlite
npm run dev
```

管理 API 与引擎管理凭据用途不同。引擎为每方签发独立控制凭据，保存在私有数据库中，不出现在页面、模型提示或 API 状态返回中。设置 `RUNTIME_AGENT_API_TOKEN` 后，`/api/` 请求需要 `Authorization: Bearer …`。这些是操作员接口，不向模型暴露任意 HTTP 调用能力。

按项目标准流程构建并启动对应架构的引擎。本次未替换现有常驻实例；验证使用独立目录、端口、Redis 和进程组。已有引擎进程必须使用新二进制并在启动时继承上述配置，才能提供 active 能力。

## 使用流程

1. 正常加载并启动想定，确认真实 campSig 与 iffcode 映射、运行实例和动作合同。
2. 打开 `http://127.0.0.1:8096/runtime/command-center`，输入管理 API 凭据（`/runtime/factions` 同页）。新版决策、执行与用量面板见 [指挥室实现说明](11-command-center-decisions-usage.md)。
3. 在“加载 Workspace”中独立加载 runtime-agent 角色目录，无需 recordSig 或引擎连接。随后在“绑定想定运行”中引用已加载的角色版本，按需要选择 shadow/active，并填写本次运行的 recordSig、campSig 和 iffcode；颜色名称不参与授权。内联合同示例见 `examples/faction-battle.example.json`。
4. 为双方分别创建最终 MissionGoal 草稿，提供可验证判据，然后确认激活。示例见 `examples/faction-mission.example.json`。
5. 自动 tick 采集世界、评估最终目标并触发本方规划；模型生成子目标，active 协调器执行经准入的 action。
6. 查看目标树、物理证据与命令状态。单方停止只关闭本方新规划/下发，在途动作继续核对。

推荐先通过 `POST /api/runtime/agent-workspaces` 加载角色目录，再通过 `workspaceBindings: [{ "factionId": "<campSig>", "workspaceId": "<已加载版本ID>" }]` 建立本次运行。角色库独立持久化，同一版本可以复用于不同规模的想定；运行的目标、观测和执行状态独立保存。

兼容入口仍支持内联 `agents` 或 `factionWorkspaces: [{ "factionId": "<campSig>", "path": "<workspace绝对路径>" }]`。workspace 必须位于配置的 `workspaces.root` 中；角色合同及来源哈希固定保存在 battle 状态里，恢复不会重新读取变动中的文件。

`llm.provider: mock` 返回空计划，不会自动生成实际子目标。生产运行需配置模型；测试使用确定性规划器验证协议、执行和隔离，不能替代对真实模型策略质量的评估。

## 管理 API

统一前缀 `/api/runtime`。路径 ID 应进行 URL 编码。

| 方法与路径 | 行为 |
| --- | --- |
| `POST /battles` | 创建 shadow/active battle；不接受客户端指定 epoch、session 或 battle ID。 |
| `GET /battles` | 当前绑定和恢复诊断。 |
| `POST /recovery` | 引擎恢复可用后重试持久状态恢复。 |
| `GET /battles/:id` | 连接、阵营、资源占用和诊断。 |
| `POST /battles/:id/tick` | 合并并发刷新请求；模型执行不阻塞采集。 |
| `POST /battles/:id/stop` | 关闭所有新规划/下发，撤销控制者；在途命令继续核对。 |
| `POST /battles/:id/release` | 停止且在途资源全部收敛后释放绑定；重启后仍可恢复未释放的停止状态。 |
| `POST /battles/:id/abandon` | 仅用于 invalidated；请求 `{ "confirmation": "ENGINE_RUN_TERMINATED" }`。Hub 验证新 boot ID 且无存活实例后，归档旧任务及未完成命令，允许重新绑定。 |
| `GET /battles/:id/factions/:factionId` | 本方任务、目录、视图、命令与规划事件。 |
| `POST .../factions/:factionId/stop` | 停止本方并撤销控制 epoch。 |
| `POST .../factions/:factionId/start` | 获取新 epoch/session，恢复本方；旧在途命令先核对。 |
| `POST .../missions` | 创建带结构化判据的 draft。 |
| `POST .../missions/:missionGoalId/activate` | 确认条件及所需时钟后激活。 |
| `POST .../missions/:missionGoalId/cancel` | 取消剩余未下发子目标；等待在途命令确定结果。 |
| `PATCH .../missions/:missionGoalId` | `{ "expectedRevision": N, "mission": { …完整定义… } }`；条件版本递增，回到 draft。 |

active battle 占用引擎时，旧 session/TODO/快速插件等管理写入口不能另行发命令。Hub 的 `/PoiCmd`、`/AgentAction`、Manager 全局写接口也会拒绝旁路。要进行全局手动配置，须先完成在途核对、停止并释放绑定。

## 执行与恢复语义

命令携带 battle/faction/session/epoch、MissionGoal/TaskGoal/修订号、invocationId、归属版本、相关实例版本及墙钟有效期。引擎在串行临界区内验证并预占 commandId；同 ID 同 payload 返回原记录，同 ID 不同 payload 拒绝。重放查询不重新检查已经被第一次执行改变的业务前置状态，也不会再次产生副作用。

运行时和引擎均保留资源占用。Hub 的 `succeeded` 可能只表示动力学模式已切换，协调器还要检查合同效果与 TaskGoal 附加业务条件。运行时确认结果后通过 `settle` 释放引擎预占。HTTP 超时、状态未知或暂时不可达均不会自动释放。查询返回不存在时，先让 Hub 在同一个提交临界区内写入 `retire_if_absent` 拒绝记录，再释放本地资源；这会阻止仍在网络队列中的旧请求迟到执行。

SQLite 使用独立 owner 数据库的进程级排他锁保护单写者，异常退出由操作系统释放，无需删除 PID 锁；数据库及 WAL 文件保持私有权限。事务先保存意图和资源锁，再执行 HTTP；重启后先推进控制 epoch，并用持久 commandId 查询原引擎。原 Hub boot 变化则整场 battle 标为 invalidated，禁止继续使用旧观察和旧命令。可在确认原引擎运行已终止后通过归档入口开始新场次；该入口不会把未完成任务改成成功。

当前引擎声明 `cancelSupported: false`。取消任务/停止阵营不会伪造“物理动作已撤销”，也不会立即归还未知资源。若动作无法自然收敛，需操作员终止对应引擎运行，再走 invalidated 归档流程。

## 判据、时间与合同边界

内置指标为 `entity.state.v1`（status/mode/speed/heading）和 `entities.in_region.v1`（矩形区域数量）；支持 all/any/maintain、失败条件、约束、截止时间和连续证据窗口持久化。模拟时间来自 Hub `RuntimeCapabilities.simulationTime`，墙钟用于网络超时。窗口遇到证据缺口、时间回退或过期时重置，不用轮询次数代替时间。

平台读数和 WS 观测属于 best-effort 采集，不宣称原子世界快照或完整事件重放。仅凭长期缓存的探测报告不能继续授权观察实体引用。未知实例、归属冲突或启动后未经登记的新实例保持不可执行；新实例需要新的、经核验的运行绑定。

active 仅允许引擎标记 `runtimeSafe` 的、结构闭合且实体引用可验证的合同。任意脚本、不明确资源语义、高风险或需要额外审批的合同不自动执行。原生 guard 区分 controlled_resource、observed_entity、entity_local_resource、public_resource：受控资源必须本方所有；观测实体必须由引擎本方感知连接验证；本地/公共资源需合同白名单。新增动作必须补齐这些合同信息和结果判据。

此版本提供通用任务与执行基础设施，未增加具体对抗策略、裁判规则插件、第三方取消能力或通用指标 DSL。新指标通过可信代码注册，不能由 LLM 提交任意可执行表达式。

## 验证方式

```bash
# runtime-agent 目录
npx tsc --noEmit
npm test -- --reporter=dot
./scripts/test-engine-runtime-guard.sh

# 仅对专用的空引擎或中性夹具实例运行；不会清理用户想定
FACTION_E2E_HUB_URL=http://127.0.0.1:29088 \
FACTION_E2E_MANAGER_URL=http://127.0.0.1:29089 \
FACTION_E2E_WS_URL=ws://127.0.0.1:32769 \
npx vitest run tests/integration/v1-faction-engine.test.ts
```

真实引擎测试加载两个中性移动实例，检查双方隔离目录和目标，实际下发移动命令，模拟已接受响应丢失，验证重复提交、跨阵营拒绝、旧接口封锁、单方撤销以及基于实际状态的最终完成。测试不调用真实模型。未设置专用引擎环境变量时，此项明确 skipped，其余故障测试照常运行。

2026-09-20 验证结果：TypeScript 编译检查通过；常规 Vitest 57 个文件、436 项测试通过，专用真实引擎测试在普通套件中按配置跳过，并在独立 V1 原生引擎上单独执行通过。Qt/C++ 守卫测试通过，覆盖并发重复、控制/观测实体引用、撤销、持久拒绝记录与结果结算。amd64 native Release 引擎构建及打包通过。额外故障测试覆盖进程直接退出后的 SQLite 恢复、私有文件权限、模拟暂停/时间回退和在途目标不可修订。

以上真实引擎验证使用确定性规划器和中性移动夹具，不代表真实模型的对抗策略质量。
