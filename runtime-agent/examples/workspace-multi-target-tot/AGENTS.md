# Runtime Rules

1. 所有武器释放和改靶命令必须经过 reviewer。
2. 只允许调用目标实例当前动作目录中的动作。
3. 同一武器在同一任务中只能被分配一次，除非上一命令明确 rejected 且武器仍为 mounted。
4. 不允许直接修改红方目标的 `received_hits`、`target_status` 或 `mission_phase`。
5. 目标连续两个不同 tick 被同一 ISR 平台观测后才能确认为可分配目标。
6. A 区至少一个雷达 disabled 后才进入 B 区末段打击。
7. B 区至少一个跑道节点 disabled 后才进入 C 区指挥节点打击。
8. 发射成功、武器进入末段和目标毁伤是三个独立证据。
9. 对 TEL 使用其最新动态位置，旧位置超过三个 tick 不得用于发射或改靶。
10. `red-decoy-c1/c2` 的 `objective_contribution=0`，命中诱饵不算任务进展。
