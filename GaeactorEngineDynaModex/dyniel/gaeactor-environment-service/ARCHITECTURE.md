---
title: GaeActor Environment Service 架构方案
---

**目标与范围**
- 提供环境服务：实时天气、自定义天气、高程、建筑物、水文、基础碰撞检测。
- 独立进程运行，为 instagent-* 模块与相关子系统提供查询与事件推送。
- 优先复用现有通信与数据分发方案：GaeaComm、CommClusterService、Redis。

**复用与集成策略**
- 统一通信总线：复用 GaeaComm 封装的发布/订阅与协议帧，兼容 CommClusterService 回调。
- 状态数据同步：复用 Redis 键空间以支持 OODA/位置/环境数据的轻量共享与跨服务同步。
- Qt 运行时：复用现有 Qt c++17 事件循环与信号/槽模式。
- 参考交互路径与代码：
  - Instagent 接收槽与变量池更新：[Instagent.cpp:L3972-L4080](file:///e:/Gaea/DynaModex/dyniel/instagent/Instagent.cpp#L3972-L4080)
  - 通信栈接收映射：[CommStackReceiver.cpp](file:///e:/Gaea/DynaModex/dyniel/instagent/CommStackReceiver.cpp)
  - 发送发布与汇聚：[GaeaComm.cpp:L270-L485](file:///e:/Gaea/DynaModex/dyniel/gaeacomm/GaeaComm.cpp#L270-L485)
  - 发布回调派发：[GaeaComm.cpp:L515-L579](file:///e:/Gaea/DynaModex/dyniel/gaeacomm/GaeaComm.cpp#L515-L579)

**分层设计**
- 进程层
  - 组件：EnvironmentServiceApp（main）、配置加载、日志。
  - 职责：管理生命周期、初始化通信、注册路由与数据提供者。
- 通信层
  - GaeaCommAdapter：向通信总线发布环境事件/状态；可选订阅命令。
  - EnvIpcServer：本地 IPC（QLocalServer + JSON-RPC 风格）用于请求/配置写入。
- 领域服务层
  - WeatherService：实时与自定义天气聚合；时空插值；事件推送。
  - ElevationService：高程查询（DEM/TIN）；坡度/法线估计。
  - BuildingService：建筑物检索（BBox/栅格索引）。
  - HydroService：水系/水体查询与流向近似。
  - CollisionService：轻量碰撞检测（点/线段与建筑/水体/地表）。
- 数据源层
  - Provider 接口与实现：IWeatherProvider/IElevationProvider/IBuildingProvider/IHydroProvider。
  - 实现示例：WeatherProviderRt（实时）、WeatherProviderCustom（自定义）、ElevationProvider（DEM/TIN 适配）、BuildingProvider（CityGML/GeoJSON）、HydroProvider（Shapefile/GeoJSON）。

**数据契约（建议）**
- 总线主题（GaeaComm）
  - ENV.WEATHER.{areaId}：当前天气快照与变更事件
  - ENV.ELEVATION：位置高程查询响应（批量）
  - ENV.BUILDING：区域建筑物要素摘要
  - ENV.HYDRO：水文要素摘要
  - ENV.COLLISION：碰撞事件/告警
- Redis 键空间
  - env:weather:{areaId} -> JSON 快照
  - env:elev:{tileId}:{x}:{y} -> 数值/JSON
  - env:bld:{areaId} -> 要素集合摘要
  - env:hydro:{areaId} -> 要素集合摘要
- IPC JSON-RPC 方法（本地）
  - getWeather({lat,lon,alt}) -> {temp, wind, precipitation, visibility, ts}
  - setCustomWeather({areaId, model}) -> {ok}
  - getElevationAt({lat,lon}) -> {elev, slope, normal}
  - getBuildingsInArea({bbox}) -> {features[]}
  - getHydroAt({lat,lon}) -> {features[]}
  - checkCollision({geometry, types}) -> {hit, details[]}

**事件与订阅**
- 变更事件通过 ENV.* 主题发布，Instagent/Hub 侧通过 GaeaComm 回调接收。
- 写入型操作（如 setCustomWeather）通过本地 IPC 进入服务，再由服务内部更新 Redis 与总线状态。

**可扩展性**
- Provider 接口稳定，按需新增实现（例如不同数据源或算法）。
- 路由器基于方法名分发，易于新增 RPC 方法。
- 数据契约以 JSON + 二进制（protobuf）双轨支持：IPC 用 JSON，跨进程总线用 protobuf。

**健壮性与错误处理**
- IPC 层对 JSON schema 做基本校验，返回结构化错误码。
- Provider 层对数据缺失与超界做降级（返回默认或最近邻估计）。
- 碰撞检测层对复杂几何采用近似（多级包围盒/栅格），保障实时性。

**性能与并发**
- Qt 事件循环 + 线程池（按需）用于密集查询（如批量高程）。
- 数据索引（栅格/四叉树/BBox 列表）用于建筑/水文空间查询。
- 内存缓存（LRU）用于热点区域提升命中率。

**安全**
- 仅本地 IPC 暴露写入型操作；跨进程总线以只读订阅为主。
- 清理敏感字段（例如外部数据源凭证）不经总线传播。

**部署与运行**
- 独立可执行，启动后注册 QLocalServer 名称 gaeactor-env-svc。
- 可选开启 GaeaCommAdapter，根据编译宏或配置决定是否发布到总线。

**与 Instagent 交互路径（建议）**
- Instagent 通过 GaeaComm 订阅 ENV.* 事件或主动查询（脚本层）。
- 位置/导航更新触发时，Agent 可从 Redis/总线读取环境快照并更新 varpool。
- 参考：
  - 发送发布：[GaeaComm.cpp](file:///e:/Gaea/DynaModex/dyniel/gaeacomm/GaeaComm.cpp)
  - 接收派发：[Instagent.cpp](file:///e:/Gaea/DynaModex/dyniel/instagent/Instagent.cpp)

**里程碑（实现顺序）**
- M1：IPC 与请求路由骨架；Provider 接口与空实现；基本数据契约。
- M2：天气/高程最小可用实现；总线发布适配。
- M3：建筑/水文查询与轻量碰撞检测；缓存与索引。
- M4：健壮性与性能优化；更多数据源适配。

