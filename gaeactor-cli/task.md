# gaeactor-cli v0.1 Tasks

## 1. 目标

本任务单只服务 `gaeactor-cli` 第一版落地。

第一版只追求一件事：

- 把一条外部命令稳定地送到现有 `gaeactor` 后端
- 返回统一结果
- 记录审计日志

如果任务和这个目标无关，先不要做。

---

## 2. 总体验收

`gaeactor-cli v0.1` 完成时，必须满足：

- 能通过 HTTP 提交一个标准 command envelope
- 请求会经过 `zod` 校验
- router 能按 command name 找到处理逻辑
- 至少一个 adapter 能真实调用后端
- 返回统一 result envelope
- 失败时返回统一 error shape
- 能写出结构化 audit log
- 至少有一组 `vitest` 测试覆盖 schema、router、adapter mock

---

## 3. 任务列表

### Task 1: 初始化工程骨架

目标：

- 建好最小 TypeScript 项目
- 跑通开发和测试命令

输入：

- [README.md](/E:/GaeaV3/gaeactor-cli/README.md)

输出：

- `package.json`
- `tsconfig.json`
- `vitest.config.ts`
- `src/`
- `tests/`

验收标准：

- `npm run dev` 能启动空服务
- `npm test` 能执行空测试或占位测试

---

### Task 2: 定义基础契约

目标：

- 固定第一版输入输出结构

输入：

- [CLI_INTERFACE_SPEC.md](/E:/GaeaV3/gaeactor-cli/CLI_INTERFACE_SPEC.md)

输出：

- `src/schemas/command.ts`
- `src/schemas/result.ts`
- `src/schemas/event.ts`
- `src/command/envelope.ts`
- `src/command/result.ts`

验收标准：

- 存在 `command envelope` 的 `zod` schema
- 存在 `result envelope` 的 `zod` schema
- 存在统一错误结构
- schema 可以导出推导后的 TypeScript 类型

---

### Task 3: 建立命令注册表

目标：

- 让系统知道第一版支持哪些 canonical command

输入：

- [README.md](/E:/GaeaV3/gaeactor-cli/README.md)
- [CLI_INTERFACE_SPEC.md](/E:/GaeaV3/gaeactor-cli/CLI_INTERFACE_SPEC.md)

输出：

- `src/command/registry.ts`

首批命令：

- `environment.query.overview`
- `environment.patch.apply.weather`
- `environment.query.collision`
- `world.entity.query.loaded`
- `world.entity.query.runtime`
- `world.entity.command.action`
- `simulation.runtime.speed.set`
- `events.query.page`

验收标准：

- registry 能列出全部首批命令
- 未注册命令会返回统一错误

---

### Task 4: 实现 router 和 dispatcher

目标：

- 把命令从入口稳定路由到目标处理逻辑

输入：

- `command schema`
- `command registry`

输出：

- `src/routing/router.ts`
- `src/routing/dispatcher.ts`

验收标准：

- router 能按 command name 分发
- 未知命令、schema 错误、内部错误有统一返回
- dispatcher 不直接依赖具体 HTTP 层

---

### Task 5: 接入第一个真实 adapter

目标：

- 跑通第一条真实命令链路

建议优先：

- `EnvIpcAdapter`

如果当前环境更容易：

- 先做 `HubHttpAdapter`

输入：

- [CLI_LEGACY_BRIDGE.md](/E:/GaeaV3/gaeactor-cli/CLI_LEGACY_BRIDGE.md)
- [CLI_INTERFACE_SPEC.md](/E:/GaeaV3/gaeactor-cli/CLI_INTERFACE_SPEC.md)
- [README.md](/E:/GaeaV3/GaeactorEngineDynaModex/README.md)

输出：

- `src/adapters/env-ipc/client.ts`
- `src/adapters/env-ipc/mapper.ts`

或：

- `src/adapters/hub-http/client.ts`
- `src/adapters/hub-http/mapper.ts`

验收标准：

- 至少一个命令能真实调用后端
- 后端原始结果会被映射成统一 result envelope
- 后端错误会被映射成统一 error shape

---

### Task 6: 提供最小 HTTP 入口

目标：

- 让外部可以正式调用 CLI

输入：

- `router`
- `adapter`

输出：

- `src/index.ts`
- `src/app.ts`
- `src/gateway/http/routes.ts`
- `src/gateway/http/handlers.ts`

最小接口建议：

- `GET /health`
- `GET /capabilities`
- `POST /commands`

验收标准：

- 服务可启动
- `POST /commands` 可以接收 command envelope
- `GET /health` 返回基本健康状态

---

### Task 7: 加入审计日志

目标：

- 让首版具备可排查性

输入：

- `command`
- `result`
- `adapter metadata`

输出：

- `src/audit/logger.ts`
- `src/audit/command-audit.ts`

日志至少记录：

- timestamp
- command name
- request id
- session id
- actor
- adapter target
- result status
- error code

验收标准：

- 每次命令请求都会留下结构化日志
- 成功和失败日志格式一致

---

### Task 8: 补最小测试

目标：

- 防止首版一改就塌

输入：

- `schema`
- `registry`
- `router`
- `adapter mapper`

输出：

- `tests/contract/*`
- `tests/routing/*`
- `tests/adapters/*`

最少覆盖：

- command schema 成功/失败校验
- 未注册命令错误
- router 正常分发
- adapter mock 结果映射

验收标准：

- `vitest` 可执行
- 关键路径至少有基础覆盖

---

## 4. 推荐执行顺序

按下面顺序做，不要并行扩散：

1. Task 1
2. Task 2
3. Task 3
4. Task 4
5. Task 5
6. Task 6
7. Task 7
8. Task 8

---

## 5. 第一版明确不做

第一版先不做：

- replay engine
- 完整 snapshot 体系
- 复杂权限系统
- 多后端全覆盖
- shortcut 命令大全
- engine 内部重构
- 任意 world mutation

---

## 6. 建议分工

如果多人并行，建议这样拆：

1. 一人负责 `schema + registry`
2. 一人负责 `router + HTTP gateway`
3. 一人负责 `adapter + mapper`
4. 一人负责 `audit + tests`

前提是先把 Task 1 和 Task 2 做完。
