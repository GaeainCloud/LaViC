# Runtime-Agent V1 运行时目标识别设计

> 日期：2026-09-23
>
> 范围：`runtime-agent` V1 接入、原版 Agent 循环、Legacy Command Center
>
> 状态：已实现（V1）

## 1. 背景与问题

当前 V1 OODA 事件已经返回精确的引擎实例 `targetId`，但 runtime-agent 在阵营视图中只保留了位置、置信度等通用观测字段，没有把“已发现实例”的安全身份信息传递给 Agent。Agent 因而只能看到 `track829` 或 `234267188224286829`，无法判断该实例是火控雷达、近程防空系统还是机场固定目标。

这会直接破坏任务闭环：Agent 可以生成“压制火控节点”这类意图，却无法把它绑定到符合任务角色的具体实例；错误的 `targetId` 又会进入执行器，导致任务目标虽然形式完整，实际对象却不匹配。与此同时，若直接把完整引擎实例表交给 Agent，又会泄露未被本方发现的敌方状态，破坏阵营有限信息约束。

## 2. 设计目标

1. **精确识别**：利用 V1 OODA `target_updated` 中的精确 `targetId`，把稳定发现关联到唯一引擎实例。
2. **发现后披露**：只有本阵营实例实际产生稳定发现后，才披露目标的安全身份字段；未发现实例不能通过元数据表进入 Agent 上下文。
3. **职责分类**：为已发现实例生成稳定、可校验的 `targetRole`，使火控节点、近程防空和机场固定目标能够被任务规划准确引用。
4. **保持有限信息**：只披露名称、类型、语义标签、任务角色和相对阵营关系，不披露敌方健康、资源、动作、能力和实时真值位置。
5. **遵循 OODA 生命周期**：`target_updated` 表示该来源对该实例形成稳定发现，`target_removed` 撤销该来源的发现；OODA 模式不再用 runtime tick 超时删除目标。
6. **形成可执行闭环**：Agent 提示词能优先获得与当前任务阶段有关的已识别目标；TaskGoal 在创建或更新时校验 `targetId` 是否来自本阵营的稳定发现，以及目标角色是否符合任务意图。
7. **保持工作区复用**：工作区不得写死具体实例 ID。相同的红方 workspace 可以用于不同规模、不同实例 ID 的 LaViC 想定。
8. **组合体目标归一**：挂载弹药和其他从属实例不能被识别成独立作战平台；观测必须归并到仍可执行打击的组合体根平台。

## 3. 范围与非目标

本轮只修改 V1 数据链路和原版 Agent 循环，不启用 V2，不改变 Agent 主循环的决策协议，也不引入新的人工确认环节。目标识别采用确定性规则，不让 LLM 猜测实例身份。引擎协议仍以现有 OODA `add/update/remove` 和实例元数据为准。

本轮不在 runtime-agent 中重新完成传感器级航迹融合。V1 引擎已经在 `target_updated` 中给出精确实例 ID；runtime-agent 负责发现生命周期、身份解析、阵营隔离和任务约束。

## 4. 信任边界

运行时数据分为两类：

- **观测事实**：由 OODA 事件提供，包括来源实例、目标实例、事件时间、序号、观测位置和置信度。
- **实例身份目录**：由 V1 实例元数据提供，包括实例名称、类型、标签和稳定修订号。

身份目录本身不是可见世界。只有 `(sourceAgentId, targetId)` 已通过本阵营事件形成稳定发现时，才能用 `targetId` 查询身份目录，并把允许字段附加到该条观测上。位置始终取自传感器事件，不能用实例目录中的敌方真值位置替换。

允许披露字段：

- `targetName`
- `targetType`
- `targetRole`
- `semanticTags`
- `identityStatus`
- `identitySource`
- `identityRevision`
- `affiliation`（相对本阵营的 `friendly/opposing/neutral/unknown`）

禁止披露字段包括敌方 `status`、资源数量、健康度、能力列表、动作目录、编组和未观测位置。

## 5. 目标职责模型

`targetRole` 使用以下稳定枚举：

