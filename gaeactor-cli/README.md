# gaeactor-cli

## 1. 这是干什么的

`gaeactor-cli` 是 `gaeactor` 的独立控制面和 SimulationGateway v1 Provider。

它负责：

- 接收外部命令
- 校验命令和参数
- 把命令路由到现有后端适配器
- 输出统一结果
- 提供事件订阅和审计日志
- 在 `/v1` 暴露握手、run 绑定、控制权、严格实时观测、动态动作目录、命令提交/回查、事件补读和安全结算

它不负责：

- 物理仿真
- 动力学计算
- 引擎内部状态真相维护

当前后端仓库位置：`../GaeactorEngineDynaModex`

active 部署至少配置：

```bash
export GAEACTOR_HUB_BASE_URL=http://127.0.0.1:18087
export SIMULATION_GATEWAY_CONTEXT_SECRET='<至少 32 字符、持久且受保护的随机值>'
npm run dev
```

`GET /v1/health/live` 只表示进程存活；`GET /v1/health/ready` 只有在引擎可达、上下文签名已配置且引擎声明全部 v1 active 能力时才返回 200。v1 active 路由不会使用内置动作目录、CLI 内存命令账本或 `/PoiCmd` 作为回退。

---

## 2. 第一版技术栈

第一版直接使用：

- `Node.js 20`
- `TypeScript 5`
- `Fastify`
- `ws`
- `zod`
- `pino`
- `vitest`

---

## 3. Phase One 目标

第一版目标很明确：

- 定义稳定的 canonical command
- 校验 command/result/event envelope
- 接通至少一个现有后端 adapter
- 提供一个可用的 HTTP 入口
- 提供一个简单事件通道
- 记录结构化 audit log

第一版不是要重写引擎。

---

## 4. Quick Start

先在当前目录初始化项目：

```bash
npm init -y
npm install fastify ws zod pino
npm install -D typescript vitest @types/node tsx
```

建议最小 `package.json` scripts：

```json
{
  "scripts": {
    "dev": "tsx src/index.ts",
    "test": "vitest run",
    "test:watch": "vitest"
  }
}
```

建议最小 `package.json`：

```json
{
  "name": "gaeactor-cli",
  "version": "0.1.0",
  "private": true,
  "type": "module",
  "scripts": {
    "dev": "tsx src/index.ts",
    "build": "tsc -p tsconfig.json",
    "test": "vitest run",
    "test:watch": "vitest"
  },
  "dependencies": {
    "fastify": "^5.0.0",
    "pino": "^9.0.0",
    "ws": "^8.18.0",
    "zod": "^3.24.0"
  },
  "devDependencies": {
    "@types/node": "^24.0.0",
    "tsx": "^4.0.0",
    "typescript": "^5.8.0",
    "vitest": "^3.0.0"
  }
}
```

建议最小 `tsconfig.json`：

```json
{
  "compilerOptions": {
    "target": "ES2022",
    "module": "NodeNext",
    "moduleResolution": "NodeNext",
    "rootDir": "src",
    "outDir": "dist",
    "strict": true,
    "esModuleInterop": true,
    "skipLibCheck": true,
    "resolveJsonModule": true,
    "types": ["node"]
  },
  "include": ["src/**/*.ts", "tests/**/*.ts"]
}
```
建议先创建：

```text
src/
  index.ts
  app.ts
  command/
    registry.ts
    envelope.ts
    result.ts
  schemas/
    command.ts
    result.ts
    event.ts
  routing/
    router.ts
  adapters/
    env-ipc/
      client.ts
      mapper.ts
  audit/
    logger.ts
  gateway/
    http/
      routes.ts
      handlers.ts
  tests/
```

---

## 5. 第一批必须先做的文件

优先顺序按这个来：

1. `src/index.ts`
- 启动入口
- 启动 Fastify
- 初始化 logger、router、adapter

2. `src/app.ts`
- 组装应用依赖
- 注册 routes
- 注册基础错误处理

3. `src/schemas/command.ts`
- 定义 command envelope 的 `zod` schema

4. `src/schemas/result.ts`
- 定义统一 result envelope 的 `zod` schema

5. `src/command/registry.ts`
- 注册第一批 canonical commands

6. `src/routing/router.ts`
- 把命令名路由到对应 handler / adapter

7. `src/adapters/env-ipc/client.ts`
- 接一个真实后端

8. `src/audit/logger.ts`
- 输出结构化日志

---

## 6. 第一批命令

第一版先只做这些：

- `environment.query.overview`
- `environment.patch.apply.weather`
- `environment.query.collision`
- `world.entity.query.loaded`
- `world.entity.query.runtime`
- `world.entity.command.action`
- `simulation.runtime.speed.set`
- `events.query.page`

不要一开始铺太多命令面。

---

## 7. v0.1 完成标准

做到下面这些，就算第一版可用：

- 可以通过 HTTP 提交一个 command envelope
- 请求会先经过 `zod` 校验
- router 能按 command name 找到目标处理逻辑
- 至少一个 adapter 能真正调用后端
- 返回统一的 result envelope
- 失败时返回统一 error shape
- 能写出结构化 audit log
- 至少有一组 `vitest` 测试覆盖 command schema 和 router

---

## 8. 第一版明确不做

第一版先不要做这些：

- replay engine
- 完整 snapshot 体系
- 复杂权限平台
- 多后端完备适配
- engine 内部重构
- 任意 world mutation

这些都会拖慢首版交付。

---

## 9. 开发顺序

直接按这个顺序干：

1. 初始化 TS 工程和脚本
2. 写 command/result/event schema
3. 写 command registry
4. 写 router
5. 接 `EnvIpcAdapter`
6. 补 Fastify HTTP 入口
7. 补 `pino` audit log
8. 补 `vitest`
9. 跑通第一条真实命令

---

## 10. 需要时再看这些文档

如果 README 信息不够，再看：

- `./task.md`
- `./CLI_DEVELOPMENT_GUIDE.md`
- `./CLI_CONTROL_PLANE.md`
- `./CLI_INTERFACE_SPEC.md`
- `./CLI_LEGACY_BRIDGE.md`
- `../GaeactorEngineDynaModex/ARCHITECTURE.md`

如果只是开工第一版，优先按本 README 执行，不要先掉进大范围设计。


