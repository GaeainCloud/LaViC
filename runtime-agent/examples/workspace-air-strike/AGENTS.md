# Runtime Rules

1. 所有装订与打击命令必须经过 reviewer。
2. 未发现可打击目标前，允许低频决策；发现后决策频率切到接近 1Hz。
3. 红方战机飞行剖面固定为速度 300、航向 110、高度 3000。
4. 只保留打击闭环所需上下文，避免无意义事件和长描述进入 LLM。
5. 若缺少独立挂载武器 id，可先保持目标绑定语义并直接下发打击命令，不要阻塞闭环。

## 闭环决策规则

6. **检查执行反馈**：每个 agent 决策前必须先读取 `executionFeedback.lastCommandResults`，确认哪些命令已经被 accept/reject。
7. **任务状态驱动**：根据 `missionState.phase` 决定当前该做什么：
   - searching: 等待目标发现
   - transit: 维持飞行剖面
   - detected: 装订目标 (ASSIGN_HANDLE_AGENTS)。若后端无法返回 handleId，可直接进入打击命令验证。
   - assigned: 执行打击 (wTWpSCUl)
   - striking/struck: 保持状态，不重复操作
8. **禁止重复命令**：同一 action+targetId+agentId 组合只允许执行一次。
9. **阶段不跳步**：transit → detected → assigned → striking，必须按顺序推进。
10. **真实想定目标类型**：当前 LaViC 想定可能返回 `air_platform`、`ground_target`、`AWC`、`CCA` 或 `bunker`，这些都属于 strike-worthy target；不要只按 demo 的 bunker 关键词判断。
