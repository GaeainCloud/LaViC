# PX4 CTBR 控制轴问题交接文档

本文是给后续接手者的定位交接，不代表当前实现已经正确。用户当前反馈是：在旋翼模式下，输入 `pitch_rate` 后控制效果仍然像 roll 在变化，前面多次修改后问题仍未解决。

## 用户期望

- `pitch_rate` 只能改变机体 pitch，不能改变 roll。
- `roll_rate` 只能改变机体 roll，不能改变 pitch。
- 旋翼推力模型：
  - 默认推力沿机体系垂直方向。
  - pitch 为正时机头上抬，旋翼推力产生向后的水平分量。
  - 旋翼不应引入固定翼升力系数。
- 固定翼推力模型：
  - 默认推力沿机体水平前向。
  - pitch 为正时机头上抬，配合升力模型产生爬升。
  - pitch 为负时不应仍然持续增高，尤其初始状态下应有下沉趋势。
- 不要通过随意交换前端显示轴或后端物理轴来掩盖问题。

## 当前未解决现象

用户在前端实际操作后仍反馈“控制还是没变”。这说明仅改前端显示矩阵或动作参数组装还没有闭环验证成功。后续应优先确认“浏览器实际发出的 `PoiCmd` 请求体”和“gaeactor 实际收到的 action vars”，不要继续凭代码推断。

## 关键链路

### 1. 前端输入和动作发送

相关文件：

- `LaViC3DWEB/src/components/CommonConfig.vue`
- `LaViC3DWEB/src/utils/cesium.js`
- 当前新增尝试：`LaViC3DWEB/src/utils/actionCommand.js`

当前动作输入框在 `CommonConfig.vue` 中渲染，之前存在两个明确风险：

```vue
@change="handleSelectInput(varItem.varName, $event.target.value)"
```

这里使用的是 `varName`，对 PX4 CTBR 来说通常是中文名，例如“俯仰角速度 rad/s”。后端动作脚本需要的是 `varKeyword`，例如 `pitch_rate`。

另一个问题在 `agentIdAdd()` 的 Action 分支中，旧逻辑直接从默认值组装请求：

```js
for (const iterator of ResData.value.action) {
  for (const vardef of iterator.vardefs) {
    let obj = {};
    obj[vardef.varKeyword] = vardef.varDefault[0];
    axnVars.push(JSON.stringify(obj));
  }
}
```

这会导致用户输入框修改的 `pitch_rate` 没有进入 `PoiCmd` 请求体。

我做过的前端尝试：

- 输入框改为用 `varKeyword || varName` 记录。
- 新增 `buildActionVars(action, inputValues)`，用输入值覆盖默认值。
- Action 分支只取当前选中的 `action`，不再遍历所有 action。

需要 Claude 重点复核：这条分支是否真的是当前页面操作触发的分支，即 `SelectName.name == "Action"` 是否可靠。如果当前 UI 路径没有进入这个分支，那么上述改动不会影响实际控制。

### 2. 前端调用接口

`LaViC3DWEB/src/utils/cesium.js`：

```js
export function PoiCmd(data) {
  return axios({
    url: '/lavic-core/PoiCmd',
    method: 'post',
    data: data
  })
}
```

本地配置 `LaViC3DWEB/public/js/config/index.local.js` 中：

```js
window.BaseUrl = 'http://127.0.0.1:7980/api/v1';
window.requestType = 'unified';
```

因此前端最终会走 `http://127.0.0.1:7980/api/v1/lavic-core/PoiCmd`。

### 3. Java 转发

相关文件：

- `LaViCServiceRemix/lavic_core/src/main/java/com/gaea/controller/doe/GaeactorController.java`
- `LaViCServiceRemix/lavic_core/src/main/java/com/gaea/service/doe/impl/GaeactorServiceImpl.java`
- `LaViCServiceRemix/lavic_common/src/main/java/com/gaea/doe/gaeactor/PoiCmdDto.java`

`GaeactorServiceImpl.poiCmd()` 会打印 JSON 并转发到 gaeactor：