| 角色 | 含义 | 典型标记 |
|---|---|---|
| `fire_control_radar` | 火控雷达或辐射源 | `PATRIOT_RADAR`、`FIRE_CONTROL_RADAR`、`AN_MPQ`、`RADAR + EMITTER` |
| `engagement_control` | 交战控制/C2 节点 | `PATRIOT_ECS`、`ENGAGEMENT_CONTROL`、`C2_NODE` |
| `long_range_launcher` | 远程防空发射单元 | `PATRIOT_LAUNCHER`、`M901`、`SAM_LONG_RANGE + LAUNCHER` |
| `short_range_air_defense` | 近程防空/机场点防御 | `AAA`、`SAM_SHORT_RANGE`、`AIRFIELD_POINT_DEFENSE`、`M167` |
| `air_defense_support` | 防空电源及保障节点 | `PATRIOT_POWER`、`POWER_NODE`、`EPP` |
| `airfield_fixed_target` | 机场固定目标 | `AIRFIELD_OBJECTIVE`、`STATIC_TARGET` |
| `incoming_weapon` | 来袭导弹或武器 | `MISSILE`、`WEAPON` |
| `other` | 身份已解析，但不属于以上任务角色 | 有可用元数据但未命中规则 |
| `unknown` | 缺少足够元数据，无法解析 | 仅有实例 ID |

分类优先读取结构化 `label` 标签，其次读取 `agentKeyword`、`agentType/entityType/type`，最后才使用名称作为兼容信息。规则有固定优先级，避免同一实例因文本顺序变化而得到不同结果。

以当前想定为例：

- `234267188224286757` → `fire_control_radar`
- `234267188224286762` → `engagement_control`
- `234267188224286829` → `short_range_air_defense`
- `234267188224286764` → `airfield_fixed_target`

## 6. 数据流

```mermaid
flowchart LR
  A[V1 OODA add/update/remove] --> B[校验本阵营观测来源]
  B --> C[以精确 targetId 查询实例身份]
  C --> D[确定性 TargetRole 分类]
  D --> E[阵营安全投影]
  E --> F[按 sourceAgentId + targetId 维护发现账本]
  F --> G[生成已确认 Track 与优先上下文]
  G --> H[原版 Agent 循环生成 TaskGoal]
  H --> I[目标身份与角色校验]
  I --> J[V1 执行器下发]
```

### 6.1 事件语义

- `target_detected`：初始发现，可进入采集态，但不能作为稳定目标下发攻击任务。
- `target_updated`：引擎已对精确 `targetId` 给出有效更新，转为 `confirmed/stable`，并允许披露安全身份字段。
- `target_removed`：删除同一来源与目标组成的发现记录。
- `target_destroyed`：引擎已经给出目标销毁事实，立即关闭该目标的当前 Track；终态记录仅保留为 TaskGoal 结果证据。

账本键为 `(sourceAgentId, targetId)`。一个来源的 remove 不会删除其他来源仍在维护的同一目标。`lastSeenTick` 只表达信息新鲜度；在 `ooda_update` 模式中，不再因 runtime tick 达到 `maxAgeTicks` 自动删除发现，删除只由 remove 驱动。

阵营投影同时校验观测来源和目标归属：来源必须属于当前阵营，目标不得属于当前阵营。LaViC 正常情况下不应生成友方回波；即使引擎或历史事件中出现此类记录，runtime-agent 也不能把本方 FT-7 等实例放入敌方目标上下文。

### 6.3 组合体实例归一

LaViC 会把车辆、发射架及其挂载弹药分别建成引擎实例。例如一辆捷羚车包含 4 个标签为 `TC1;READY` 的子实例，`asmParentPath` 为 `捷羚实例 ID/TC-1 实例 ID`。这些子实例用于弹药和动力学建模，不代表阵地上另有 4 个独立 TC-1 平台。

runtime-agent 按以下规则处理此类观测：

