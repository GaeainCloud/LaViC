# gaeactor 子项目重构状态对照

更新日期：2026-04-27

## 1. 范围说明

这里的 `gaeactor` 指旧工程 [GaeactorEngine](/E:/LaViC-Mono/GaeactorEngine) 这一侧的主链，而不是仅指其中单独的 [gaeactor](/E:/LaViC-Mono/GaeactorEngine/gaeactor) 目录。

判断标准与 `dyniel` 台账保持一致：

- 已完成（Phase 1）：V2 中已经有明确 Rust 路径，且不是空壳
- 部分完成：主边界已迁，但旧语义尚未全量复刻
- 占位完成（Phase 2）：只建好了结构边界，后续再补实现
- 未开始 / 暂不纳入：当前没有做 1:1 Rust 迁移

## 2. 总体判断

- `GaeactorEngine` 的 **主引擎链路** 已经被拆入 `gaeactor-app / compat-java / runtime / core / transmit / replay / event / scene / eval / dynamics / model-sdk`。
- 旧 `gaeactor` 工程里最重要的价值，并不是保留 Qt/CMake 目录布局，而是保留：
  - 引擎宿主
  - transmit / event / record / review 主链
  - 环境、交互、agent core 的运行时编排
  - 与后端/前端的接入边界
- 当前 V2 已经把这条主链基本搭起来，但 **展示工具、Viewer、Qt 工具、Benchmark、Presentation Test、机场样例工程** 仍未迁移。

## 3. 旧主工程构建链

从 [GaeactorEngine/CMakeLists.txt](/E:/LaViC-Mono/GaeactorEngine/CMakeLists.txt:1) 看，旧工程主链主要由这些子项目组成：

- `gaeactor`
- `gaeactor-engine`
- `gaeactor-transmit`
- `gaeactor-event-engine`
- `gaeactor-record`
- `gaeactor-comm`
- `gaeactor-environment`
- `gaeactor-environment-ex`
- `gaeactor-agent-cores`
- `gaeactor-agent-sensors`
- `gaeactor-interactions`
- `gaeactor-auditions`

这也是当前判断“重构完成度”的核心范围。

## 4. 主链项目对照

| 旧子项目 | 旧职责判断 | V2 当前对应路径 | 状态 | 说明 |
| --- | --- | --- | --- | --- |
| `gaeactor` | 主宿主、transmit manager、引擎总装入口 | `crates/gaeactor-app`<br>`crates/gaeactor-runtime`<br>`crates/gaeactor-transmit` | 已完成（Phase 1） | 旧 `main + transmit manager` 角色已被 Rust 宿主替代 |
| `gaeactor-engine` | 对外 engine 接口层 / SDK 型共享库 | `crates/gaeactor-app`<br>`crates/gaeactor-runtime`<br>`crates/gaeactor-compat-java` | 部分完成 | 运行能力已迁，但没有保留一个同名 Rust SDK crate |
| `gaeactor-transmit` | 传输边界、waitset、demservice 粘合层 | `crates/gaeactor-transmit` | 部分完成 | 总线、channel、envelope、adapter 已完成；旧低层通讯细节未全量复刻 |
| `gaeactor-event-engine` | 事件引擎与事件处理接口 | `crates/gaeactor-event`<br>`crates/gaeactor-runtime` | 部分完成 | typed event batch 已落地，但旧 processor 风格没有 1:1 复刻 |
| `gaeactor-record` | 录制、压缩、记录回放入口 | `crates/gaeactor-replay`<br>`crates/gaeactor-runtime`<br>`crates/gaeactor-compat-java` | 部分完成 | record/review 主链已接通；旧独立程序布局未迁 |
| `gaeactor-comm` | 通讯基础设施 | `crates/gaeactor-transmit` | 部分完成 | V2 已有统一 transmit 边界，但旧异步通信栈不是逐文件迁移 |
| `gaeactor-environment` | 环境处理核心 | `crates/gaeactor-field`<br>`crates/gaeactor-propagation`<br>`crates/gaeactor-sensing` | 占位完成（Phase 2） | 当前只是为后续环境层保留结构 |
| `gaeactor-environment-ex` | 环境扩展层 | `crates/gaeactor-field`<br>`crates/gaeactor-propagation`<br>`crates/gaeactor-sensing` | 占位完成（Phase 2） | 与环境核心一起推迟到 phase 2 |
| `gaeactor-agent-cores` | agent core 处理器 | `crates/gaeactor-runtime`<br>`crates/gaeactor-dynamics`<br>`crates/gaeactor-model-sdk` | 部分完成 | 运行时实体编排和插件宿主已迁入 Rust |
| `gaeactor-agent-sensors` | agent sensor 处理器 | `crates/gaeactor-sensing`<br>`crates/gaeactor-runtime` | 部分完成 | 查询/投影链可用，但正式 sensor 求解层仍待实现 |
| `gaeactor-interactions` | 交互层 | `crates/gaeactor-runtime`<br>`crates/gaeactor-core` | 部分完成 | 旧交互 processor 被 runtime 控制/事件链吸收 |
| `gaeactor-auditions` | 审核/评审/评估链 | `crates/gaeactor-replay`<br>`crates/gaeactor-eval`<br>`crates/gaeactor-runtime` | 部分完成 | review/evaluation 主链已经接通 |

