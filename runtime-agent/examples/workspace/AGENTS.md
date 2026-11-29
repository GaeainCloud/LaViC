# Runtime Rules

1. 所有高风险动作必须经过 reviewer。
2. 任意 Agent 不得直接调用 gaeactor，只能输出 proposal。
3. 发射与引爆动作必须具备幂等键。
4. 任一 tick 超时后，默认沿用上一周期 approved actions 或输出 `NOOP`。
5. 多个 tactic agent 可以并行提案，但不能绕过协调器直接 dispatch。