1. `asmParentPath` 只有自身 ID 时，实例已经独立，继续使用自身 `targetId`。
2. 路径包含根实例和子实例时，以路径首项作为规划使用的 `targetId`，以根实例元数据解析 `targetRole`。
3. OODA 事件中的原始子实例 ID 保存在 `observedEntityId` 和 `targetAliases` 中，只用于证据追踪，不能成为 TaskGoal 的执行目标。
4. 同一传感器同时看到同一根平台的多个挂载子实例时，只形成一条目标记录；观测位置仍取传感器事件，不使用敌方平台真值位置。
5. 根平台的 `AgentRuntimeState` 已明确为 `removed/destroyed` 时，所有仍在发送 UPDATE 的挂载子实例统一投影为该根平台的终态目标，不能重新进入可规划目标集。
6. 单个挂载子实例 REMOVE 时，只要同一传感器仍观测到该根平台的其他子实例，就不撤销根平台 Track，避免多挂点交替更新造成界面闪烁。

这项归一解决的是实例层级语义，不代替引擎毁伤判断。目标终态仍只采用引擎返回的根平台 `status/effectState`。

### 6.2 身份状态

- `resolved`：`targetId` 成功关联实例目录，且至少有一个可用身份字段。
- `unknown`：事件有效，但目录中没有足够身份数据。保留发现供态势显示，但禁止生成需要具体目标角色的执行任务。
- `conflict`：预留状态；同一实例修订内出现互斥结构化身份时使用。V1 首版将其视为不可执行目标。

`identitySource` 固定为 `observed_instance_metadata`，用于区分传感器事件与发现后身份关联。`identityRevision` 保存可用的实例修订号，方便审计元数据变化。

## 7. Agent 上下文

完整发现账本保留所有仍有效的稳定目标；提示词大小限制只影响本轮投递，不影响账本存储。投递时按以下顺序排序：

1. 身份已解析且与当前最终目标阶段相符的目标；
2. 火控雷达、交战控制、近程防空、机场固定目标；
3. 最近更新的其他稳定目标；
4. 身份未知目标。

Track 必须向 Agent 提供 `trackId`、`sourceAgentId`、精确 `targetId`、`targetName`、`targetType`、`targetRole`、`identityStatus`、`affiliation`、观测位置和 `lastSeenTick`。Agent 工作区规则要求只按这些字段选择对象，不能从名称或裸 ID 猜测角色。

## 8. TaskGoal 约束

包含有效 `targetId` 的定向 TaskGoal 必须满足：

1. 当前本阵营世界摘要中存在该目标的 `confirmed` Track；
2. Track 的 `identityStatus` 为 `resolved`；
3. `affiliation` 为 `opposing`；
4. 若任务意图声明了具体职责，`targetRole` 必须匹配：
   - 火控/反辐射/雷达压制 → `fire_control_radar`，交战控制任务可接受 `engagement_control`；
   - 近程防空/点防御压制 → `short_range_air_defense`；
   - 机场/固定目标打击 → `airfield_fixed_target`。

校验失败时返回明确错误码，Agent 在下一轮重新选择目标，不能把笼统目标或错误 ID 继续送入执行器。为兼容不带新身份字段的旧测试和其他 workspace，只有上下文已经启用身份识别字段时才启用这一组新约束。

## 9. 可观测性

决策记录和 Track 摘要保留身份字段，使 Command Center 能解释：

- 哪个本方实例发现了哪个目标；
- 目标被分类为什么职责；
- TaskGoal 为什么选择该目标；
- 任务被拒绝时，是缺少稳定发现、身份未解析、阵营错误还是角色不匹配。

这组字段只来自 Agent 已经可见的阵营投影，不得从 UI 层反查全量敌方实例表。

“当前阵营发现目标”只显示仍处于 collecting/stable 且非本方的记录。`terminal/removed/destroyed/invalid` 记录不计入当前目标数量；这些记录仍保留在运行时证据链中，供任务结果、偏靶和毁伤判定使用。

列表中的 Distance 表示“该 Track 所属探测来源到目标的最新观测距离”。优先显示 OODA 事件回传的 `distance`，因为它与 `sourceAgentId`、目标位置和同一次观测绑定；仅在回传距离缺失时，才使用该探测源与目标的最新有效坐标计算三维距离，并在界面标为“计算”。缺少任一端有效坐标时显示 `—`，不跨探测来源复用旧距离。

