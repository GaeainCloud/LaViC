# Service V2 与 Fetch 分支集成记录

日期：2026-09-04

集成分支：`integration/service-v2-fetch-20260826`

基线提交：`e5dee5abe0043df9bf0ddedbc14f21bd8e5382a1`

目标分支：

- `origin/port/lavic-service-v2-into-runtime-agent`
- `origin/fetch_20260826_wjq`

## 集成原则

1. 先集成 Service V2，验证后再集成 Fetch。
2. 保留当前分支已经验证过的 OODA remove/clear 闭环、运行态队列和页面生命周期保护。
3. Fetch 的高程 UI、Tacview 和运行态增强按功能语义移植，不对冲突文件整文件采用
   `ours` 或 `theirs`。
4. 不接受 Fetch 中将默认部署地址从 `192.168.31.218` 改为
   `192.168.31.214` 的变化。
5. 所有构建和验证使用 JDK 11 与 Release 配置，不构建 Debug 版本。

## 第一阶段：Service V2

执行方式：

```text
git merge --no-ff --no-commit origin/port/lavic-service-v2-into-runtime-agent
```

Git 自动合并无文本冲突，但审查发现目标分支会回退当前 OODA 修复，因此在提交前保留
了基线版本的以下文件：

- `OODAServiceImpl.java`
- `Neo4jUtils.java`
- `RedisThread.java`
- `RedisThreadTest.java`
- `FrontendOodaDebugController.java`

保留内容包括 decorated hash key 解析、remove/clear 无效数据过滤、精确缓存移除、
Neo4j 激活关系过滤/更新，以及仍被前端调用的调试接口。

### Service V2 已吸收能力

- 动态 Gaeactor 运行组启动、停止、PID 和日志排空处理。
- Nacos 持久化、健康检查及 Core/Gateway 启动依赖改进。
- Gateway 的 WebSocket 前置鉴权和 4 MiB frame 配置。
- MinIO 历史资源 URL 的当前部署地址解析。
- HGT 高程资产模型、上传校验、存储、查询和想定绑定后端。
- Web 运行时配置缓存刷新、可配置 Web 端口。

### 集成时追加修正

- 高程资产详情和列表按创建人或绑定租户过滤。
- 上传、详情、列表和更新操作校验当前用户。
- 租户绑定只能选择当前用户所属租户，避免跨租户授权。
- 相同 HGT 内容重复上传时合并当前用户租户权限。
- `pageNum`、`pageSize` 必须为正整数，单页最多 1000 条。
- 删除物理文件失败时恢复已删除的 Mongo 元数据，并保留回滚异常信息。
- 新增高程资产权限、租户绑定和分页边界单元测试。

### 第一阶段验证

JDK 11 定向 Maven 测试：

```text
mvn -pl lavic_core -am \
  -Dtest=ElevationAssetServiceImplTest,GaeactorCommandTest,\
MinioAssetUrlResolverTest,RedisUtilPropertyTest,RedisThreadTest \
  -Dsurefire.failIfNoSpecifiedTests=false test
```

结果：19 项测试全部通过，0 failure、0 error、0 skipped。Maven 仍报告仓库已有的重复
依赖声明和 SLF4J 多绑定警告，本次没有扩大范围处理。

## 第二阶段：Fetch

第一阶段经人工批准并形成可恢复提交后，使用以下方式继续：

```text
git merge --no-ff --no-commit origin/fetch_20260826_wjq
```

预计需要语义解决 10 个文本冲突。处理重点：

- 保留当前 Worker 无丢包队列、位置 revision、防卡死和页面清理骨架。
- 在此基础上吸收高程资产 UI、Tacview Bridge、实体树和渲染增强。
- Web 入口同时保留 Service 的 cache-buster 和 Fetch 的 Tacview 配置注入。
- Nginx 同时保留 `index.js` no-cache 和 Tacview 代理，并限制控制面访问。
- Vite 保留现有 profile、浏览器可达地址和按需 Cross-Origin-Isolation。
- 清理 Fetch 分支已有的行尾空格和文件末尾空行。

