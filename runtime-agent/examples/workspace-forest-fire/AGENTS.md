# Agent Collaboration Rules

1. 本 workspace 只处理森林防火处置闭环：观察火源、规划需求、分配资源、生成命令、审查派发。
2. 当前事实以 world snapshot 为准；`scenario.md` 只作为稳定想定说明，不在每个 agent prompt 中重复复制。
3. `worldTick` 必须严格解耦：只做世界快照采样、事件归一化、黑板刷新和执行器刷新，不等待 agent proposal/review/dispatch 闭环。
4. 稳定火源 ID 在 `scenario.md` 中登记为 `fire-source-001` 和 `fire-source-002`，实时状态仍以 world snapshot 为准。
5. `plans/forest-fire-suppression.md` 定义协作合同：workflow、artifact schema、guard，而不是实体事实源。
6. 每个 agent 只执行自己的 workflow step，只输出自己负责的 artifact 或 review。
7. agent 之间只通过结构化 artifact 传递意图，避免用散文复述完整想定。
8. 无人机首次发现火源后，观察 agent 为发现者创建 `NewHeading` 指点飞行 TaskGoal；目标必须区分火源中心和 UAV 观测航点，执行航点不得直接使用火源中心。
9. 灭火飞机分配必须等待指点飞行意图之后，同一 UAV 在至少两个不同 tick 对同一火源持续产生有效更新回波。
10. commander 只接受 runtime 的确定性投弹候选；必须先有灭火飞机接近 TaskGoal，且该任务分配的飞机自身在任务创建之后感知到同一火源。
11. 接近任务状态、飞机与火源距离、UAV 回波、其他飞机回波和载荷回波都不能替代已分配飞机自身的投弹前感知证据；commander 只能使用当前世界状态暴露的动作目录。
12. 火源状态由仿真/OODA 更新；agent 不直接操作火源状态，不伪造命中。
13. reviewer 是最终放行点，负责拒绝重复派发、缺参、越权和已经满足目标后的命令。
