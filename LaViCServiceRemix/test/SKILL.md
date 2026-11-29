---
name: lavic-service-mock-test
description: 基于 controller 目录自动生成网关测试（参数内嵌、无独立 mockData 文件），按 user/core 分组并保留全量覆盖；检测接口变动并增量更新；记录运行日志；所有接口先登录再调用；生成后做最小编译校验以保证无编译/导包错误。
---

## 目标与边界

- 为当前项目 `controller` 目录下所有接口生成测试类（接口以 controller 源码为真值来源）。
- 所有接口必须通过网关调用，且调用前先登录获取登录态。
- 测试参数基于注解、字段、枚举与默认值生成，并直接内嵌到测试类（不生成独立 mockData 文件）。
- 生成结果必须可编译、无缺失导包。

## 输入与发现（必读）

- 从 `controller` 目录发现接口（Spring MVC 注解或等价方式）。
- 网关是所有 API 的唯一外部入口。
- 网关基础地址：`http://127.0.0.1:7980`（`server.port: 7980`）。
- 具体接口路径需根据网关路由与重写规则拼装。
- 网关配置文件：`D:/javaSoftware/04.idea/workspace/lavic_service_V2.0/lavic_gateway/src/main/resources/application.yml`。

## 网关路由规则（来自 application.yml，务必遵循）

统一入口前缀通过 `StripPrefix=3` 处理：

- user 服务：`Path=/api/v1/lavic-user/**`，`StripPrefix=3`
  - 对外路径：`/api/v1/lavic-user/...`
  - 下游实际路径：`/...`（去掉 `/api/v1/lavic-user`）
- core 服务：`Path=/api/v1/lavic-core/**`，`StripPrefix=3`
  - 对外路径：`/api/v1/lavic-core/...`
  - 下游实际路径：`/...`（去掉 `/api/v1/lavic-core`）
- gis 服务：`Path=/api/v1/lavic-gis/**`，`StripPrefix=3`
  - 对外路径：`/api/v1/lavic-gis/...`
  - 下游实际路径：`/...`（去掉 `/api/v1/lavic-gis`）
- check 服务：`Path=/api/v1/lavic-check/**`，`StripPrefix=3`
  - 对外路径：`/api/v1/lavic-check/...`
  - 下游实际路径：`/...`（去掉 `/api/v1/lavic-check`）

所有测试必须先执行登录，再使用登录态通过网关调用接口。

## 产出

- 分组测试：按 `user` 与 `core` 分组各生成 1 个测试文件。
- 全量覆盖：所有接口都必须存在测试方法（含无法归类的端点）。
- 参数内嵌：测试参数直接写入测试类；不生成独立 mockData 文件。
- 输出位置：测试类输出到对应服务模块的 `test` 目录下。

## 工作流程

1) 扫描 controller 目录，收集所有 API 端点。
2) 将端点映射到服务模块与分组（能归类到 `user` 或 `core` 时优先归类）。
3) 生成接口签名清单（method + path + params + request schema），写入快照 `test/.skill_state/api_snapshot.json`，并与历史快照比较（使用脚本 `test/scripts/api_snapshot.py`）。
   - 同步输出差异文件：`test/.skill_state/api_diff.json`，用于记录新增/变更/删除端点。
4) 基于 controller 源码生成/更新测试参数（DTO/VO 字段、注解、默认值与枚举），并内嵌到测试类。
5) 生成测试：
   - 分组：`user` 分组测试文件 + `core` 分组测试文件。
   - 全量：按端点生成全量覆盖测试。
6) 每个测试必须：
   - 先登录获取登录态；
   - 通过网关调用接口；
   - 使用对应测试参数（内嵌于测试类）。
7) 若检测到接口变动（新增/变更/删除）：
   - 自动更新对应测试类；
   - 保留已有手写测试，仅替换自动生成区块；
   - 记录变更日志。
8) 生成完成后必须进行最小编译校验，确保测试类可编译且无导包错误（仅校验，不要求实际运行测试）。
   - 默认建议命令：`mvn -pl lavic_user,lavic_core -DskipTests test-compile`
   - 若项目使用其他构建方式，使用项目内已约定的等价命令。
   - 允许通过环境变量 `SKILL_COMPILE_CMD` 覆盖编译命令；若系统找不到 mvn/mvnw，必须显式设置该变量。

## 变更检测与日志

每次 skill 运行完成后，在当前文件夹（`D:\javaSoftware\04.idea\workspace\lavic_service_V2.0\test`）写入或追加日志 `skill_run.log`。仅记录一条简要摘要，不输出大量明细。摘要至少包含：
- 运行时间
- 端点变更数量汇总（新增/变更/删除）
- 更新的测试文件数量
- 编译校验结果（成功/失败/跳过）

## 质量与安全

- 生成过程保持幂等（重复执行不产生重复内容）。
- 保留已有手写测试，仅新增或更新自动生成区块。
- 无法归类到 `user/core` 的端点仍需纳入全量覆盖。
- WebSocket/SSE 等非标准 HTTP 接口可生成占位测试方法，但需标注为跳过或仅做编译校验。

## Scripts

Use `test/scripts/api_snapshot.py` to build and diff the API snapshot. Default output is `test/.skill_state/api_snapshot.json`.

Example:

```
python test/scripts/api_snapshot.py --log test/skill_run.log
```

Use `test/scripts/generate_tests.py` to generate/update gateway tests based on controller sources and the snapshot.
This script preserves hand-written code by only replacing the AUTO-GENERATED block.
By default it runs a minimal compile check; pass `--skip-compile` to skip.

Example:

```
python test/scripts/generate_tests.py --log test/skill_run.log
```