### 冲突处理结果

已完成 10 个文本冲突的语义合并：

- Web 入口同时生成业务配置和 Tacview 运行时配置，并分别使用 no-cache 响应。
- Nginx 保留 `index.js` 缓存控制，增加 `/tacview-bridge/` 反向代理和鉴权头转发。
- Worker 使用有界公平队列，位置、控制和普通状态按 `4:2:1` 获得处理机会；位置
  回包继续按序列号拒绝乱序结果。
- `socketRequest.vue` 保留页面切换/刷新清理、渲染循环恢复、位置合帧和运动平滑，
  同时合入权威生命周期 tombstone、零 H3 防误删、模型创建防重和异步 revision 保护。
- 实例树保留配置挂载关系，同时可按引擎运行态快照校准发射后脱离、回收和销毁状态。
- 导弹动作按已知关键字或中英文动作名识别，并补齐隐藏发射参数；提交后等待权威脱离
  事件，不再将暂时缺少位置包直接视为发射失败。
- Vite 保留 profile 中间件、浏览器可达地址和按需 Cross-Origin-Isolation；默认部署
  地址继续使用 `192.168.31.218`。

### 当前工作区可靠性修复的保留

根据合并分析，将原工作区与 Fetch 重叠的 19 个文件作为第四方输入做三方应用，
并补入其依赖的运行态 helper 和测试。保留内容包括：

- Gaeactor 读取请求的超时/中止处理和 Core 按 `recordSig` 代理的运行实例快照；
- 页面生命周期 scope、轮询器、权威删除事件和空容器状态防误清场；
- OODA echo remove 精确匹配、感知域显示策略和控制消息防饥饿；
- 发射动作参数补全、导弹脱离树更新、模型创建 gate、零坐标与乱序位置保护。

原工作区没有被切换、覆盖或清理；此次集成只将上述明确相关的 Web 可靠性变更复制到
独立集成 worktree。

### Tacview 控制面加固

Fetch 原实现的 `/health` 以外控制接口现均要求 `Authorization: admin-Token=<token>`：

- 会话列表只返回当前 token 创建的会话；snapshot、selected-agent、stop 和同记录替换
  均校验会话所有权。
- 同一个 Tacview 监听端口若已被其他 token 的会话占用，返回冲突而不是停止对方会话。
- Tacview Lua 插件的情报目标分页使用 32 字节随机会话能力令牌，该令牌只嵌入实时
  面板隐藏字段，不进入 status 响应。
- CORS 不再使用 `*`；跨域部署必须通过 `TACVIEW_CONTROL_ALLOWED_ORIGINS` 显式放行，
  默认同源 `/tacview-bridge` 代理无需配置。

### 第二阶段验证结果

- `LaViC3DWEB npm run build`：通过，使用 Vite production build，未生成 Debug 构建。
- `LaViC3DWEB npm test -- --run`：新增及相关的 21 个测试文件全部通过；全量结果为
  22 个文件中 21 个通过、99 项中 98 项通过。唯一失败仍是未参与此次合并的
  `learnDetails.spec.js` 的 echo-only 状态断言，`e33cc6b` 到当前结果对该组件及测试
  均无差异，因此记录为既有基线问题。
- Tacview Bridge `npm run check && npm test`：34 项全部通过。
- `docker-compose config --quiet`：通过；未提供本机部署 secret 时只输出变量为空警告。
- `git diff --check`：通过。

## 提交和验证门禁

- 每个 merge commit 前展示暂存文件和用途，等待人工批准。
- push 前再次等待人工批准。
- 最终执行 Web 全量测试与 Release build、Tacview 测试、Compose 配置检查、Core
  测试及 `./LaViCDeploy/scripts/dev/finish-check.sh --scope changed`。
- 当前记录不代表生产验证完成；只有最终集成和部署验证通过后才能转为正式合并候选。
