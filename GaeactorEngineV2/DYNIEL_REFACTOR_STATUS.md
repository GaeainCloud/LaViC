# dyniel 子项目重构状态对照

更新日期：2026-04-27

## 1. 状态定义

| 状态 | 含义 |
| --- | --- |
| 已完成（Phase 1） | 已在 V2 中落到明确 Rust 路径，且不是空壳；当前 Java 后端/前端接入链路可用 |
| 部分完成 | 架构和主要路径已经落地，但旧版语义还没有 1:1 全量复刻 |
| 占位完成（Phase 2） | 只完成 crate / module 边界预留，后续环境层、传播层、物理层继续填实现 |
| 未开始 / 暂不纳入 | 当前没有对应 Rust crate，或属于独立 GUI / 运维工具 / 沙箱，暂未迁移 |

## 2. 总体判断

- `dyniel` 的 **Phase 1 主链** 已经形成：`dynielcore`、`dyniel`、`gaeactor-hub`、`instagent` 及其核心插件族已经被拆进 `gaeactor-core / runtime / compat-java / dynamics / model-sdk / transmit / replay / app`。
- `GaeactorEngine` 与 `DynaModex` 最关键的 **Java 兼容接口面** 已经大面积接回 Rust，当前重点不再是“有没有路径”，而是继续补深语义。
- `propagator / sensorcluster / commcluster / freqdist / gaingraph / heightevent / RCS / 环境服务` 这一大族目前仍以 **Phase 2 预留** 为主，结构已立住，但绝大多数还不是正式迁移完成态。
- `manager / monitor / viewer / console / Qt 工具 / 沙箱 / demo / 测试工程` 这类项目目前还没有做 1:1 Rust 迁移，后续应按“是否仍保留产品价值”决定要不要继续迁。

## 3. Phase 1 主链项目

| 旧子项目 | 旧职责判断 | V2 当前对应路径 | 状态 | 说明 |
| --- | --- | --- | --- | --- |
| `dynielcore` | 核心 DTO、基础类型、运行时公共定义 | `crates/gaeactor-core`<br>`crates/gaeactor-entity`<br>`crates/gaeactor-event` | 部分完成 | 核心模型已拆出，但不是旧目录逐文件直译 |
| `dyniel` | 主入口、运行编排、定时推进 | `crates/gaeactor-app`<br>`crates/gaeactor-runtime` | 已完成（Phase 1） | 新入口已经是 Rust 原生宿主，不再保留旧 Qt/可执行布局 |
| `dynielmssn` | mission/config 侧定义 | `crates/gaeactor-scene`<br>`crates/gaeactor-runtime/src/scene_config.rs` | 部分完成 | `ExperimentConfig` 已接入并归一化；完整 mission 语义仍待补深 |
| `instagent` | 运行时实体、动作、插件绑定、动力学承载 | `crates/gaeactor-runtime`<br>`crates/gaeactor-dynamics`<br>`crates/gaeactor-model-sdk` | 部分完成 | 是当前 Rust 重构的核心保留对象之一 |
| `instagent-plugins-dynamics` | 动力学插件族 | `crates/gaeactor-dynamics/src/plugins/dynamics/` | 部分完成 | 目录级拆分已完成，多个旧插件名已有内建映射，但精细语义未齐 |
| `instagent-plugins-pathplanners` | 路径规划插件 | `crates/gaeactor-dynamics/src/plugins/planners.rs` | 部分完成 | 插件类别保留，但不是每个旧 planner 都已独立迁完 |
| `instagent-plugins-rschedulers` | 运行时调度插件 | `crates/gaeactor-dynamics/src/plugins/schedulers.rs` | 部分完成 | 已保留类别和接线；旧调度器语义仍需继续迁 |
| `instagent-plugins-vardecorators` | 变量装饰器插件 | `crates/gaeactor-dynamics/src/plugins/decorators.rs` | 部分完成 | 结构已保留，细节实现仍是简化版 |
| `gaeactor-hub` | HTTP hub、DTO、driver、数据汇聚与控制入口 | `crates/gaeactor-compat-java`<br>`crates/gaeactor-app`<br>`crates/gaeactor-runtime`<br>`crates/gaeactor-transmit`<br>`crates/gaeactor-replay` | 已完成（Phase 1） | 当前 Java/前端兼容主入口已经迁入 Rust；Phase 1-A 缺失 HTTP 端点已补齐，剩余主要是更深语义与动力学/回放增强 |
| `gaeacomm` | 通信对象/通道基础层 | `crates/gaeactor-transmit` | 部分完成 | 传输边界、总线、消息封装已落地，但旧通信库全量能力未迁 |
| `gaeaobject` | 对象序列化、通用对象抽象 | `crates/gaeactor-core`<br>`crates/gaeactor-entity` | 部分完成 | Rust 侧以 typed model + serde 取代旧对象库 |
| `GaeaVariable` | 变量定义与承载 | `crates/gaeactor-core`<br>`crates/gaeactor-model-sdk` | 部分完成 | 概念已吸收进 typed model / plugin config，未做 1:1 crate 复刻 |
| `gaeaflux` | flux/流式分发基础 | `crates/gaeactor-transmit`<br>`crates/gaeactor-replay` | 部分完成 | 以 transmission + replay 方式吸收了主用途 |