构造活动列表前先汇总 targets、tracks 和 recentEvents 中的终态目标 ID，并展开 `targetAliases`。任一别名出现 `target_destroyed`、`target_disabled`、`target_removed` 或终态 effect 后，同一根平台或挂载实体的旧 Track 都不能重新进入列表。航迹融合采用相同的别名交集规则移除账本项，解决引擎用根平台 ID 回传毁伤、OODA Track 使用挂载实体 ID 时无法闭合的问题。

## 10. 实现位置

- `src/runtime/target-identity.ts`：安全身份提取与确定性职责分类。
- `src/control-plane/legacy-v1.ts`：仅在稳定 OODA update 时关联身份。
- `src/runtime/faction-view-projector.ts`：允许安全身份字段进入本阵营视图，并生成相对阵营关系。
- `src/runtime/pre-task-track-fusion.ts`：身份字段随 Track 传播；OODA 模式由 remove 管理生命周期。
- `src/runtime/task-goal-context-view.ts`、`src/agents/agent-loop-runner.ts`：摘要、排序和提示词字段。
- `src/runtime/task-goal-validator.ts`：目标可见性、身份与职责校验。
- `examples/workspace-red-timeline-observer/*.md`：约束 Agent 按职责选择精确实例。

## 11. 验收标准

1. 红方未探测蓝方实例时，Agent 上下文中不存在该实例身份。
2. 红方实例收到蓝方火控雷达的 update 后，Track 显示精确 ID 和 `fire_control_radar`。
3. 近程防空实例不会再被“火控雷达压制”TaskGoal 接受。
4. 收到对应 remove 后，该来源的 Track 消失；未收到 remove 时不会因 Agent 轮次推进而过期。
5. 蓝方未配置 Agent 时不会产生蓝方规划；红方上下文不包含蓝方未发现实例和真值状态。
6. workspace 不包含固定目标实例 ID，同一配置可用于不同规模的想定。
7. 原版 Agent 循环、V1 执行和现有非身份感知 workspace 保持兼容。
8. 对一辆挂载 4 枚 TC-1 的捷羚车，无论传感器收到多少子实例 UPDATE，发现目标和规划候选中都只出现捷羚根平台。
9. 捷羚根平台销毁后，即使子实例仍为 `running` 并产生 UPDATE，也不能生成新的 TC-1 打击 TaskGoal。
10. 引擎返回 `target_destroyed` 后，对应 Track 从当前发现集合退出，页面目标数量随之减少；终态证据仍可完成关联 TaskGoal。
11. 本阵营实例即使产生 OODA 回波，也不会进入阵营目标、Track、近期观测事件或“当前阵营发现目标”列表。
12. Distance 优先使用同一 OODA Track 的回传距离；无回传值时才显示带“计算”标记的坐标距离。
13. 目标销毁事件使用根平台 ID、Track 使用挂载实体 ID 时，只要 `targetAliases` 相交，活动列表和融合 Track 都必须同步移除该目标。

## 12. 实现结果

本轮已按上述边界完成：V1 ADD 只建立采集态，UPDATE 关联安全实例身份并确认 Track；阵营投影和事件订阅均保留职责字段并移除敌方真值；OODA Track 只由 REMOVE 撤销；原版 Agent 提示词、红方 workspace、TaskGoal 目标校验和 Legacy Command Center 已接入 `targetRole`、`identityStatus` 与 `affiliation`。非身份感知 workspace 继续走兼容路径。

## 13. 多目标回波闭环修复（2026-09-30）

现场运行 `sr_234496610318331905` 中，引擎存在 73 个蓝方运行实例，但原始 WebSocket 在 15 秒内只发送了 50 条塔台 `234267188224286833` 对幻影 `234267188224286805` 的 UPDATE。阵营世界接口和页面都只显示这一条，说明目标没有在 runtime-agent 的过滤或页面渲染阶段丢失，而是在 LaViC 回波生成阶段没有形成独立观测。

原因有两项：

1. 旧回波 OODA 使用探测波 `modsig` 调用 `smd_orient`。同一模板存在多个实例时，它们收到相同探测波 `modsig`，回波方向会互相覆盖，最终只剩一个实例持续回传。
2. MPQ-65 和 ECS 模板没有目标回波域；即使进入红方探测范围，也无法作为被发现目标回传。MPQ-65 自身的搜索 OODA 只负责蓝方雷达跟踪，不等价于向红方返回目标回波。

