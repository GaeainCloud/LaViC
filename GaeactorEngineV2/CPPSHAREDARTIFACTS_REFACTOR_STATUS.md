# CppSharedArtifacts 重构状态对照

更新日期：2026-04-27

## 1. 范围说明

这里对应的旧工程是 [CppSharedArtifacts](/E:/LaViC-Mono/CppSharedArtifacts)。

它并不是独立引擎，而是 `GaeactorEngine`、`GaeactorEngineDynaModex` 等旧 C++ 工程共享的一层公共 SDK / 工具库 / 展示库。  
从 [CppSharedArtifacts/CMakeLists.txt](/E:/LaViC-Mono/CppSharedArtifacts/CMakeLists.txt:1) 看，旧主构建链主要包含：

- `crashservice`
- `loggingservice`
- `triangle`
- `gaeactor-utils`
- `gaeactor-utils-location`
- `gaeactor-presentation`

## 2. 总体判断

- `CppSharedArtifacts` 的一部分价值已经被 **Rust 标准库、crate 内 support 模块、typed model、tracing/logging、scene/sensing helper** 吸收。
- 但它不是一个被完整迁成“单独 Rust workspace”的项目，更多是 **功能被分散吸收**。
- 因此这里的状态判断不能用“是否有同名 crate”来衡量，而要看“旧公共能力是否已经在 V2 中找到稳定承接面”。

## 3. 公共库主链对照

| 旧子项目 | 旧职责判断 | V2 当前对应路径 | 状态 | 说明 |
| --- | --- | --- | --- | --- |
| `gaeactor-utils` | 通用工具、时间、线程、文件、网络/HTTP 辅助、底层公共算法 | `crates/gaeactor-runtime/src/support.rs`<br>`crates/gaeactor-runtime/src/scene_config.rs`<br>`crates/gaeactor-compat-java/*`<br>`crates/gaeactor-dynamics/src/common.rs` | 部分完成 | 能力被分散吸收，没有独立 utility crate |
| `gaeactor-utils-location` | 坐标/位置辅助 | `crates/gaeactor-scene`<br>`crates/gaeactor-runtime/src/commands.rs`（感知坐标构建）<br>`crates/gaeactor-sensing` | 部分完成 | 位置与坐标辅助已有承接，但地理工具全集未迁 |
| `loggingservice` | 旧全局日志服务 | `crates/gaeactor-app/src/tracing_support.rs` | 部分完成 | 运行日志已迁到 Rust tracing 方案，但没有保留同名日志库 |
| `crashservice` | 崩溃服务 / crash helper | 无 | 未开始 / 暂不纳入 | 当前 V2 没有对应 crash crate |
| `triangle` | 几何/三角化第三方模块 | 无 | 未开始 / 暂不纳入 | 当前 V2 没有直接承接 |
| `gaeactor-presentation` | 2D/3D 呈现公共库 | 无 | 未开始 / 暂不纳入 | V2 当前未重构展示端 |

## 4. 展示与测试工程

| 旧子项目 | V2 当前对应路径 | 状态 | 说明 |
| --- | --- | --- | --- |
| `gaeactor-presentation-test8` | 无 | 未开始 / 暂不纳入 | 旧展示测试未迁 |
| `gaeactor-presentation-test9` | 无 | 未开始 / 暂不纳入 | 旧展示测试未迁 |

## 5. 构建与资源目录

| 旧目录 | V2 当前对应路径 | 状态 | 说明 |
| --- | --- | --- | --- |
| `cmake` | 无 | 未开始 / 暂不纳入 | 旧 SDK CMake 模式不再保留 |
| `cmake_` | 无 | 未开始 / 暂不纳入 | 同上 |
| `projects` | 无 | 未开始 / 暂不纳入 | `.pri` 拼装方式被 Cargo 取代 |
| `res` | 无 | 未开始 / 暂不纳入 | 当前无展示端资源迁移 |

## 6. 旧引用关系与当前吸收情况

从旧工程引用上看：

- [GaeactorEngine/CMakeLists.txt](/E:/LaViC-Mono/GaeactorEngine/CMakeLists.txt:1) 中，`gaeactor-comm` 依赖 `gaeactor-utils` 和 `gaeactor-utils-location`
- [GaeactorEngine/cmake/sdk_gaeactor_utils.cmake](/E:/LaViC-Mono/GaeactorEngine/cmake/sdk_gaeactor_utils.cmake:1) 与同类 `sdk_*` 文件，说明 `CppSharedArtifacts` 是旧工程的共享 SDK 层
- `GaeactorEngine`、`GaeactorEngineDynaModex` 大量 `.pro/.cmake` 都直接依赖：
  - `gaeactor-utils`
  - `gaeactor-utils-location`
  - `loggingservice`
  - `crashservice`
  - `gaeactor-presentation`
  - `triangle`

在 V2 里，这些能力目前的吸收方式是：

- `gaeactor-utils`：
  被 `runtime / compat-java / dynamics` 内的 support / helper / adapter 逻辑吸收
- `gaeactor-utils-location`：
  被 `scene / sensing / runtime` 的坐标与观测辅助吸收
- `loggingservice`：
  被 `gaeactor-app` 的 tracing 初始化吸收
- `gaeactor-presentation`：
  暂未吸收，因为 V2 当前不做桌面展示端重构
- `crashservice`、`triangle`：
  目前还没有迁移目标

## 7. 当前最准确的完成度结论

- 如果按“**CppSharedArtifacts 的公共运行时能力有没有被 V2 吸收**”来评估：已经 **部分吸收**。
- 如果按“**CppSharedArtifacts 是否被重构成一个完整 Rust 对应工程**”来评估：**没有**。
- 更准确的说法是：
  **`CppSharedArtifacts` 中与引擎运行直接相关的公共能力，已经被 V2 分散吸收一部分；展示、崩溃、三角化等公共模块仍未迁移。**