## 4. 动力学插件族细分

| 旧子项目 | V2 当前对应路径 | 状态 | 说明 |
| --- | --- | --- | --- |
| `instagent-plugins-dynamics/iagnt_dynamics_ship_simple` | `crates/gaeactor-dynamics/src/plugins/dynamics/ship_simple/` | 部分完成 | 已有独立插件目录和 motion 实现 |
| `instagent-plugins-dynamics/iagnt_dynamics_uav_ctbr` | `crates/gaeactor-dynamics/src/plugins/dynamics/uav_ctbr/` | 部分完成 | 已有独立插件目录和 motion 实现 |
| `instagent-plugins-dynamics/iagnt_dynamics_general_main_path_follower` | `crates/gaeactor-dynamics/src/plugins/dynamics/general_main_path_follower/` | 部分完成 | 已有独立插件目录和 motion 实现 |
| `instagent-plugins-dynamics` 其他 legacy dynamics | `crates/gaeactor-dynamics/src/plugins/dynamics/*` | 部分完成 | 已按“一插件一目录”重构，但多数仍是 profile/builtin 兼容而非旧算法全量重写 |

## 5. 环境 / 传播 / 感知 / 通信物理族

| 旧子项目 | 旧职责判断 | V2 当前对应路径 | 状态 | 说明 |
| --- | --- | --- | --- | --- |
| `propagator` | 传播核心 | `crates/gaeactor-propagation` | 占位完成（Phase 2） | crate 边界已建，正式传播求解还没开始 |
| `propagator-plugins` | 传播插件 | `crates/gaeactor-propagation/src/plugin.rs`<br>`crates/gaeactor-propagation/src/fire_spread.rs` | 占位完成（Phase 2） | 只保留了后续插件扩展位 |
| `sensorcluster` | 感知聚合核心 | `crates/gaeactor-sensing` | 占位完成（Phase 2） | 当前只有 observation/plugin/optical 骨架 |
| `sensorcluster-plugins` | 感知插件 | `crates/gaeactor-sensing/src/plugin.rs`<br>`crates/gaeactor-sensing/src/optical.rs` | 占位完成（Phase 2） | 还没开始迁旧感知族算法 |
| `commcluster` | 通信 cluster 核心 | `crates/gaeactor-transmit` | 部分完成 | 传输边界有了，但旧协议栈/路由/编码逻辑未迁 |
| `commcluster-plugins` | 通信协议/编解码插件 | `crates/gaeactor-transmit` | 未开始 / 暂不纳入 | 当前无 1:1 插件路径 |
| `freqdist` | 频率分布核心 | `crates/gaeactor-field`<br>`crates/gaeactor-propagation` | 占位完成（Phase 2） | 只有预留，不算正式迁移 |
| `freqdist-plugins` | 频率分布插件 | `crates/gaeactor-propagation` | 未开始 / 暂不纳入 | 当前没有具体插件实现 |
| `gaingraph` | 增益图核心 | `crates/gaeactor-field`<br>`crates/gaeactor-sensing` | 占位完成（Phase 2） | 只有未来承接位置 |
| `gaingraph-plugins` | 增益图插件 | `crates/gaeactor-sensing` | 未开始 / 暂不纳入 | 尚无对应插件目录 |
| `heightevent` | 高度事件核心 | `crates/gaeactor-field`<br>`crates/gaeactor-propagation` | 占位完成（Phase 2） | 当前没有正式算法迁移 |
| `heightevent-plugins` | 高度事件插件 | `crates/gaeactor-propagation` | 未开始 / 暂不纳入 | 尚无 1:1 插件落点 |
| `RCS` | 雷达散射截面核心 | `crates/gaeactor-sensing` | 占位完成（Phase 2） | 目前没有对应求解实现 |
| `RCS-plugins` | RCS 插件 | `crates/gaeactor-sensing` | 未开始 / 暂不纳入 | 仅保留未来承接空间 |
| `radionoise` | 无线噪声/噪声服务 | `crates/gaeactor-sensing`<br>`crates/gaeactor-propagation` | 未开始 / 暂不纳入 | 当前没有迁移 |
| `gaeactor-environment-service` | 环境服务总入口 | `crates/gaeactor-field`<br>`crates/gaeactor-propagation`<br>`crates/gaeactor-sensing` | 占位完成（Phase 2） | 结构已预留，服务本体未迁 |
| `CommPhysicsLayerService` | 通信物理层服务 | `crates/gaeactor-field`<br>`crates/gaeactor-propagation` | 未开始 / 暂不纳入 | 当前无服务层迁移 |
| `CommPhysicsLayerGraphService` | 通信物理图服务 | `crates/gaeactor-field` | 未开始 / 暂不纳入 | 当前无图服务迁移 |
| `demservice-standalone` | 地形/DEM 服务 | `crates/gaeactor-field` | 未开始 / 暂不纳入 | terrain/DEM 还没开工 |
| `Filters` | 滤波工具 | `crates/gaeactor-sensing` | 未开始 / 暂不纳入 | 还没吸收进 V2 |

