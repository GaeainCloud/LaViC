# Gaeactor 与 Runtime-Agent 联调修复总结

更新时间：2026-05-18

关联文档：`EVENT_PIPELINE_DEBUG.md`

## 背景

本轮问题集中在红方战机 3254 的运行时感知、runtime-agent 决策闭环和导弹执行链路。典型现象包括：

- 3254 刚感知到 3261 后，前端感知域停止刷新，后续目标不再稳定进入已探测目标列表。
- 3254->3261 的事件日志一度表现为 `ADD`/`REMOVE` 反复出现，缺少稳定 `UPDATE`。
- runtime-agent 在 LLM 模式下 tick 被慢决策拖慢，且多个 tick 会重复下发同一类打击指令。
- 决策里出现 `strike` 后，引擎没有按目标 entity 当前位置发射导弹，导弹速度和燃料参数也不满足测试预期。
- 前端和服务端曾临时把速度、航向写入想定启动流程，导致场景数据和运行时控制边界不清晰。

## Gaeactor 侧修复

### 事件更新稳定性

已修复事件生产侧只在 H3 cell 变化时才触发 `UPDATE` 的问题。现在事件已存在且仍有效时，只要 sensor/entity 物理字段、sensor 属性、高度约束发生变化，或距离上次事件超过更新间隔，就可以产生 `UPDATE`。

相关文件：

- `GaeactorEngine/gaeactor-environment/gaeactor_processor.cpp`
- `GaeactorEngine/gaeactor-environment/gaeactor_processor_normal.cpp`
- `GaeactorEngine/gaeactor-environment-ex/gaeactor_processor.cpp`
- `GaeactorEngine/gaeactor-environment-ex/gaeactor_processor_normal.cpp`

`REMOVE` 已加入 hysteresis 保护，避免覆盖边界抖动或刷新竞态导致事件立即删除。`reserve_hexidxslist` 也纳入事件刷新判断，避免覆盖集合没有 append/remove 时静默跳过更新。

### Sensor 覆盖刷新

运行时 step 未完成或引擎忙时，sensor 覆盖曾可能没有及时刷新，导致前端看起来像“感知域停住”。已补充 field media 刷新路径，在发布前刷新 passive field media，并在必要时对 sensing media 执行 `sense()`，保证 gaeactor 输出给前端和 runtime-agent 的覆盖数据继续随平台移动更新。

相关文件：

- `GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp`
- `GaeactorEngineDynaModex/dyniel/instagent/Instagent.h`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.h`

### Tick 卡顿与 skip

`last_step_unfinished_skip` 的直接原因是上一仿真步尚未完成时新 step 已到达。当前修复方向是降低刷新阻塞、补齐 step-abort 后的覆盖刷新，并让 runtime-agent 的 LLM 慢决策离开 tick 热路径。这样 tick 不再等待 LLM 完成，重复 skip 的概率降低。

相关文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/TaskThreadPoolEx.h`
- `GaeactorEngineDynaModex/dyniel/propagator/PropagatorBase.cpp`
- `runtime-agent/src/runtime/runtime-manager.ts`

### 导弹执行参数

导弹目标点已改为使用目标 entity 的当前位置，而不是 sensor 事件里的旧位置。导弹极速提升到 2000+，并降低燃油消耗，避免发射后速度越来越慢、无法形成有效拦截。

相关文件：

- `GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_missile_targeting/MissileProNav.cpp`
- `GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_missile_targeting/MissileProNav.h`
- `GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_missile_targeting/iagnt_dynamics_missile_targeting.cpp`
- `GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_missile_targeting/iagnt_dynamics_missile_targeting.json`

## 前端与服务端边界调整

前端感知域显示由 gaeactor 数据驱动。已优化运行时覆盖数据缓存和渲染逻辑，避免 active cache 被新数据错误清空，并按 sensor/media 维度维护感知域。

相关文件：

- `LaViC3DWEB/src/views/socketRequest.vue`

本次又移除了想定启动相关的临时硬编码：

- `LaViC3DWEB/src/components/situation/LeftPanel.vue` 不再新增“初始航向”输入，也不再把 `speed0/azimuth` 写进每个航路点的 `speed/yaw/yawEx/useExt`。
- `LaViCServiceRemix/lavic_core/src/main/java/com/gaea/service/doe/impl/DoeConfigServiceImpl.java` 不再在发送运行样式给 gaeactor 前用 `patternAgentUpdates.patternAgentAzimuth` 覆盖 `AgentRunningPattern`。

现在启动想定只发送数据库中保存的运行样式；运行时的航向、速度、高度应由 runtime-agent 或正式控制接口下发，而不是混入 Web/ServiceRemix 的启动流程。

## Runtime-Agent 侧修复

### LLM 配置与模式切换

已修复 LLM 配置保存和重启后恢复问题，配置页可在 `mock` 与 `openai-compatible` 之间切换并保存到配置文件。

相关文件：

- `runtime-agent/src/runtime/runtime-manager.ts`
- `runtime-agent/src/llm/provider.ts`
- `runtime-agent/src/api/http/command-center-page.ts`
- `runtime-agent/src/api/http/routes.ts`
- `runtime-agent/examples/runtime-agent.config.json5`

### 快/慢决策

runtime-agent 已引入 hybrid 架构：

- 快决策每 tick 运行，读取结构化 plan 和当前 snapshot，生成可立即执行的飞行与打击命令。
- 慢决策在后台运行 LLM，不阻塞 tick，单次默认预算 5s，超时后进入退避。
- 命令闸门按目标、动作和飞行参数做去重，避免多个 tick 因同一个感知事件重复打击。

相关文件：

- `runtime-agent/src/runtime/hybrid-decision.ts`
- `runtime-agent/src/runtime/runtime-manager.ts`
- `runtime-agent/examples/workspace-air-strike/plans/red-air-strike.md`
- `runtime-agent/examples/workspace-air-strike/runtime.json`

当前慢决策主要用于态势分析、trace 和审计，还没有把 LLM 输出正式写回 active plan。因此需要改变整个想定执行逻辑时，下一步应实现“慢决策输出 plan patch、快执行解释 plan patch”的闭环。

## 验证结论

已完成的关键验证包括：

- gaeactor Release 构建、静态运行态重部署和基础 smoke 检查通过。
- 正式想定接口设置 3254 速度 300、航向 110 后启动，`AgentRuntimeState` 中 3254 速度和航向生效。
- 3254->3261 事件日志稳定出现 `UPDATE`，采样窗口内未再观察到 `ADD/REMOVE` 反复振荡。
- runtime-agent TypeScript build 通过，关键 HTTP、hybrid decision、LLM provider 测试通过。

仍需继续验证的点：

- 多目标场景下 3255、3259、3261 等目标的覆盖刷新和前端呈现应持续观察，重点看 sensor 覆盖是否每 tick 随 3254 更新。
- 慢决策当前不直接改变 active plan；要实现饱和打击、目标优先级重排等多 agent 任务规划，还需要补齐 plan patch schema 和应用链路。
