# 测试方案

## 1. 测试目标

验证以下核心能力：

- 配置正确性
- 多 Agent 协同正确性
- 1Hz 稳定性
- 控制平面对接正确性
- 审查链有效性

## 2. 测试分层

### 2.1 配置层测试

测试内容：

- Markdown frontmatter 校验
- workflow 语法校验
- agent 引用完整性
- reviewChain 完整性
- blackboardView 合法性

重点：

- 发现配置错误应在启动阶段失败
- 不允许运行期才暴露结构性错误

### 2.2 单元测试

测试对象：

- snapshot 转换器
- blackboard reducer
- proposal merger
- reviewer rules
- idempotency key 生成器
- tick timeout fallback

工具：

- `vitest`

覆盖点：

- proposal 冲突消解
- reviewer 拒绝重复发射
- reviewer 拒绝越权动作
- dispatch payload 生成

### 2.3 集成测试

测试对象：

- runtime-agent 与 `LaViCServiceRemix` 的 HTTP/WS 集成

测试内容：

- snapshot 获取
- events 订阅
- batch dispatch
- audit 写入
- WS 中断重连

方法：

- mock 控制平面
- replay 示例 payload

### 2.4 联调测试

测试对象：

- runtime-agent + LaViCServiceRemix + gaeactor

场景：

- 单目标分配
- 单机发射
- 双机协同接战
- reviewer 拒绝重复打击
- 指挥链调整后继续运行

### 2.5 压力与稳定性测试

测试内容：

- 单 session 长稳
- 多 session 并发
- 高频事件推送
- snapshot 数据量上升

关注指标：

- tick 95 分位耗时
- tick 漏发率
- dispatch 成功率
- WS 恢复时延
- session 内存增长

## 3. 关键验收指标

第一阶段建议指标：

- 单 session 决策频率：`>=1Hz`
- 95 分位 tick 耗时：`<800ms`
- reviewer 对重复高风险动作拦截成功率：`100%`
- session 连续运行：`>=2h`
- WS 断开自动恢复：`<=5s`

## 4. 典型测试用例

### 用例 1：重复发射拦截

前提：

- 同一目标已被 stable engagement 锁定

期望：

- tactic agent 可以提案
- reviewer 拒绝第二次 `FIRE`
- dispatch 只发送一次

### 用例 2：低可信目标禁止打击

前提：

- 目标航迹存在但可信度低

期望：

- 允许 `SET_TARGET`
- 拒绝 `FIRE`

### 用例 3：资源冲突仲裁

前提：

- 两个 tactic agent 竞争同一武器资源

期望：

- coordinator 只保留一个 proposal
- reviewer 不再看到重复资源请求

### 用例 4：tick 超时降级

前提：

- 某 tactic agent 推理超时

期望：

- 本 tick 丢弃该 proposal
- session 不崩溃
- 保持其余 Agent 正常运行

## 5. 测试数据来源

使用本目录 `examples/payloads/` 中的示例 payload：

- `runtime-snapshot.example.json`
- `runtime-events.example.jsonl`
- `batch-dispatch.request.json`
- `batch-dispatch.response.json`
- `audit-tick.request.json`

## 6. 回归策略

每次修改以下内容都必须回归：

- workflow parser
- reviewer 规则
- action mapper
- dispatch 协议
- blackboard schema
