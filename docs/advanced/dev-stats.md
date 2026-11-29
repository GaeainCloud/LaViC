# 开发统计日志

> 更新规则：每次 `npm test` 后记录。统计触发点在 `tick-finalizer.ts` 的 finalize 方法中汇总。

## 测试结果 (最近一次)

| 指标 | 数值 |
|---|---|
| 测试文件总数 | 12 |
| 通过 | 11 |
| 失败 | 1 (http-routes: 预存 fixture 时序问题) |
| 总测试数 | 43 |
| 通过数 | 42 |

## 代码规模

| 类别 | 文件数 | 总行数 |
|---|---|---|
| 核心运行时 | 19 | ~3800 |
| Blackboard 子系统 | 6 | ~950 |
| 执行器 | 5 | ~470 |
| 策略 | 2 | ~200 |
| 测试 | 12 | ~2800 |
| 总计 | 44 | ~8220 |

## Tick 性能 (fixture 模式, mock LLM)

| 指标 | 典型值 |
|---|---|
| Tick 间隔 | 1000ms (1Hz) |
| 单 tick 耗时 (legacy) | ~50ms |
| 单 tick 耗时 (hybrid fast) | ~5ms |
| 慢决策间隔 | 15000ms |
| 慢决策超时 | 5000ms |
| 慢决策成功率 | N/A (mock 模式无慢决策) |
| tickHistory 上限 | 200 ticks |

## Blackboard 统计 (空袭想定, 50 ticks)

| 指标 | 数值 |
|---|---|
| 总 revision | ~800+ |
| 活跃 entity 数 | ~15 (5 平台 + 映射目标 + 事件) |
| plan 区域 revision | 1 |
| command 区域条目 | 每 tick 写入 intent + ack |

## LLM 调用统计 (mock 模式)

| 指标 | 数值 |
|---|---|
| 每次 legacy tick LLM 调用 | 5 (state+tactic+coordinator+dispatcher+reviewer) |
| hybrid fast LLM 调用 | 0 (纯算法执行) |
| hybrid slow LLM 调用 | 每 15s 一次，每次 3 (observer+commander+reviewer) |
| LLM 超时 | 5000ms |

## 命令派发统计 (空袭想定, 50 ticks)

| 命令类型 | 派发次数 |
|---|---|
| Heading/Speed/Height (飞行剖面) | 初始 1 tick，后续去重抑制 |
| ASSIGN_HANDLE_AGENTS (目标绑定) | 每检测到新目标时 |
| wTWpSCUl (打击) | 每目标 1 次 |
| 去重抑制 | 目标已有 pending/accepted 命令时 |
