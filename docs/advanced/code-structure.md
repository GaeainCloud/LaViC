# runtime-agent 代码结构

## 模块总览

| 模块 | 文件数 | 职责 |
|---|---|---|
| `src/agents/` | 2 | Agent 生命周期管理 + LLM 调用执行 |
| `src/blackboard/` | 7 | Blackboard 事实源: store, journal, ingest-reducer, plan-reducer, resource-lock |
| `src/runtime/` | 11 | 运行时核心: 策略, 执行器, 时序管理, 仿真检测 |
| `src/runtime/strategies/` | 2 | DecisionStrategy 实现 (staged-pipeline, hybrid-acceleration) |
| `src/runtime/executors/` | 5 | FastExecutor 插件 (flight-profile, target-binding, air-strike, action-dispatcher, safety-guard) |
| `src/llm/` | 3 | LLM 提供者 (mock, openai-compatible, init-runner) |
| `src/control-plane/` | 3 | 控制平面客户端 (v1 legacy, v2 cli, timeline-demo) |
| `src/api/` | 4 | HTTP API + WebSocket + 指挥室/决策追溯页面 |
| `src/planner/` | 1 | 命令编译与派发 |
| `src/audit/` | 1 | 本地审计日志 |
| `src/workspace/` | 1 | 想定加载器 |
| `src/schemas/` | 2 | Zod schema 定义 |
| `src/demo/` | 5 | 演示想定 (空袭/森林火灾/基准测试) |
| `tests/` | 12 | 单元测试 + 集成测试 |

## 数据流

```
Workspace Loader (tools.md/memory.md/plan.md)
    → Blackboard (goals, entity facts)
    → DecisionStrategy (staged-pipeline / hybrid-acceleration)
        → FastExecutor(s) (算法 + 规则)
        → Slow Agent Pipeline (LLM observer → planner → commander → reviewer)
    → TickFinalizer (gate → dispatch → audit → journal)
    → ControlPlaneClient (gaeactor-cli → C++ 引擎)
```