修复由 `LaViCDeploy/scripts/dev/fix-scenario2-friendly-echo.sh` 持久化到想定模板：

- 九类蓝方目标模板统一使用 `smd_create` 返回的实例级句柄执行 `smd_orient`，不再用共享 `modsig` 定向；
- ADD/UPDATE 创建或刷新本实例回波，REMOVE 回收对应回波；
- 事件 A/B 端顺序变化时仍能识别实际探测源，并在 LaViC 侧拒绝同阵营回波；
- 为 MPQ-65 和 ECS 补齐独立的 usage=1 回波域和回波 OODA；
- 保留原有 usage=8 雷达搜索、usage=3 压制和 usage=9/253 毁伤逻辑，目标发现修复不改变这些物理行为；
- `fix-scenario2-blue-sensing.sh` 在恢复搜索配置时保留已有回波域和回波 OODA，两份场景修复脚本执行顺序不再影响最终配置；
- 脚本包含模板备份、完整校验和幂等校验，重复执行不会递增版本或重复创建回波域。

已启动的动态引擎组使用启动时固化的 Agent 定义，数据库修复不会热替换该组的 OODA。修复后的验收必须在重新启动想定后进行：直接抓取 `0x10` 原始事件，应能看到多个不同蓝方根实例 ID；随后阵营世界接口和“当前阵营发现目标”列表必须保持相同目标集合。runtime-agent 仍不得使用 `/AgentRuntimeState` 全量敌方真值补齐未观测目标。

## 14. 回波实例键与页面刷新修复（2026-10-09）

新运行 `sr_234589044328656897` 复现了“列表始终只有一个目标且目标在 M167、M901 等实例之间轮换”的问题。原始 OODA 事件同时出现上一目标 REMOVE 和下一目标 UPDATE，证明列表没有误删；LaViC 实际只维持了一个有效回波。

原因是回波脚本仍把 `Agent.event.modsig` 当作 `smd_create` 的实例键。该值属于红方塔台探测波，同一覆盖帧内的所有蓝方实例共享这个值。即使后续使用 `smd_create` 的返回句柄定向，创建阶段仍会让不同目标使用相同回波标识，事件链只能保留其中一个。

本轮修复采用最小且稳定的实例键规则：

- 回波 `modsig` 使用 `Agent.event.self_id`，使每个被探测实例在整个运行中拥有唯一且稳定的回波键；
- ADD/UPDATE 使用 `smd_create` 返回的句柄定向，REMOVE 使用同一个 `self_id` 回收；
- 探测源 ID、探测源位置和异阵营校验保持原逻辑，不向 runtime-agent 注入未观测真值；
- 场景修复脚本的验收同时拒绝旧的 `Agent.event.modsig` 创建方式，避免后续脚本回退；
- Legacy Command Center 的实时渲染键加入目标/Track 内容指纹。即使数量与仿真时间暂时不变，只要目标 ID、身份、状态、位置或最后更新时间改变，列表也会重绘。

验收必须新启动想定，因为运行中的 Agent OODA 不会被数据库脚本热替换。通过标准为：同一塔台的原始 UPDATE 流在一个稳定观察窗口内包含多个不同敌方实例；阵营世界状态可同时保留多个目标；收到某目标 REMOVE 后只移除对应目标，其他目标不受影响。

修复后使用同一 DOE 配置启动运行 `sr_234589089998729217` 验证：引擎加载 73 个蓝方实例，其中按 `asmParentPath` 归一得到 25 个组合体根平台；红方阵营世界状态在 T28 至 T137 期间持续显示同一组 25 个目标。两组 ID 完全一致，缺失根平台 0 个、额外挂载实例 0 个、本方实例 0 个、身份未解析 0 个、缺少位置或距离 0 个。目标职责分布为火控雷达 1、交战控制 1、远程发射车 8、近程防空 8、防空保障 1、机场固定目标 6。该结果确认多目标回波键、组合体归一和阵营投影已在真实动态引擎链路闭合。