## 6. cluster 服务可执行项目

| 旧子项目 | 旧职责判断 | V2 当前对应路径 | 状态 | 说明 |
| --- | --- | --- | --- | --- |
| `CommClusterService` | 通信 cluster 服务进程 | `crates/gaeactor-app`<br>`crates/gaeactor-transmit` | 未开始 / 暂不纳入 | 当前没有独立 Rust 服务进程 |
| `SensorClusterService` | 感知 cluster 服务进程 | `crates/gaeactor-app`<br>`crates/gaeactor-sensing` | 未开始 / 暂不纳入 | 当前没有独立 Rust 服务进程 |
| `CognitiveClusterService` | 认知 cluster 服务进程 | 无 | 未开始 / 暂不纳入 | 当前没有对应 crate |
| `DoctrineClusterService` | doctrine/规则 cluster 服务 | 无 | 未开始 / 暂不纳入 | 当前没有对应 crate |
| `cognitivecluster` | 认知核心 | 无 | 未开始 / 暂不纳入 | 如果未来要迁，建议单独建认知 crate，不建议塞进现有 sensing crate |
| `cognitivecluster-plugins` | 认知插件族 | 无 | 未开始 / 暂不纳入 | 当前没有对应插件系统 |

## 7. hub manager / monitor / viewer / 运维工具

| 旧子项目 | 旧职责判断 | V2 当前对应路径 | 状态 | 说明 |
| --- | --- | --- | --- | --- |
| `gaeactor-hub-manager` | hub 管理服务 | `crates/gaeactor-app` | 未开始 / 暂不纳入 | 当前主目标是引擎重构，不是管理面重构 |
| `gaeactor-hub-managerd` | hub manager 守护进程 | 无 | 未开始 / 暂不纳入 | 未迁 |
| `gaeactor-process-monitor` | 过程监控 | 无 | 未开始 / 暂不纳入 | 未迁 |
| `gaeactor-process-viewer` | Qt 过程查看器 | 无 | 未开始 / 暂不纳入 | GUI 工具未迁 |
| `gaeactor-process-viewer-console` | 控制台查看器 | 无 | 未开始 / 暂不纳入 | 未迁 |
| `gaeactor-system-monitor` | 系统监控 | 无 | 未开始 / 暂不纳入 | 未迁 |

## 8. 其他基础/资源/沙箱目录

| 旧子项目 | 旧职责判断 | V2 当前对应路径 | 状态 | 说明 |
| --- | --- | --- | --- | --- |
| `arch` | 架构/平台相关辅助目录 | 无 | 未开始 / 暂不纳入 | 当前没有单独承接 |
| `Deprecated` | 历史废弃目录 | 无 | 未开始 / 暂不纳入 | 不建议迁 |
| `matlab` | MATLAB 相关资源 | 无 | 未开始 / 暂不纳入 | 不在当前 Rust 主线范围内 |
| `resources` | 图标/样式/资源 | 无 | 未开始 / 暂不纳入 | 目前 V2 还没有对应 GUI 资源层 |
| `dynielraw` | 沙箱/模型试验入口 | 无 | 未开始 / 暂不纳入 | 暂未迁 |
| `dynielx` | 变体入口 | 无 | 未开始 / 暂不纳入 | 暂未迁 |
| `dyniely` | 变体入口 | 无 | 未开始 / 暂不纳入 | 暂未迁 |

## 9. 测试 / demo / 样例工程

这些目录当前没有做 1:1 Rust 工程迁移，测试能力被拆散到各 crate 自带测试中。

主要对应路径：

