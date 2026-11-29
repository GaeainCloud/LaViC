# PX4 CTBR Crash Status: Non-Gaeactor Changes

本文只整理坠毁状态接入中非 Gaeactor 引擎侧的改动。Gaeactor 侧的 reserved 位写入、px4ctbr 动力学坠毁判定、最终退出帧补发等实现不在本文范围内。

## Scope

不包含：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/**`
- `GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_px4_ctbr/**`
- `CppSharedArtifacts/gaeactor-utils/transformdata_define.h`
- 任何 proto 字段新增或后端 HTTP/SSE 状态接口

包含：

- LaViC 前端 websocket 位置帧解析
- Vuex 位置数据里的坠毁标志传播
- Cesium 标牌、左侧基本信息、详情弹窗里的坠毁显示
- 前端解析容错和验证方式

## Field Contract

不修改 proto，继续复用 `AgentPositionInfo.proto` 里已有字段：

- 字段：`entityinfo.PARAMSensorProperty`
- 前端兼容别名：`PARAM_sensor_property`、`PARAMSensorProperty`、`sensorProperty`、`sensorPropertyBits`、`entityinfo.PARAMSensorProperty`
- reserved 位提取方式：

```js
const reserved = (Math.trunc(sensorProperty) >>> 12) & 0x07;
```

当前约定：

- `reserved === 5` 表示坠毁
- 前端派生字段：
  - `PARAM_reserved_status`
  - `sensorPropertyBits`
  - `isCrashed`
  - `runtimeStatus`，显示为 `坠毁` 或 `正常`

解析时兼容 `number`、`bigint`、十进制/十六进制字符串，以及 protobuf Long-like 对象 `{ low, high }` 或带 `toNumber()` 的对象。

## Frontend Data Flow

1. `LaViC3DWEB/src/assets/js/workers/handleAgentPosWorker.js`
   - 在 worker 内解析 `PARAMSensorProperty`。
   - 提取 reserved 位并写入 `PARAM_reserved_status`、`sensorPropertyBits`。
   - 当 reserved 为 5 时写入 `isCrashed: true`。

2. `LaViC3DWEB/src/views/socketRequest.vue`
   - 对位置帧再次做容错解析，避免不同来源字段名不一致导致丢状态。
   - 坠毁帧会绕过普通位置节流，保证最终状态帧能进入 `SET_allAgentPosition`。
   - 更新运行态标牌文本，增加：
     - 状态
     - 航向
     - 俯仰
     - 滚转
     - MSL / AGL
     - 速度
   - 移动已有实体时同步刷新 `sensorPropertyBits` 和 `isCrashed`。

3. `LaViC3DWEB/src/components/situation/LeftPanel.vue`
   - 基本信息增加状态、航向、俯仰、滚转。
   - 选中实例后立即从已有位置缓存刷新一次，避免面板只停留在初始值。
   - `isCrashed` 优先级高于旧的 `runtimeStatus` 文本，避免已坠毁仍显示“正常”。
   - 坠毁状态使用红色显示。

4. `LaViC3DWEB/src/components/cesiumVue/agentDetailsDialog.vue`
   - 基本信息和状态信息都显示状态、俯仰、航向、滚转。
   - watch 全量位置数据时同步更新 `isCrashed` 和 `runtimeStatus`。
   - 弹窗显示时同样让 `isCrashed` 优先于旧状态文本。

5. `LaViC3DWEB/src/assets/js/cesiumCreateAgent.js`
   - 初始简洁标牌补齐航向、俯仰、滚转占位。

## Backend / Protocol Notes

当前方案没有新增后端接口，也没有依赖 HTTP POST、SSE 或新 websocket 消息类型。

之前讨论过的状态 POST/SSE 方案已放弃，原因是：

- 改动面比复用现有位置帧大。
- 需要维护额外状态缓存和前端订阅生命周期。
- 很容易和回放、实时 websocket 位置流出现顺序不一致。

最终方案保持单一数据源：位置帧里的 `sensorProperty`。

## Verification Checklist

用重新部署后的引擎重跑 px4ctbr 想定后检查：

1. `.gdt` 或 websocket 位置帧中，坠毁帧的 `PARAMSensorProperty` 不再是 0。
2. 提取 `(PARAMSensorProperty >>> 12) & 0x07` 后应为 `5`。
3. 前端 `store.getters.getAllAgentPosition` 中对应实体应出现：
   - `sensorPropertyBits: 5`
   - `isCrashed: true`
4. 左侧基本信息应显示 `状态：坠毁`。
5. 详情弹窗应显示 `状态：坠毁`。
6. Cesium 标牌应显示 `状态：坠毁`。

注意：已经在修复前启动的旧想定进程不会自动带上新引擎输出，需要重新运行同一想定或重启该想定来验证。