```java
String json = gson.toJson(poiCmdDto);
System.out.println(json);
ContainerPort connect = getPort(poiCmdDto.getRecordSig(), "gaeactor_hub_http_port");
String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/PoiCmd";
return getResponseResult(json, url,"POST");
```

后续应直接查看 Java 服务输出，确认 `PoiCmdDto.parameters[0].axnVars` 是否包含：

```text
{"roll_rate":"0.0"}
{"pitch_rate":"0.08"}
```

如果 Java 打印出的 JSON 仍然没有用户输入值，问题还在前端动作发送链路。

### 4. Agent 动作脚本

相关文件：

- `GaeactorEngineDynaModex/Agents/PX4CTBRTest/PX4CTBRTest.json`
- `GaeactorEngineDynaModex/Agents/PX4CTBRFixedWingTest/PX4CTBRFixedWingTest.json`
- `LaViCDeploy/scripts/dev/seed-px4-ctbr-scenario.sh`
- `LaViCDeploy/scripts/dev/seed-px4-ctbr-fixed-wing-scenario.sh`

当前期望的手动控制脚本顺序是：

```js
dyn_set_mode(Agent, "PX4CTBR", 60, Numbers([thrust, roll_rate, pitch_rate, yaw_rate]), true);
```

需要注意：数据库中的想定/动作可能仍是旧数据。如果只改了仓库里的 JSON 或 seed 脚本，但没有重新 seed 或重新加载运行样式，页面里实际执行的 action 可能仍然是数据库旧版本。

### 5. C++ 动力学插件输入解析

相关文件：

- `GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_px4_ctbr/iagnt_dynamics_px4_ctbr.cpp`
- `GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_px4_ctbr/Px4CtbrSixDofModel.cpp`

当前 `parseInput()` 对数组输入的解释是：

```cpp
params[0] -> thrust_norm
params[1] -> roll_rate_radps
params[2] -> pitch_rate_radps
params[3] -> yaw_rate_radps
```

对象输入也是同名映射：

```cpp
rollRate / roll_rate / roll -> roll_rate_radps
pitchRate / pitch_rate / pitch -> pitch_rate_radps
```

当前姿态积分是：

```cpp
roll += input.roll_rate_radps * kRadToDeg * dt_s;
pitch += input.pitch_rate_radps * kRadToDeg * dt_s;
yaw = normalize360(yaw + input.yaw_rate_radps * kRadToDeg * dt_s);
```

当前输出映射没有交换：

```cpp
roll = internal_roll;
pitch = internal_pitch;
```

所以不要再在这里盲目交换 roll/pitch。只有在 live `PoiCmd` payload 和插件收到的 `current_input_` 都确认正确、但输出仍错误时，才回到 C++ 模型继续查。

### 6. 前端姿态显示

相关文件：

- `LaViC3DWEB/src/components/CommonConfig.vue`
- `LaViC3DWEB/src/views/socketRequest.vue`
- 当前新增尝试：`LaViC3DWEB/src/utils/cesiumAttitude.js`

曾发现 `CommonConfig.vue` 有明确显示 bug：

```js
let roll = posItem.PARAM_pitch;
```

后来尝试统一为：

```js
entity.modelMatrix = buildAgentModelMatrix(Cesium, newPosition, posItem);
```

`buildAgentModelMatrix()` 当前逻辑是：

```js
combinedRot = dynamicRot * baseRot
```

其中动态姿态来自：

```js
yawDeg: posItem.PARAM_yaw
pitchDeg: posItem.PARAM_pitch
rollDeg: posItem.PARAM_roll
```

这只能修显示，不会改变控制请求。如果用户说“控制没变”，优先看 `PoiCmd` 请求，而不是继续改显示矩阵。

## 已做验证

前端单测：

```bash
cd LaViC3DWEB
npm run test -- src/utils/actionCommand.test.js src/utils/cesiumAttitude.test.js --run
```

测试覆盖：