- `crates/gaeactor-runtime/src/tests.rs`
- `crates/gaeactor-compat-java/src/dto/tests.rs`
- `crates/gaeactor-compat-java/src/adapters/tests.rs`
- `crates/gaeactor-core/src/tests.rs`
- `crates/gaeactor-transmit/src/tests.rs`
- `crates/gaeactor-replay/src/tests.rs`
- `crates/gaeactor-scene/src/tests.rs`
- `crates/gaeactor-field/src/tests.rs`
- `crates/gaeactor-propagation/src/tests.rs`
- `crates/gaeactor-sensing/src/tests.rs`
- `crates/gaeactor-dynamics/src/tests.rs`
- `crates/gaeactor-dynamics/src/plugins/dynamics/*/motion.rs` 内联测试

| 旧子项目 | V2 当前对应路径 | 状态 | 说明 |
| --- | --- | --- | --- |
| `test-agentdata-validator` | `crates/gaeactor-compat-java/src/dto/tests.rs`<br>`crates/gaeactor-compat-java/src/adapters/tests.rs` | 部分完成 | 已转成 crate 内单测 |
| `test-BehaviorTree` | 无 | 未开始 / 暂不纳入 | 旧行为树测试尚未迁 |
| `test-common` | `crates/*/src/tests.rs` | 部分完成 | 公共测试被拆散 |
| `test-demservice-standalone` | 无 | 未开始 / 暂不纳入 | 对应功能未迁 |
| `test-filters` | 无 | 未开始 / 暂不纳入 | 对应功能未迁 |
| `test-freqdist` | `crates/gaeactor-field/src/tests.rs`<br>`crates/gaeactor-propagation/src/tests.rs` | 占位完成（Phase 2） | 只有占位测试 |
| `test-gaeacomm` | `crates/gaeactor-transmit/src/tests.rs` | 部分完成 | 只覆盖 V2 transmit 主链 |
| `test-gaingraph` | 无 | 未开始 / 暂不纳入 | 未迁 |
| `test-heightevent` | 无 | 未开始 / 暂不纳入 | 未迁 |
| `test-instagent-linear` | `crates/gaeactor-dynamics/src/tests.rs` | 部分完成 | 已转为动力学 host / motion 单测 |
| `test-instagent-purepursuit` | `crates/gaeactor-dynamics/src/tests.rs` | 部分完成 | 已有部分 planner/motion 测试 |
| `test-instagent1` | `crates/gaeactor-runtime/src/tests.rs` | 部分完成 | 运行时主链已测，但不是原测试集直搬 |
| `test-instagent2` | `crates/gaeactor-runtime/src/tests.rs` | 部分完成 | 同上 |
| `test-instagent3` | `crates/gaeactor-runtime/src/tests.rs` | 部分完成 | 同上 |
| `test-pathplanners` | `crates/gaeactor-dynamics/src/tests.rs` | 部分完成 | planner 类别保留，覆盖仍有限 |
| `test-propagator` | `crates/gaeactor-propagation/src/tests.rs` | 占位完成（Phase 2） | 目前只是 crate 占位验证 |
| `test-pybind11` | 无 | 未开始 / 暂不纳入 | 不在当前 Rust 主线 |
| `test-rcs` | `crates/gaeactor-sensing/src/tests.rs` | 占位完成（Phase 2） | 只有占位，不是 RCS 真测试 |
| `test-screen-projection` | 无 | 未开始 / 暂不纳入 | 未迁 |
| `VehicleTestbench` | `crates/gaeactor-dynamics/src/tests.rs` | 部分完成 | 仅以动力学单测方式吸收了少量价值 |

## 10. 还没补完的旧主链缺口

虽然 `dyniel` 主链已经基本迁起来了，但这组 Phase 1-A 缺口里目前还保留的明确问题已经收敛到很小范围：

- `/ExperimentData`、`/updateScriptContent`、`/setScriptDebugMode`、`/getScriptContent` 已经补齐到 Rust 兼容层
- `/PoiCmdRSA` 当前只是兼容了明文 JSON / base64-JSON 载荷，还没有恢复旧版真实 RSA 私钥解密语义

## 11. 建议如何看当前完成度

- 如果按“**第一阶段目标：重构 Gaeactor / DynaModex 主链，保证 Java 后端和前端能接**”来评估，主链已经进入 **可用但仍需补边角** 的状态。
- 如果按“**dyniel 全目录逐项目 1:1 全量迁移**”来评估，现在还远远没有完成，因为环境族、cluster 服务族、监控 GUI 族、沙箱/demo/test 工程基本都还没迁。
- 也就是说，当前最准确的结论不是“全部完成”或“刚开始”，而是：
  **主引擎链路重构已基本成型，环境/服务/工具生态仍大面积待迁。**
