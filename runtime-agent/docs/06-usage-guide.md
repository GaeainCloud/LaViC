# Runtime-Agent 使用说明

## 1. 代码与目录

工程根目录：

- `/home/alan/GaeaV2/LaViC/runtime-agent`

森林防火标准 workspace：

- `/home/alan/GaeaV2/LaViC/runtime-agent/examples/workspace-forest-fire`

关键文件：

- `examples/workspace-forest-fire/runtime.json`
- `examples/workspace-forest-fire/soul.md`
- `examples/workspace-forest-fire/user.md`
- `examples/workspace-forest-fire/tools.md`
- `examples/workspace-forest-fire/memory.md`
- `examples/workspace-forest-fire/.agents/*/agent.md`

离线时间轴 demo：

- `src/control-plane/timeline-demo.ts`
- `src/demo/forest-fire-timeline-demo.ts`

## 2. workspace 规范

当前标准结构只保留：

- `runtime.json`
- `soul.md`
- `user.md`
- `tools.md`
- `memory.md`
- `.agents/<agentId>/agent.md`

简单场景默认不要求单独维护 `.workflows/*.md`。
如果没有显式 workflow，运行时会自动生成 `default`，按：

- `state`
- `tactic/custom`
- `coordinator`
- `dispatcher`
- `reviewer`

这条顺序执行。

## 3. 常用命令

在项目目录执行：

```bash
cd /home/alan/GaeaV2/LaViC/runtime-agent
```

构建：

```bash
npm run build
```

测试：

```bash
npm test
```

运行离线森林防火 demo：

```bash
npm run demo:forest-fire
```

## 4. mock 模式

默认就是 mock LLM，不需要任何 key。

执行后会生成：

- `/home/alan/GaeaV2/LaViC/runtime-agent/tmp/runtime-agent-forest-fire-demo.json`
- `/home/alan/GaeaV2/LaViC/runtime-agent/tmp/runtime-agent-forest-fire-demo.log`

含义：

- `demo.json`：完整 transcript，含每个 tick 的 snapshot、proposal、review、dispatch
- `demo.log`：runtime-manager 输出的 proposal/review/dispatch 日志

## 5. Minimax 真实模型模式

当前 provider 走 OpenAI-compatible 兼容层，可直接接 Minimax。

推荐命令：

```bash
cd /home/alan/GaeaV2/LaViC/runtime-agent
export RUNTIME_AGENT_LLM_PROVIDER=openai-compatible
export RUNTIME_AGENT_LLM_BASE_URL=https://api.minimaxi.com/v1
export RUNTIME_AGENT_LLM_API_KEY=<your_key>
export RUNTIME_AGENT_LLM_PLANNER_MODEL=MiniMax-M2.1
export RUNTIME_AGENT_LLM_REVIEWER_MODEL=MiniMax-M2.1
export RUNTIME_AGENT_LLM_EXTRACTOR_MODEL=MiniMax-M2.1
export RUNTIME_AGENT_DEMO_EXTRA_TICKS=1
export RUNTIME_AGENT_DEMO_FAST_FIRE=1
npm run demo:forest-fire
```

说明：

- `RUNTIME_AGENT_DEMO_FAST_FIRE=1` 会把“位置更新 + 火源发现”压缩到首个 tick，适合真实模型联调
- `RUNTIME_AGENT_DEMO_EXTRA_TICKS=1` 表示只跑到 tick2
- tick1 是无人机位置更新与巡检心跳
- tick2 是火源发现与一次灭火决策

如果要排查模型原始输出，可加：

```bash
export RUNTIME_AGENT_LLM_DEBUG_FILE=/home/alan/GaeaV2/LaViC/runtime-agent/tmp/minimax-debug.log
```

这个文件现在按 JSONL 记录每轮模型调用，包含：

- `request`
- `raw`
- `normalized`
- `recovered`
- `error`

每条记录都带：

- `roundId`
- `kind`
- `agentId`
- `role`
- `tickId`

## 6. 事件与日志怎么看

森林防火 timeline demo 的关键事件顺序：

1. `entity_position_update`
2. `fire_source_detected`
3. `decision_proposed`
4. `decision_reviewed`
5. `decision_dispatched`
6. `command_ack`

查看 transcript：

```bash
sed -n '1,260p' /home/alan/GaeaV2/LaViC/runtime-agent/tmp/runtime-agent-forest-fire-demo.json
```

查看决策日志：

```bash
sed -n '1,260p' /home/alan/GaeaV2/LaViC/runtime-agent/tmp/runtime-agent-forest-fire-demo.log
```

查看模型原始输出：

```bash
sed -n '1,260p' /home/alan/GaeaV2/LaViC/runtime-agent/tmp/minimax-debug.log
```

## 7. 当前森林防火 Agent 拓扑

- `uav-fire-scene-observer`
  作用：从事件里确认 `fire_source_detected`
  作用：把发现结论转成灭火方案草案
- `air-resource-coordinator`
  作用：为火源分配灭火飞机
- `forest-fire-incident-commander`
  作用：生成最终 `world.entity.command.action`
- `forest-fire-safety-reviewer`
  作用：对 proposal 做最终放行

## 8. 当前已实现的日志输出

`runtime-manager` 每个 tick 会写三类日志：

- `runtime tick proposals`
- `runtime tick review decision`
- `runtime tick dispatch result`

这些日志默认由 demo 写到：

- `/home/alan/GaeaV2/LaViC/runtime-agent/tmp/runtime-agent-forest-fire-demo.log`