- `pitch_rate=0.08` 应组装为 `{"pitch_rate":"0.08"}`。
- `roll_rate` 不应被 `pitch_rate` 覆盖。
- Cesium 姿态矩阵中 pitch-only 反算仍是 pitch，roll-only 反算仍是 roll。

构建：

```bash
cd LaViC3DWEB
npm run build
```

构建通过，只有既有的字体、sql.js、worker、chunk size warning。

仓库检查：

```bash
./LaViCDeploy/scripts/dev/finish-check.sh --scope changed
```

检查通过，但当前工作区仍有大量已有 tracked/staged 变更。

## 当前运行进程和端口

本地曾观察到：

- Vite dev server: `0.0.0.0:5173`
- Java services:
  - gateway: `7980`
  - user: `7981`
  - core: `7982`
- gaeactor:
  - hub HTTP: `19088`
  - manager/review: `19089`
  - websocket/control ports around `31769`, `31770`, `31771`

Vite 5173 曾通过 `curl` 确认能看到新的 `buildActionVars` 和 `buildAgentModelMatrix` 代码。但浏览器本身可能仍需要强刷，或实际页面路径可能不是这条组件分支。

## 建议 Claude 的优先排查顺序

1. 打开浏览器 DevTools Network，实际操作一次 `pitch_rate=0.08`，抓 `/PoiCmd` 请求体。
   - 如果请求体没有 `{"pitch_rate":"0.08"}`，继续修 `CommonConfig.vue` 的动作选择和输入收集逻辑。
   - 如果请求体里 `roll_rate` 和 `pitch_rate` 顺序/值正确，前端输入发送链路基本排除。

2. 看 `lavic_core` Java 控制台输出，`GaeactorServiceImpl.poiCmd()` 会 `System.out.println(json)`。
   - 如果 Java 打印 JSON 和浏览器请求不一致，查 axios/interceptor 或 unified path。
   - 如果 Java 打印正确，继续查 gaeactor hub `/PoiCmd` 接收和执行。

3. 确认当前运行想定/动作来自最新 Agent JSON 或 seed 数据。
   - 重点确认数据库中的 `px4ctbr_manual_ctbr` action script 是否仍是：
     ```js
     dyn_set_mode(Agent, "PX4CTBR", 60, Numbers([thrust, roll_rate, pitch_rate, yaw_rate]), true);
     ```
   - 如果数据库里旧顺序或旧动作未更新，重新 seed 或更新运行样式后重启运行。

4. 在 C++ 插件 `iagnt_dynamics_px4_ctbr::updateInputForCurrentMode()` 或 `parseInput()` 附近临时打日志，输出 `thrust_norm/roll_rate_radps/pitch_rate_radps/yaw_rate_radps`。
   - 如果插件收到的 `pitch_rate_radps` 正确且 `roll_rate_radps=0`，再查 `Px4CtbrSixDofModel`。
   - 如果插件收到的就是 roll/pitch 反了，问题在动作脚本、Gaeactor action 参数注入或 `PoiCmd` 转换链。

5. 最后才考虑 Cesium 显示矩阵。
   - 显示矩阵只影响看到的机体姿态，不影响动力学控制。
   - 不要为了让画面看起来对而在 C++ 物理输出里交换 `PARAM_roll/PARAM_pitch`。

## 当前 git 变更提醒

当前工作区很脏，包含多轮尝试。与本次前端控制/显示相关的文件包括：

- `LaViC3DWEB/src/components/CommonConfig.vue`
- `LaViC3DWEB/src/views/socketRequest.vue`
- `LaViC3DWEB/src/utils/actionCommand.js`
- `LaViC3DWEB/src/utils/actionCommand.test.js`
- `LaViC3DWEB/src/utils/cesiumAttitude.js`
- `LaViC3DWEB/src/utils/cesiumAttitude.test.js`

动力学和 PX4 CTBR 文档相关文件也有改动，但用户最新反馈说明当前问题还没有被真正修好。Claude 接手时建议先不要继续扩大改动范围，先用 live `PoiCmd` payload 和插件日志把链路断点定位出来。