## 5. 展示、Viewer、工具与样例工程

| 旧子项目 | 旧职责判断 | V2 当前对应路径 | 状态 | 说明 |
| --- | --- | --- | --- | --- |
| `gaeactor-display` | Qt/QML 桌面展示前端 | 无 | 未开始 / 暂不纳入 | V2 当前目标是引擎，不是桌面展示端 |
| `gaeactor-viewer` | Viewer 工具 | 无 | 未开始 / 暂不纳入 | 没有对应 Rust GUI 工程 |
| `gaeactor-tools` | Qt 工具集 | 无 | 未开始 / 暂不纳入 | 未迁 |
| `gaeactor-benchmark` | benchmark 工具 | 无 | 未开始 / 暂不纳入 | 未迁 |
| `TierAirlineAirPortSimulation` | 机场场景样例程序 | `crates/gaeactor-scene` | 未开始 / 暂不纳入 | 场景 schema 有了，但样例程序未迁 |
| `gaeactor-presentation-test*` | 展示测试工程 | 无 | 未开始 / 暂不纳入 | 当前没有对应 Rust 展示测试 |

## 6. 测试与辅助工程

| 旧子项目 | V2 当前对应路径 | 状态 | 说明 |
| --- | --- | --- | --- |
| `gaeactor-test` | `crates/*/src/tests.rs` | 部分完成 | 测试已分散进各 crate |
| `gaeactor-comm-test` | `crates/gaeactor-transmit/src/tests.rs` | 部分完成 | transmit 主链已被 crate 测试覆盖 |

## 7. 构建元数据与资源目录

| 旧目录 | V2 当前对应路径 | 状态 | 说明 |
| --- | --- | --- | --- |
| `cmake` | 无 | 未开始 / 暂不纳入 | V2 走 Cargo workspace，不再复刻旧 CMake SDK 结构 |
| `cmake_` | 无 | 未开始 / 暂不纳入 | 同上 |
| `projects` | 无 | 未开始 / 暂不纳入 | 旧 `.pri`/SDK 拼装方式被 Cargo 替代 |
| `res` | 无 | 未开始 / 暂不纳入 | 资源层未迁 |

## 8. 对应关系小结

如果只看旧 `gaeactor` 主链，当前最主要的映射是：

- `gaeactor` -> `crates/gaeactor-app` + `crates/gaeactor-runtime` + `crates/gaeactor-transmit`
- `gaeactor-engine` -> `crates/gaeactor-runtime` + `crates/gaeactor-compat-java`
- `gaeactor-transmit` -> `crates/gaeactor-transmit`
- `gaeactor-event-engine` -> `crates/gaeactor-event`
- `gaeactor-record` -> `crates/gaeactor-replay`
- `gaeactor-auditions` -> `crates/gaeactor-eval` + `crates/gaeactor-replay`
- `gaeactor-environment*` -> `crates/gaeactor-field` + `crates/gaeactor-propagation` + `crates/gaeactor-sensing`

## 9. 当前最准确的完成度结论

- 如果按“**旧 gaeactor 主链是否已经在 Rust 中重建**”来评估：已经进入 **主链基本成型** 状态。
- 如果按“**旧 GaeactorEngine 全目录是否都迁了**”来评估：还没有，因为 GUI、viewer、presentation test、benchmark、样例工程基本都还没迁。
- 所以当前更准确的说法是：
  **`gaeactor` 主引擎链路已基本迁入 V2，外围展示与工具生态尚未迁移。**
