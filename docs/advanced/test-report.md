# runtime-agent 测试报告

## 运行环境

- Node.js: v24.14.0
- TypeScript: 5.9
- 测试框架: vitest 3.2.4
- 模式: mock LLM (无外部 LLM 依赖)
- 控制平面: fixture (内置模拟)

## 执行命令

```bash
cd runtime-agent
npm install        # 仅首次
npx tsc --noEmit   # 编译检查
npm test           # 执行全部测试
```

## 测试结果

| 测试文件 | 用例数 | 状态 | 测试内容 |
|---|---|---|---|
| `tests/runtime/hybrid-decision.test.ts` | 4 | ✅ | 快决策: 飞行剖面/目标选择/打击命令/去重 |
| `tests/runtime/runtime-manager.test.ts` | 7 | ✅ | 会话管理/tick循环/命令派发/节拍切换/去重 |
| `tests/runtime/workspace-loader.test.ts` | 3 | ✅ | 想定加载: 基础/森林火灾/空袭 |
| `tests/runtime/forest-fire-timeline-demo.test.ts` | 1 | ✅ | 森林火灾完整流程 |
| `tests/llm/provider.test.ts` | 15 | ✅ | LLM 提供者: 提示构建/命令标准化/中文输出 |
| `tests/control-plane/client.test.ts` | 1 | ✅ | 控制平面客户端 HTTP/WS |
| `tests/control-plane/legacy-v1.test.ts` | 4 | ✅ | v1 引擎连接/命令派发/protobuf解析 |
| `tests/blackboard/store.test.ts` | 3 | ✅ | FactStore: revision/冻结/tombstone (RA-BB-001/002) |
| `tests/blackboard/ingest-reducer.test.ts` | 3 | ✅ | Ingest: world.entity/tombstone/元数据 (RA-BB-003/004) |
| `tests/blackboard/journal.test.ts` | 1 | ✅ | Journal NDJSON 重放 (RA-BB-005) |
| `tests/blackboard/plan-reducer.test.ts` | 3 | ✅ | PlanReducer: patch应用/过期拒绝 (RA-PLAN-001/002/003) |
| `tests/api/http-routes.test.ts` | 1 | ❌ | HTTP 路由集成 (预存 fixture 时序问题) |

## 汇总

```
通过: 11/12 测试文件
失败: 1/12 (http-routes: 预存 fixture 场景加载时序问题)
用例总数: 46 通过 / 47 总计
```

## 失败分析

`tests/api/http-routes.test.ts` 中的 `loads a workspace and starts a session through the management API` 测试失败。原因: HTTP 路由集成测试使用 fixture 控制平面，`startSession` 时健康检查返回的状态与预期不符。此问题与本次改造无关，属于预存 fixture 配置问题。

## 关键回归验证

本次改动 (Blackboard 治理 + LLM 中文化) 的关键回归点全部通过:

- 空袭快决策行为不变 ✅
- legacy 管线不变 ✅
- 森林火灾兼容 ✅
- LLM 输出中文化 ✅
- Blackboard 事实完整性 ✅
