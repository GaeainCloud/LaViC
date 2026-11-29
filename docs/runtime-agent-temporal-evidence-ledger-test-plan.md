# Runtime Agent 时序证据账本测试方案

## 1. 测试原则

测试重点不是“收到了事件”，而是证明来源、目标、顺序、连续性、位置和恢复边界均正确。所有判定都使用通用实体 ID 和动作，避免测试实现依赖森林火灾硬编码。

## 2. 规则与累计单元测试

| 编号 | 场景 | 预期 |
| --- | --- | --- |
| TEL-01 | 一条合法事件，规则要求两个不同 tick | `collecting` |
| TEL-02 | 两条合法事件来自不同仿真 tick | `satisfied` |
| TEL-03 | 两条事件同一仿真 tick | 不满足 `minDistinctTicks` |
| TEL-04 | 同一 feedback ID 在多个 snapshot 重复出现 | 只累计一次 |
| TEL-05 | 事件来源不是绑定 source | 忽略 |
| TEL-06 | 事件目标不是绑定 target | 忽略 |
| TEL-07 | 证据早于 command accepted | 忽略 |
| TEL-08 | 经纬度为近似 `(0,0)` | 忽略 |
| TEL-09 | 两次位置跳变超过阈值 | 重置窗口并从新事件重新累计 |
| TEL-10 | Runtime tick 断档超过阈值 | 重置窗口 |
| TEL-11 | 缺少 source/target 绑定 | 保持 pending 并返回明确原因 |
| TEL-12 | 规则使用点路径参数 | 正确解析绑定 |

## 3. Outcome 集成测试

| 编号 | 场景 | 预期 |
| --- | --- | --- |
| TEL-13 | ACK accepted，无时序证据 | TaskGoal 等待 |
| TEL-14 | command terminal，时序证据未满足 | 继续等待，不进入 replan |
| TEL-15 | 时序证据满足 | TaskGoal 成功，evidenceRefs 来自账本 |
| TEL-16 | 明确失败反馈 | TaskGoal 失败 |
| TEL-17 | 时序证据等待超时 | `manual_required` |
| TEL-18 | 动作 terminal，平台 detach 尚未可见 | 继续等待 |
| TEL-19 | detach 后续 snapshot 可见 | 投弹 TaskGoal 成功 |
| TEL-20 | 普通同步 eventType terminal mismatch | 仍为 `replan_required` |

## 4. Journal 与恢复测试

| 编号 | 场景 | 预期 |
| --- | --- | --- |
| TEL-21 | 状态变化写入 journal | 生成 `temporal_evidence.updated` |
| TEL-22 | NDJSON round-trip | 状态字段完整保留 |
| TEL-23 | 从多条同账本 journal 事件恢复 | 使用最高版本/最新状态 |
| TEL-24 | 恢复后再次收到旧 feedback ID | 不重复累计 |
| TEL-25 | 恢复后收到下一 tick 合法事件 | 从原窗口继续并可满足 |

## 5. 森林火灾验收

1. UAV 首次发现只创建/执行观测航点，不触发灭火飞机分配。
2. 同一 UAV 对同一火源产生连续两个不同 tick 的有效回波后，观测 TaskGoal 才成功。
3. 其他 UAV、灭火飞机或载荷的回波不能给该 UAV 观测账本加证据。
4. 灭火飞机接近命令 completed 后，接近 TaskGoal 仍等待该飞机自身回波。
5. UAV 回波不能让灭火飞机接近 TaskGoal 成功。
6. 载荷 release terminal 先到、snapshot detach 后到时，任务不产生假 `replan_required`。
7. 日志能回溯每个成功 TaskGoal 使用的来源、目标、证据 tick 和事件 ID。

## 6. 回归命令

```bash
cd runtime-agent
npm test -- --run tests/runtime/temporal-evidence-ledger.test.ts
npm test -- --run tests/runtime/task-goal-active-loop.test.ts
npm test
npm run build
```

仓库级收尾执行：

```bash
./LaViCDeploy/scripts/dev/finish-check.sh --scope changed
```
