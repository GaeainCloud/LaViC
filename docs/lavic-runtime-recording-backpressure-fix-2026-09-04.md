# 大想定运行记录、回波移除闭环与显示链路背压修复记录

日期：2026-09-04～2026-09-07

分支：`runtime-agent-develop`

影响范围：`gaeactor-process-monitor` 的旁路 SQLite 运行记录、Hub 的回波 REMOVE 幂等处理、生产诊断日志开关、Hub 到浏览器的 WebSocket 显示流背压，以及挂载实体离架时的起点解析；不改变感知覆盖、压制、跟踪、仿真步进和导弹飞行的业务规则。

## 1. 现场结论

测试环境 `192.168.31.218` 的运行记录 `sr_234200838223065089` 在约 95～96 个实体并发运行时出现：

- `gaeactor-process-monitor` RSS 增长到约 15.4 GiB；
- Core 容器内存达到约 19.3 GiB、CPU 约 666%；
- `gaeactor_data.db` 在约 16 分钟内增长到 23.7 GiB；
- `agentrunningdata` 已产生约 205 万行，而仿真时间仅推进到约 301.7 秒；
- Hub 多次记录 `agent_step-----last_step_unfinished_skip`；
- Core 到 Hub 的数据 WebSocket 约每两分钟发生一次 pong 超时。

直接原因是位置和内容消息高频触发完整 Agent 快照序列化，SQLite 单线程消费速度低于生产速度，而原有内存队列没有容量上限。记录旁路最终反向争用 CPU、内存和磁盘 I/O，拖慢 Hub 调度，并表现为感知断续、回波乱序、页面数据连接超时和发射指令无法及时执行。

### 1.1 第二轮现场结论：回波 REMOVE 闭环

部署记录背压修复后，运行记录 `sr_234201193226088448` 的数据库和 process-monitor 内存已恢复正常，但仍复现感知消失与发射无响应：

- Hub CPU 约 704%，RSS 约 2.2 GiB；
- Hub 直接事件队列持续达到 `pending=4096`；
- 运行日志从约 1.820 GiB 在 5 秒内增长到约 1.861 GiB；
- 同一组 Agent 持续重复 `echo_remove -> generate_echo_event_remove_extra_usage -> publish_echo_event_remove_sensing_connection -> OODA direct remove`。

根因位于 Hub 的直接回波 REMOVE 分支：当待移除目标已经不在 `_echosenseevents` 缓存中时，代码仍合成新的回波 REMOVE，并再次发布反向感知连接 REMOVE。对端收到后又走同一逻辑，形成 REMOVE 乒乓闭环。事件队列满载后优先保留 REMOVE，正常感知更新和动作事件被长期饿死，所以前端看到感知消失、回波混乱和发射超时。

### 1.2 第三轮现场结论：动作已执行但页面显示滞后

在记录背压、REMOVE 闭环和 Core 数据流心跳修复部署后，`sr_234214955912491010` 仍可观察到页面发射状态延迟：

- Core `/PoiCmd` 很快返回，Hub 在约 0.66 秒内已经消费命令，弹体运行态速度变为 420 且位置开始变化；
- Hub 运行日志中的动力学切换时刻与命令提交时刻一致，不存在几十秒的动作脚本阻塞；
- 同一时段真实 WebSocket 30 秒接收 82,676 帧、约 46 MiB，约 2,756 帧/秒；其中 SNR 55,770 帧、关系 11,945 帧、回波显示 6,912 帧、SMD 信息 7,009 帧；
- Chrome 主线程 30 秒内 `TaskDuration` 约 24.38 秒，Vuex 对弹体 `PARAM_attached` 的更新曾滞后约 26～30 秒。

因此该轮“发射慢”的剩余根因不是引擎动作执行慢，而是浏览器显示流过载。另有一个协议错误会放大感知不稳定：已有事件限流函数本来会立即保留 ADD/REMOVE，但二进制发送入口绕过了该函数，使用全局 200 ms 门控，可能丢失生命周期转换。

### 1.4 第四轮现场结论：蓝方目标发射缺参导致 Hub 崩溃

记录 `sr_234224915448651779`（想定 `sostep_233916276418924544`）中，蓝方 MIM-104D 实例 `233927099560874007` 的手工发射请求只携带 `targetId=233916261297672230`，未携带隐藏的 `Location`：

- Core 于 2026-09-06 20:39:33.698（CST）将请求转发到动态 Hub；
- 同一秒内核记录 `gaeactor-hub` 在 `libinstagent.so` 中发生空地址段错误；
- 数据源随后以 code 1006 断开，重连立即返回 `Connection refused`，运行组 30001～30008 端口全部关闭；
- 蓝方动作脚本首个离架调用直接使用 `Location`，其动作注释又约定该隐藏参数由前端按 `targetId` 补齐；
- 218 当时实际加载的前端 bundle 仍直接序列化可见表单字段，没有当前源码中的发射参数补全调用，因此蓝方隐藏 `Location` 没有进入请求；红方的 `Location` 是可见参数，故同一轮红方仍能执行 `shift_dynamics MissionDynamicsDefault`。

该问题不是动作排队或压制逻辑导致，而是部署前端产物与当前源码不一致，并被原生动作入口缺少参数防御放大为整个动态 Hub 崩溃。

### 1.5 第五轮现场结论：挂载弹体移动但速度显示为 0

运行记录 `sr_234225666155081730` 启动后，Core 与动态 Manager 的 `ctrlparam` 均为 `1`，5 秒采样内 44 个实体中有 17 个位置持续变化，证明仿真并未停在 0 倍速。异常来自挂载实体的运行态快照：FT-7B 弹体跟随载机移动，但 `/AgentRuntimeState` 返回弹体自身配置速度 `0`，而父载机实时速度约为 `23.3 m/s`。前端重建运行树时又只使用快照判断实例存活，没有把快照速度写入树节点；用户刚选中实体时详情面板还会无条件先置速度为 0。

位置流与调试记录早已使用父平台速度表示挂载实体的世界运动速度，只有运行态快照和页面初始值没有遵循同一语义，因此出现“位置在动、速度为 0”的显示矛盾。

### 1.6 第六轮现场结论：单航路点首步插值导致 Hub 崩溃

用户从页面重新启动的记录 `sr_234226047514226690` 并非显示问题：动态端口只剩 `30004`～`30008`，`30001`～`30003` 已关闭，`gaeactor-hub` 成为僵尸进程。内核在 2026-09-06 23:02:51（CST）记录 `libinstagent.so` 空地址段错误。

将崩溃偏移映射到本次同源 Release 符号后，确认出错函数为 `TaskPackageBase::barycentric_interpolate_()`，准确指令为从空 Armadillo 缓冲区读取第一个经度值。单航路点任务会被标记为有效，但 `LinearTaskPackage::prepare()`/`SplineTaskPackage::prepare()` 会直接返回，不创建 `lnr_*` 插值向量；当实体初速度为 0 时，首个仿真步仍进入重心插值的单点分支，因此解引用空指针并终止整个动态 Hub。

### 1.7 第七轮现场结论：运行态代理缺失导致页面持续显示速度 0

单航路点崩溃修复后，验证记录 `sr_234226306032197632` 的仿真、感知和目标数据均持续增长，动态 Hub 也稳定存活，但页面仍显示速度 0。进一步按浏览器实际请求链检查发现：合并后的前端已经改为通过 Core 的 `/AgentRuntimeState?recordSig=...` 获取权威运行态，而 Core 中没有对应 Controller/Service 实现，直接访问返回 HTTP 404。前端捕获失败后回退到想定配置树，因此显示的是初始配置速度 0，而不是动态 Hub 中约 `23.317 m/s` 的实时速度。

### 1.8 第八轮现场结论：父级路径结束后离架起点成为 0,0

运行记录 `sr_234227171952259072` 中，Core 转发给两枚蓝方 MIM-104D 的目标位置分别为 `118.967885, 24.8903965` 和 `118.9722636, 24.8882206`，目标参数有效；但 Hub 生成的临时路径首点为接近零的未初始化值，弹体随后从 0,0 向正确目标飞行。

该想定的 M901 发射架配置路径只持续 60 秒。较晚发射时，父级线性动力学已结束，`Instagent::position()` 因不存在当前动力学直接返回且不写输出参数。两个离架入口均在切换子实体动力学后才声明未初始化的 `cur_lon/cur_lat/cur_hgt` 并读取父级位置，最终把栈垃圾作为首航点。想定中有效装载点仍保存在导弹活动配置航点 `120.929875, 24.820725, 137`，并未丢失。

## 2. 代码修改

### 2.1 消除重复完整快照

- Agent 位置消息不再触发完整 Agent 配置快照；位置消息仍由通信层正常消费。
- Agent 内容按 `agentId + datatype + datakey + datacontent` 判断变化；相同内容的周期重发不再重复保存完整快照。
- Agent、感知连接、目标信息、边信息和仿真参数的旁路快照默认按逻辑键每 1,000 ms 最多记录一次。
- 采样键缓存限制为 65,536 个，避免采样器自身无界增长。

### 2.2 SQLite 写入背压

- 所有待写队列增加容量上限，满载时丢弃最旧的调试记录并进行限频告警。
- 完整 Agent 快照使用独立的小容量队列，避免大对象占满内存。
- SQLite 线程分批 drain 数据；写事务期间不再长期持有生产队列锁。
- 单事务跨全部数据类别的默认总批量上限为 256 条。
- 退出时先唤醒并等待写线程结束，再释放队列，避免退出阶段并发访问已释放对象。

### 2.3 文件配额

- `gaeactor_data.db` 默认硬上限为 4 GiB。
- 达到上限后只丢弃新的旁路调试批次并告警，仿真主链路继续运行。
- 历史数据库不会被自动删除。

### 2.4 回波 REMOVE 幂等与缓存缺失处理

- 为已移除的回波目标维护现有 tombstone，并按观测仿真时刻与事件时间戳识别重复 REMOVE。
- 重复或更旧的 REMOVE 直接结束，不再重复清理、生成或转发。
- REMOVE 到达时若 `_echosenseevents` 已无对应缓存，按幂等成功处理，不再凭空合成反向 REMOVE。
- 后续 ADD 或更新事件仍可清除 tombstone，目标重新进入覆盖范围时不受影响。
- 未增加任何超时推断删除逻辑，REMOVE 生命周期仍由协议事件驱动。

### 2.5 生产诊断日志收口

- `agentdatadriver` 与 `driverpool` 中高频 `[GAEA-841]` 标准输出受 `LAVIC_OODA_CHAIN_LOG_COMPILED` 编译开关控制。
- Release 默认值为 `0`，不再为每条 REMOVE 输出同步控制台日志。
- 需要专项诊断时可以在专用诊断构建中显式开启；生产 Release 保持关闭。

### 2.6 WebSocket 显示链路背压

- 事件帧统一进入生命周期感知的限流函数：ADD、REMOVE 和 NULL 立即发送，只合并重复 UPDATE。
- Agent 关系按源、目标、感知域、关系类型和用途建立独立键；ADD/REMOVE 立即发送，UPDATE 默认每个键 2,000 ms 最多一条。
- 通信 SNR 按源、目标、感知域和调制信号建立独立键，默认每个键 2,000 ms 最多一条。
- 回波、覆盖格、交叠区域和 SMD 信息等显示帧按原有业务键采样，默认每个键 1,000 ms 最多一条。
- 浏览器使用的全量位置/姿态/格网快照默认每 200 ms 最多发送一包（5 Hz）。生命周期事件不依赖该快照门控；发射后下一包即可携带 `PARAM_attached=0`。
- 所有限流只位于 Hub WebSocket 客户端发送入口。引擎内部位置更新、感知计算、OODA、关系维护和仿真步进均保持原频率。

### 2.7 发射参数补全与原生崩溃防护

- 保留前端 `completeLaunchActionParams`：识别 `wTWpSCUl` 等发射动作，根据目标实时位置补齐五元 `Location`，并保留隐藏 `LaunchWpk` 默认值；缺少有效位置时不发送请求。
- Hub 的 `deal_agent_action` 在执行 `wTWpSCUl` 前再次校验 `Location`。旧前端只传 `targetId` 时，Hub 从目标实例的权威运行态位置生成 `[lon, lat, hgt, ref, sim_timestamp]` 后再执行动作。
- 若显式位置、动作默认位置和目标运行态位置均不可用，Hub 跳过该动作并输出一次错误，不再让未初始化的 Location 进入 `Agent._detach`。
- Core 对普通与 RSA 两个 PoiCmd 入口执行结构校验：发射指令至少包含合法数字目标 ID 或合法五元位置；完全缺参的请求返回校验错误，不转发到原生进程。
- 运行态补全只发生在动作入口，不修改导弹跟踪、电子压制、命中、感知、回波和仿真步进逻辑。

### 2.8 挂载实体运行速度显示一致性

- Hub `/AgentRuntimeState` 对挂载实体返回父平台实时速度，对已脱离实体继续返回自身动力学速度，与位置流和调试记录保持一致。
- 前端运行树校准时合并运行态速度和有效位置，不再只使用快照过滤实例 ID。
- 详情面板选择实体时优先采用运行树中的实时速度；后续 WebSocket 位置帧仍持续覆盖该值。
- `(0, 0)` 的未解析原点位置不会覆盖想定配置坐标，避免已回收或尚未初始化的帧把实体显示到零点。
- 该修改只校正显示数据，不改变仿真倍速、载机/弹体动力学、挂载关系或发射脚本。

### 2.9 单航路点与未完成插值数据防护

- `TaskPackageBase::barycentric_interpolate_()` 对单航路点直接使用 `auto_wps_*` 原始航路点，不再读取此情形下不会构建的 `lnr_*` 插值向量。
- 进入多点插值前校验采样数量至少为 2，且经度、纬度、高度和高程基准向量长度必须一致。
- 空航路或部分初始化数据保留调用方已有位姿并返回，不再将非法数组送入 Armadillo 插值。
- 该防护不修改多航路点轨迹、速度控制或挂载逻辑，仅修正单点和未准备数据的边界行为。

### 2.10 补齐按运行记录隔离的运行态代理

- Core 新增 `GET /AgentRuntimeState?recordSig=...`，根据 MongoDB 中的 `DoeInstanceConnect` 定位该运行记录的 `gaeactor_hub_http_port`，再代理动态 Hub 的同名接口；
- Hub 返回值在 Core 中解析为结构化 JSON 后放入 `ResponseResult.data`，避免前端收到 JSON 字符串后无法读取 `data.agents`；
- 运行记录不存在或端口未分配时返回明确的业务 404；端口名称查找由强制 `get()` 改为安全的 `orElse(null)`，避免缺少端口时产生 `NoSuchElementException`；
- 新增 JSON 结构与空响应回归测试，固定前端所依赖的返回契约。

### 2.11 挂载实体离架起点解析防护

- 在 `detach()` 与 `detach_to_location()` 切换动力学之前解析并冻结离架世界位姿，避免动力学切换改变位置可用性；
- 父级仍有有效运行态时，使用子实体的挂载世界坐标，保留挂载偏移，而不是只取父级中心点；
- 父级路径已结束且不再返回位置时，优先回退到子实体当前活动配置航点，再回退到父级活动航点；场景二蓝方导弹因此使用配置装载点 `120.929875, 24.820725, 137`；
- 所有坐标初始化为 NaN 并校验有限值及经纬度范围。运行态和配置航点均无效时拒绝离架并记录子/父实例 ID，不再把未初始化内存送入动力学；
- 回退时输出一次带来源和坐标的告警，便于区分正常运行态起飞与“父级动力学已结束”的兼容路径。

## 3. 配置项

默认值无需部署侧额外配置，也可以通过容器环境变量覆盖：

```bash
GAEACTOR_DEBUG_DB_MAX_PENDING_ITEMS=20000
GAEACTOR_DEBUG_DB_MAX_PENDING_AGENT_ITEMS=1024
GAEACTOR_DEBUG_DB_MAX_BATCH_ITEMS=256
GAEACTOR_DEBUG_DB_MAX_BYTES=4294967296
GAEACTOR_DEBUG_DB_MIN_SAMPLE_INTERVAL_MS=1000
LAVIC_RUNTIME_POSITION_DISPLAY_INTERVAL_MS=200
LAVIC_RUNTIME_SENSOR_DISPLAY_INTERVAL_MS=1000
LAVIC_RUNTIME_RELATION_UPDATE_INTERVAL_MS=2000
LAVIC_RUNTIME_COMM_SNR_INTERVAL_MS=2000
```

所有配置必须是正整数；缺失、为零或非法时回退到上述安全默认值。记录队列配置不允许通过 `0` 恢复无界行为。WebSocket 配置均只控制浏览器显示采样周期。

## 4. 兼容性说明

- 限频发生在 process-monitor 的 SQLite 调试记录分支中，通信层仍接收每条感知、目标、边、位置和仿真参数消息。
- 不修改红方战机脚本，不修改压制、跟踪和导弹飞行逻辑。
- 不使用超时推断回波移除；在线感知/回波生命周期仍由协议事件驱动。
- WebSocket 背压不修改内部发布频率，ADD/REMOVE 生命周期转换不参与 UPDATE 采样。
- 位置显示默认 5 Hz，实例运动、发射脱离和速度变化仍由最新全量快照持续刷新。
- 已有前端 Worker 有界队列和 Gateway 4 MiB WebSocket 帧限制继续保留。

## 5. 验证标准

Release amd64 native 产物部署到 218 后，使用同规模想定至少运行 10 分钟：

1. `gaeactor-process-monitor` RSS 热身后稳定，不再线性增长到 GiB 级；
2. `agentrunningdata` 不再跟随位置帧高速增长；
3. `gaeactor_data.db` 增长速率显著下降，并且不超过配置配额；
4. Hub 不再持续出现上一批动作未完成导致的跳步；
5. Core 数据 WebSocket 不再发生周期性 pong 超时；
6. 感知、回波连续，导弹发射指令能进入动作执行链路。

### 5.1 构建与部署记录

- 构建模式：`TARGET_ARCH=amd64`、`BUILD_MODE=native`、`BUILD_PACKAGE_TARGETS=Release`，未构建 Debug 版本；
- 源码基线：`runtime-agent-develop` / `fdc0169d93e0f5c3f0055a2c1f14afc79cbca2bc`，本修复保持为未提交工作区修改，等待运行验证；
- Release 包：`gaeactor_release_runtime-agent-develop_linux_amd64.tar.gz`；
- 第一版记录背压 Release 包 SHA-256：`cd5d479111d54b74f2ca4057f49a877b7863be0c86888fcc728226950f8db354`；
- `gaeactor-process-monitor` SHA-256：`f4599803f7f84479dc0571cc65256d79219e60c3ac4f26e1ac52096bda610522`；
- 第二版回波闭环修复 Release 包 SHA-256：`04d7d55fe9ed0b3be34e74d1975702b3f26a216141bd5b3d149235db7a484c36`；
- 第二版 `gaeactor-hub` SHA-256：`fbb0a3b4e47783bbbb6c15f406356f09e76e51cdf6ea93ea0182a7d3ddf86887`；
- 218 当前测试镜像：`core:runtime-agent-develop-eventloopfix-20260904`，镜像 ID `sha256:8429edee9b863e60f0e3c4e00671c2823666e377658165da7f55e913d0687e0a`；
- 第二版镜像以第一版记录背压镜像为基础，因此同时包含 process-monitor 背压修复与 Hub REMOVE 幂等修复；
- 2026-09-04 18:42（CST）仅重建 `core` 与 `static_gaeactor`，两个容器均使用第二版测试镜像；
- 部署前 compose 文件分别备份到 `rollback/compose.runtime-agent-develop-fdc0169.before-recordingfix-20260904.yml` 和 `rollback/compose.runtime-agent-develop-fdc0169.before-eventloopfix-20260904.yml`。

### 5.2 部署后基线检查

- 两个容器均启动成功且重启次数为 0，容器内二进制校验值与本地 Release 产物一致；
- 27017、8848、9000、7474、7687、7980、7981、7982、19088、19092 均正常监听；
- 该环境实际配置为 19088 HTTP 与 19092 WebSocket，未使用检查模板中的 19089；
- Hub Manager 的 19088 首页返回 HTTP 200，Core 正常注册到 Nacos；
- 启动后空闲基线：Core 约 771 MiB，静态引擎约 61 MiB，未发现启动异常或 OOM；
- 原故障想定已停止，旧的 23.7 GiB 数据库作为现场证据保留，未自动删除；
- 第二版同想定验证记录：`sr_234201359301844992`；
- 运行超过 10 分钟后，仿真时刻持续推进到 1,198 秒，日志约 3.18 MiB，调试数据库约 15 MiB；
- 最近 50,000 行中 `pending=4096`、`last_step_unfinished_skip` 和回波直连 REMOVE 再转发均为 0；
- 经 Core 代理的 Hub 查询连续获得有效感知数据：两次样本分别为 27 个目标组/128 条和 25 个目标组/101 条，最新感知时戳由 589.0 秒推进到 654.5 秒；
- 发射测试向 Agent `233961683648761872` 提交 `wTWpSCUl`，Core/Hub 同步返回 `agentId=233961683648761872-success`，不再出现“发送指令超时”；
- 大想定运行后期的全量 `SensingAgentQueryRunning` 查询仍可能超过 50 秒，而单 Agent 状态查询约 2 ms；该查询性能作为后续观察项，不与本次 REMOVE 闭环修复混为一项；
- 验证脚本发起的超大全量感知查询在客户端超时后仍占用运行态 Manager 请求线程，导致首次停止停在“保存过程性数据”；使用按 recordSig 精确停止脚本结束运行组后，再次调用停止 API 已正常完成端口回收和状态重置。该现象记录为查询/停止链路的独立待优化项；
- 本次为 218 测试环境验证结果，仍不作为正式生产验收或正式代码发布依据。

### 5.3 Core 数据流 120 秒断链修复（2026-09-05）

#### 现场结论

- 本轮发射的 5 条 `PoiCmd` 均被 Hub 接收并处理，最近一次采样中指令从输入到处理完成约 97 ms，未发现动作队列覆盖、丢弃或积压；
- Core 日志反复出现 `Data source closed: code=1006 ... did not respond with a pong in time`，Hub 日志中的数据客户端连接/断开时间与之逐条对应；
- 每条数据流在建立约 120 秒后被 Java-WebSocket 的 connection-lost checker 主动关闭，`remote=false`；现有代码只对远端关闭调度重连，因此浏览器会继续停留在已失去上游数据的 Core 会话上；
- 该断链会同时表现为位置停止刷新、感知/回波间歇消失，以及导弹已经在 Hub 执行动作但页面迟迟看不到脱离；因此本轮没有继续用扩大前端 Worker 队列来掩盖上游断流。

#### 修改内容

- `WebSocketServerHandler.DataSourceClient` 在连接 Hub 数据流前显式调用 `setConnectionLostTimeout(0)`；
- 仅关闭 Java-WebSocket 的协议级 Ping/Pong 存活检查。TCP 关闭、连接拒绝、WebSocket 远端关闭及现有错误处理仍然有效；
- 原因是 Hub 的二进制数据流会持续发送业务帧，但当前 WebSocket 实现不响应 Java-WebSocket 发出的协议 Ping。业务流健康时继续使用 Ping 超时会产生稳定的误断链；
- 新增单元测试，固定该数据源客户端必须关闭不兼容的协议 Ping 超时，防止后续回归。

#### 构建与 218 部署记录

- JDK：11；构建命令：`mvn -pl lavic_core -am clean package -DskipTests`；Maven Reactor 5 个模块全部成功，未进行 Debug 构建；
- 针对性测试：`mvn -pl lavic_core -am -Dtest=com.gaea.client.WebSocketServerHandlerTest -Dsurefire.failIfNoSpecifiedTests=false test`，1 个测试通过；
- Core Jar SHA-256：`0d4aa4462e66b30f203c8029bbed027759b36efa0c824689ba0d5977716e1aa0`；
- 218 测试镜像：`core:runtime-agent-develop-wsfix-20260905`，最终镜像 ID `sha256:645dffa923845b631beefd4ae15403cc744fd7e58cea2d1e24729484027202e7`；
- 远端历史镜像的真实入口为 `/app/core.jar`，最终镜像和运行容器已按该入口复核，容器内 SHA-256 与本地产物一致；
- 仅重建 `core`，`static_gaeactor` 继续使用 `core:runtime-agent-develop-eventloopfix-20260904`，已有 Release 引擎二进制未变；
- Compose 备份：`rollback/compose.runtime-agent-develop-fdc0169.before-wsfix-20260905.yml`；
- 基础烟测通过：27017、8848、9000、7474、7687、7980、7981、7982、19088、19092 均可连接，Core Swagger 与 Hub Manager 均返回 HTTP 200；
- 重建 Core 会结束由该容器托管的原动态仿真进程；已重新启动测试记录 `sr_234214707023147008`；
- 对该记录连续连接数据流 150 秒，共收到 426,399 帧、约 236 MB，其中位置帧 2,996 个（约 20 帧/秒）；结束前最新帧延迟 22 ms，全程没有异常关闭或 Pong 超时；
- 测试客户端主动关闭后，Core 才以 code 1000 正常释放上游连接，Hub 侧连接/断开时间与之对应；
- 对挂载实例 `233961683648761940` 提交发射动作，Core 在 105 ms 返回成功，198 ms 时独立原始数据流客户端已收到 `PARAM_attached=0`；Hub 指标为输入 1、处理 1、覆盖/丢弃/积压均为 0。该结果只证明 Hub 与原始数据流及时，不能替代真实页面 Vuex 响应性验证；后续大流量页面测试仍发现显示消费积压。

### 5.4 WebSocket 显示背压构建、部署与页面验证（2026-09-06）

#### Release 构建与部署

- 构建模式：`TARGET_ARCH=amd64`、`BUILD_MODE=native`、`BUILD_PACKAGE_TARGETS=Release`，未构建 Debug；
- 最终 Release 包：`gaeactor_release_runtime-agent-develop_linux_amd64.tar.gz`，SHA-256 `3262a7143fe923038f40a716d8fc38bfb173d8716b98ef6f7e37713113e4373e`；
- 最终 `gaeactor-hub`：SHA-256 `cab1df0993a5e7b9c3f27c61f60694d76c9ebc4272867e6010309f7b6924f7ce`；
- 218 测试镜像：`core:runtime-agent-develop-wsflowfix2-20260906`，镜像 ID `sha256:0ead04913156bb7c16d14f81dbc2dbb2ab43515c16e1626f60f5004d297bed63`；
- 新镜像基于已含 Core 心跳修复的镜像制作，因此同时保留 Core Jar SHA-256 `0d4aa4462e66b30f203c8029bbed027759b36efa0c824689ba0d5977716e1aa0`；
- `core` 与 `static_gaeactor` 均已切换到该镜像，容器内 Hub 校验值与本地 Release 产物一致；
- 218 compose 中显式设置 200/1000/2000/2000 ms 四项显示周期，备份文件为 `compose.runtime-agent-develop-fdc0169.yml.before-wsflowfix2-20260906`；
- Core、Gateway、静态 Hub Manager 冒烟检查通过；实际静态管理 HTTP 端口为 19088。

#### 真实页面结果

最终页面验证记录为 `sr_234215568252264448`，通过浏览器“运行模式 → 启动”创建，而不是只调用后端启动接口：

- 页面容器状态为 Running，Vuex 持续维护 99 个实例的位置；
- 30 秒收到 9,406 帧、15.37 MiB，约 313.5 帧/秒；相对修复前 82,676 帧、约 2,756 帧/秒下降约 88.6%；
- 全量位置帧从修复前 597/30 秒降为 127/30 秒，约 4.2 Hz；
- Chrome 主线程 `TaskDuration` 从基线约 24.38 秒降到 17.95 秒，页面采样 FPS 从约 11～12 提升到 23；
- 6 个连续 5 秒窗口中，回波显示帧分别为 276、280、274、275、282、285，SMD 信息帧分别为 276、274、275、277、283、274，没有空窗；
- 从同一浏览器上下文提交 Agent `233961683648761880` 的发射动作，接口 7.9 ms 返回成功，Vuex 在 252.3 ms 内收到 `PARAM_attached=0`，同时速度更新为 420；
- 运行期间 Core 容器约 385% CPU、2.98 GiB 内存，静态引擎约 1.55% CPU、46 MiB 内存；动态 Hub 约使用 4 个 CPU 核，未发现 OOM、动作超时或异常退出日志。

这些数据证明本次修复解决的是“引擎已经执行、页面迟迟看不到”的显示积压，同时保留了连续感知、回波和生命周期事件。218 仍是测试验证环境；代码保持未提交状态，等待人工验收后再进入正式提交/推送流程。

### 5.5 蓝方目标发射缺参修复验证要求（2026-09-06）

- 前端生产构建产物必须包含 `LaunchWpk` 和“未获取到目标…有效实时位置”的参数补全代码，禁止继续部署缺少该逻辑的旧 bundle；
- Core 定向测试覆盖目标 ID 发射、显式五元位置发射、完全缺参、畸形位置和非发射动作；
- 使用旧请求形态 `{"targetId":"233916261297672230"}` 直接提交蓝方实例 `233927099560874007`，Hub 日志应出现运行态 Location 补全，弹体应脱离并将速度更新为 420；
- 提交既无 `targetId` 又无有效 `Location` 的请求时，Core 应返回校验错误，Hub 进程和动态端口必须继续存活；
- 发射后至少观察 60 秒，确认仿真时刻、感知、回波和数据 WebSocket 持续推进，内核不得再出现 `gaeactor-hub`/`libinstagent.so` 段错误。

### 5.6 218 测试环境实测结果（2026-09-06）

部署信息：

- 分支：`runtime-agent-develop`，工作树基线 `fdc0169`，代码保持未提交状态；
- 架构与构建模式：`TARGET_ARCH=amd64`、`BUILD_MODE=native`、`Release`；
- Core/引擎镜像：`core:runtime-agent-develop-launchguard-full-20260906`，镜像 ID `sha256:608ba6ac751e84c80485355b7b9d7f2879983d3de1c0f11dc0ba1a7c8cb74b6b`；
- 完整引擎包：`gaeactor_release_runtime-agent-develop_linux_amd64.tar.gz`，SHA-256 `58596f37bb6a4539a5459ad89c0aa51715af4721db89594418458d8776163911`；
- `core.jar` SHA-256：`6035bb0e0197beb1db1cf6201d3fac0f85597dec8c6fc162989410a6b0fd5c64`；
- `gaeactor-hub` SHA-256：`5a917d60c9bbd9adb05d697475a18e328fda2d0157b47d571b164e4d4b0e2dd0`；
- 前端入口：`assets/index-CTVwJaJz.js`，态势 bundle `assets/situationPage-CbHuP0DQ.js`，后者 SHA-256 `9da514fac45f4f19860b97972fe13b91d8477fa3d3f846a028bab25ec4400f29`；
- 回退文件：`compose.runtime-agent-develop-fdc0169.yml.before-launchguard-20260906`、`compose.runtime-agent-develop-fdc0169.yml.before-launchguard-full-20260906` 和 `web-dist.before-launchguard-20260906`；旧镜像仍保留。

验证想定 `sostep_233916276418924544`，新运行记录 `sr_234225271001051136`：

- 想定启动后动态端口 `30001`～`30008` 全部监听，权威运行态返回 44 个实际实例；
- 对蓝方弹 `233927099560874007` 提交旧请求形态 `{"targetId":"233916261297672230"}`，请求不含 `Location`，Core 在 13.8 ms 内返回 200；
- 发射后 5 秒内弹体速度从 8 更新为 420，位置开始连续变化，证明 Hub 已完成目标运行态 Location 补全并执行离架动力学；
- 提交完全缺参的同一发射动作时，Core 在 2.1 ms 内返回 402 和保护性提示，未转发到原生进程；提交不存在的目标 ID 后 Hub 仍存活、30001 仍可访问；
- 发射后持续观察超过 13 分钟，Hub PID 保持 `2867958`，8 个动态端口全部存活，内核没有新增 `gaeactor-hub`、`libinstagent.so`、OOM 或进程被杀记录；
- 两次相隔 15 秒的记录快照中，`sensingconnection` 从 40,105 增至 45,550，最大仿真时刻从 593.3 推进至 680.0；`targetinfomation` 从 569 增至 646，最大仿真时刻从 648.354 推进至 736.3。感知和目标/回波链持续生成；
- 稳态采样时 Core 容器约 2.03 GiB，动态 Hub RSS 约 998 MiB；该想定运行负载约占 2.6～2.9 个 CPU 核，未出现内存或块 I/O 失控。

部署注意：首次只覆盖 `gaeactor-hub` 的增量镜像在想定启动阶段出现 `CommPhysicsLayerService/libradionoise.so` 与 `gaeactor-hub/libinstagent.so` 段错误。改为部署同一构建生成的完整 Release 引擎目录后问题消失。因此后续 218 验证及正式环境部署必须整体替换 Release 引擎包，禁止只替换单个原生可执行文件。

### 5.7 启动后速度显示修复部署与实测（2026-09-06）

构建与部署：

- 引擎使用 `TARGET_ARCH=amd64`、`BUILD_MODE=native`、`Release` 构建，未构建 Debug；
- 前端针对性测试 2 个文件/13 个用例全部通过，`npm run build` 生产构建成功；前端全量测试为 99 通过/1 失败，唯一失败是本次未修改的 `ReinforcementLearning/__tests__/learnDetails.spec.js` 既有断言；
- 完整引擎包 `gaeactor_release_runtime-agent-develop_linux_amd64.tar.gz` SHA-256 为 `648f50a0c5cedabe042d99dac3457f4951fe1cdf210927e6d26c4dfe7e626470`；
- 镜像 `core:runtime-agent-develop-speedfix-20260906` ID 为 `sha256:af3404d5dd2e1867b35a59f5b0a7678640c7442303b6c8b8710f340e5c7139a1`，`core` 与 `static_gaeactor` 已一并切换；
- 运行容器内 `gaeactor-hub` SHA-256 为 `2baf1b417cdc82deb7b66b63c96022378a7d7e7da328eaf43c1a73be79936247`，与完整 Release 包一致；
- 前端 `index.html`、`situationPage-412DOcPq.js`、`runtimeAgentTree-CPBWthYw.js` 的 SHA-256 分别为 `a4272cd69fb86e66bc61718e2560843565a13665b731eb79bbc0932174b79210`、`bdaed85db37de002474f5ca9702682219a028241c2d4514e20ac9ea47168ca75`、`5ef502b1702d78b18dacaf213a70a858503fa60190b948529cde815de920c278`，远端校验一致；
- 回退文件为 `compose.runtime-agent-develop-fdc0169.yml.before-speedfix-20260906` 和 `web-dist.before-speedfix-20260906`，旧镜像与备份均保留。

部署后验证：

- `27017`、`8848`、`9000`、`7474`、`7687`、`7980`、`7981`、`7982`、`7991`、`19088`、`19092` 端口全部通过，Core Swagger 与静态 Manager 均返回 HTTP 200；
- `core`、`static_gaeactor`、`lavic_web` 均处于 running，重启次数为 0，启动日志未发现段错误、OOM 或异常退出；
- 使用想定 `sostep_233916276418924544` 新建验证记录 `sr_234225982565429248`，动态端口 `30001`～`30008` 全部就绪，`ctrlparam=1`；
- `/AgentRuntimeState` 返回 44 个实例，其中 28 个速度大于 0，不存在全局 0 倍速停滞；
- 父载机 `233927097024761894` 与随机 FT-7B `233927098811666453` 在两次相隔 5 秒的快照中均持续移动，速度严格一致（约 `23.317 m/s`），证明挂载弹体已按父平台世界速度返回，不再固定显示 0；
- 后端/引擎功能链已验证；前端生产产物已就位，真实页面展示仍需浏览器强制刷新后由人工验收。

### 5.8 单航路点启动崩溃修复部署与复测（2026-09-06）

- 失败记录 `sr_234226047514226690` 在启动约 3 秒时的 `libinstagent.so` 段错误经符号反解确认为 `TaskPackageBase::barycentric_interpolate_()` 的单航路点空向量读取；
- 重新使用 `TARGET_ARCH=amd64`、`BUILD_MODE=native`、`BUILD_PACKAGE_TARGETS=Release` 完整构建，未构建 Debug；
- 新完整引擎包 SHA-256 为 `d48944b4ee76fda1389abe7ac658f7e564c9d92ff37cf5f16f34671e40dda7fc`，包内 `libinstagent.so` SHA-256 为 `b522010b12d8786cc2c4f9557739f81280732afd6ad704472c02d689f5a9bd2f`；
- 部署镜像 `core:runtime-agent-develop-singlewpfix-20260906` ID 为 `sha256:dd814c3ea3789ce2aa3937b2abff1639edea1bfd8ebce14dfee9b28f2a2a2552`，回退文件为 `compose.runtime-agent-develop-fdc0169.yml.before-singlewpfix-20260906`；
- `core` 与 `static_gaeactor` 容器均已使用新镜像，包内库校验一致，Core Swagger 与静态 Manager 返回 HTTP 200，容器重启数为 0；
- 修复后验证记录为 `sr_234226306032197632`，连续 30 次每秒查询 `/AgentRuntimeState`，每次均返回 44 个实例/28 个非零速度实例，动态端口 `30001`～`30008` 始终完整；
- 两次相隔 15 秒的 SQLite 快照中，`simparam` 最大仿真时刻从 `113.5` 推进到 `166.0`，`sensingconnection` 最大仿真时刻从 `57.4` 推进到 `95.3`，`targetinfomation` 从 `113.961` 推进到 `165.199`；
- 父载机 `233927097024761894` 与挂载 FT-7B `233927098811666453` 均返回约 `23.317 m/s` 且位置持续更新；
- Hub 持续运行后，内核最后一条 Hub 段错误仍为修复前的 23:02:51，没有新增崩溃记录。

### 5.9 运行态 Core 代理部署与页面链路复测（2026-09-06）

- JDK 11 执行 Core 编译与正式 Spring Boot 打包均成功，未构建 Debug；`GaeactorServiceImplTest`、`PoiCmdLaunchPayloadValidatorTest`、`WebSocketServerHandlerTest` 共 8 个用例全部通过；
- 新 `core.jar` SHA-256 为 `68d95ecdbde0462c67c7375d17ccc2a50eba898f11f30298d9de3c6e20900767`；
- 218 测试镜像为 `core:runtime-agent-develop-runtimeproxy-20260906`，镜像 ID 为 `sha256:3e735fe9844402a0a63fd90808e24deaabe5cc9d0815e5e96c6414c4310efba4`；镜像继续包含已验证的 `libinstagent.so` SHA-256 `b522010b12d8786cc2c4f9557739f81280732afd6ad704472c02d689f5a9bd2f`；
- 仅重建 Core，Compose 回退文件为 `compose.runtime-agent-develop-fdc0169.yml.before-runtimeproxy-20260906`；Core Swagger 返回 HTTP 200，容器重启次数为 0；
- 新验证记录为 `sr_234226440245514240`。通过页面相同的登录和网关路径 `/api/v1/lavic-core/AgentRuntimeState` 请求，返回 `code=200`、`data` 类型为对象，共 44 个实体，其中 28 个实时速度大于 0；
- 连续 10 秒经 Core 代理采样均为 44/28，示例实体速度稳定在约 `23.317 m/s`，不再回退显示配置值 0；
- 两次相隔 10 秒的 SQLite 快照中，`simparam` 最大时刻从 `187.9` 推进至 `198.1`，`sensingconnection` 从 11,356 条增至 12,046 条，`targetinfomation` 从 170 条增至 179 条；动态 Hub 持续运行，证明仿真、感知与目标链同步推进。

### 5.10 合并后前端运行页初始化修复与真实浏览器复测（2026-09-07）

服务端运行记录 `sr_234226440245514240` 持续推进，但部署后的页面没有建立主数据 WebSocket。使用隔离的真实 Chrome 打开 218 运行页后，控制台首先出现 `ReferenceError: Cannot access ... before initialization`。原因是分支合并后 `socketUrl` 的立即执行 watcher 在组件 setup 阶段调用 `resetRuntimeAsyncState()`，而该函数依赖的运行时请求表、单飞创建器、位置版本表和告警集合仍在文件后部声明，触发 JavaScript 暂时性死区并中止 Worker/WebSocket 初始化。

将上述状态提前到 watcher 之前初始化后，浏览器继续暴露第二处合并遗漏：位置处理路径引用了未声明的 `allInstance`。该变量原本应指向 Vuex 的 `getInitInstance` Map；缺失后每个位置帧都会抛出 `ReferenceError: allInstance is not defined`。本次一并恢复该引用，并让异步状态重置直接清空本文件维护的位置版本和告警集合，避免调用未导入的重置函数。

验证与部署结果：

- 前端运行态相关 5 个测试文件、24 个用例全部通过；
- 执行 `npm run build` 完成生产构建，未构建 Debug；构建包 SHA-256 为 `8a3db9778c06b0a97996770ae6e1014661f59cf651acfeb8519260be6f8bf2f3`；
- 本地生产包连接 218 运行记录时，WebSocket 返回 HTTP 101，25 秒收到 2,393 帧，页面 FPS 为 31，控制台无异常；
- 仅替换 218 前端静态目录并重建 `lavic_web`，没有重启 Core、静态引擎或动态仿真进程；回退目录为 `/home/node1/lavic-runtime-agent-develop-fdc0169/web-dist.before-socketinit-20260907`；
- 218 实际加载入口 `assets/index-nKYOUzT_.js` 和态势包 `assets/situationPage-CHJw9iNI.js`；`index.html`、入口和态势包 SHA-256 分别为 `56dc49475a04bb3666b933d94e762cb76e2f935f987b4a362031049f015647f9`、`2250b4157b6042617046b36e04ba926a07b39818352f3b11a4f88a6d8e73a7e4`、`a116b17753ead51a130f08c3748129b6b2834a7d8fd1722433030b136cb1464d`；
- 218 部署后真实 Chrome 重新打开运行页，WebSocket 返回 101，42 秒收到 4,836 帧，最后 12 秒继续新增 1,849 帧，FPS 为 16，控制台无异常；
- 部署后相隔 8 秒查询权威运行态：44 个实例中 28 个速度大于 0，17 个实例位置发生变化；示例实体 `233927097901764630` 经度从 `120.0051187325372` 推进到 `120.006731394897`，速度约 `23.317 m/s`。因此当前服务端仿真与页面数据消费均在正常推进。

### 5.11 Core 子进程 stderr 管道阻塞修复与 218 部署（2026-09-07）

运行记录 `sr_234226440245514240` 后续在仿真时刻 `4296.8` 再次停止。两次相隔 8 秒的 `/AgentRuntimeState` 快照中，44 个实例没有任何位置变化；SQLite 的 `simparam`、`sensingconnection` 和 `targetinfomation` 最大时刻也不再增长。Hub 步进日志持续显示 38 个 Agent 驱动中完成 37 个，`233927098660147222`（`ft7_satellite_guided_bomb_副本（11）_副本（6）`）一直占用最后一个工作线程，因此页面刷新后位置不再更新，后续发射指令也无法跨过全局步进屏障。

使用 GDB 抓取运行中 Hub 的全部线程栈后确认：该导弹的动作线程位于 `Instagent::detach_to_location()`，实际阻塞点是 `QDebug::~QDebug() -> qDefaultMessageHandler() -> fprintf()` 的 stderr 文件锁；持锁线程位于 `iagnt_dynamics_custom_simple::reconnect()`，阻塞在向 stderr 管道执行 `write()`。Core 的 `GaeactorCommand.drainProcessOutput()` 原先在同一个任务中先把 stdout 一直读到 EOF，再开始读取 stderr。由于仿真进程是长运行进程，stdout 在正常运行期间不会 EOF，stderr 因而从未被消费；管道写满后，任意 `qDebug()` 都可能永久阻塞业务线程。

现场临时读取 Core 持有的 Hub stderr 管道后，仿真时刻立即从 `4296.8` 推进到 `4301.4`，感知事件同步恢复，验证了上述因果关系。正式修复对启动和停止脚本的 `ProcessBuilder` 启用 `redirectErrorStream(true)`，将 stdout/stderr 在操作系统管道层合并，再由单个后台任务持续读取并写入日志，避免顺序读取双管道产生死锁。新增回归测试连续写入 256 KiB stderr 后再输出完成标记，确保日志管道不会阻塞运行时启动。

验证与部署结果：

- JDK 11 执行 `mvn -pl lavic_core -am -Dtest=com.gaea.util.doe.GaeactorCommandTest -Dsurefire.failIfNoSpecifiedTests=false test`，4 个用例全部通过；
- 执行 `mvn -pl lavic_core -am clean package -DskipTests` 完成正式 Spring Boot JAR 构建，未构建 Debug；
- 新 `core.jar` SHA-256 为 `51f80b533bf94355fd58ba100ca5bc10d268f4c5677e19fde1a722f9e2922214`；
- 218 测试镜像为 `core:runtime-agent-develop-stderrdrain-20260907`，镜像 ID 为 `sha256:819317ff93f1d02fc7d551126a45864cf21916a7900f715c2e03065128d91958`；仅重建 Core，静态引擎、前端和网关未更新；
- Compose 覆盖文件备份为 `/home/node1/lavic-runtime-agent-develop-fdc0169/compose.runtime-agent-develop-fdc0169.yml.before-stderrdrain-20260907`，旧 Core JAR 备份为 `/home/node1/lavic-runtime-agent-develop-fdc0169/core.jar.before-stderr-drain-20260907-011733`；
- 重建后 Core 容器使用新镜像且 JAR 校验一致，重启次数为 0；Core `/v2/api-docs` 和前端 7991 均返回 HTTP 200，Nacos 注册成功，启动日志无异常；
- 本次 Core 重建结束了旧的动态仿真进程。修复是否能覆盖实际长时间运行及多次导弹发射，需从页面重新启动一轮想定后继续观察；在此之前不将该结果视为正式生产验收。

### 5.12 蓝方导弹 0,0 离架修复与 218 部署（2026-09-07）

现场证据与代码修复：

- 失败记录为 `sr_234227171952259072`，想定为 `sostep_233916276418924544`；两次蓝方发射请求的目标 Location 均有效，但 Hub 临时路径首点为接近 0 的未初始化内存值；
- `/AgentLoadedInfos` 确认 M901 活动路径为 `120.929875, 24.820725, 135`，导弹装载航点为 `120.929875, 24.820725, 137`，父级路径只持续 60 秒；
- 两个离架入口现已统一在动力学切换前解析起点，父级运行态不可用时回退活动配置航点，并拒绝所有无法解析的离架坐标；
- `TARGET_ARCH=amd64`、`BUILD_MODE=native`、`BUILD_PACKAGE_TARGETS=Release` 完整构建成功，未生成 Debug；Release 包 SHA-256 为 `ede940b9a00a53eb41ab991264f8a0001878ea707d64fa871b269a9543794668`；
- 包内 `gaeactor-hub`、`gaeactor-process-monitor`、`libinstagent.so` SHA-256 分别为 `2baf1b417cdc82deb7b66b63c96022378a7d7e7da328eaf43c1a73be79936247`、`f4599803f7f84479dc0571cc65256d79219e60c3ac4f26e1ac52096bda610522`、`d7a08c74339956d5058c2db686606dadb1a71bf47359d2b04a1d0e2112f49541`；
- 218 最终测试镜像为 `core:runtime-agent-develop-detachpose-full-20260907`，镜像 ID 为 `sha256:51f2aeb8aafda48edc302d219d966f3da777812449850e92c8557cd71111a53a`；按既有约束覆盖同一次构建的完整 Release 发动机目录，而非保留单库增量镜像；
- Compose 回退文件为 `/home/node1/lavic-runtime-agent-develop-fdc0169/compose.runtime-agent-develop-fdc0169.yml.before-detachpose-20260907`；旧镜像仍保留；
- 重建后 Core 重启次数为 0，容器内三个关键原生产物哈希与本地 Release 一致，Core 7982 `/v2/api-docs` 和前端 7991 均返回 HTTP 200，Nacos 注册成功，动态端口 30001～30008 无旧进程残留。

针对性实发验证使用同一想定新建记录 `sr_234227586215387136`。启动超过 60 秒后，M901 `233927099480264726` 的对外运行态已经退化为 `(0,0,0)`，两枚挂载弹也仅显示相对安装偏移；此时经页面同链路 `/api/v1/lavic-core/PoiCmd` 向蓝方弹 `233927099560874007` 提交目标 `233916261297672230`，接口返回 200。Hub 日志明确记录 `source=child-configured-waypoint`，临时路径首点为 `120.929875, 24.820725, 137`，而非 0,0；随后四次运行态采样中，弹体经度连续从 `120.725442` 更新到 `120.688045`，速度为 420，确认超过父级路径有效期后的 0,0 离架问题已被拦截。该结果完成本缺陷的针对性回归；仿真、感知、回波的 10 分钟稳定性和多枚连续发射仍需作为整体验收项继续观察。代码继续保持未提交、未推送状态。

### 5.13 路径结束位姿保持与 OODA 指向保护（2026-09-07）

当前运行记录 `sr_234233951713304579` 中，电子对抗无人机 `233916261297672230` 的主动 OODA 已持续产生蓝方导弹 `233927099560874007` 的探测和压制连接，并非脚本未执行。现场运行态显示目标弹路径结束后位置变为 `(0,0,0)`，但速度仍为约 420；无人机探测域和压制域的方位角约 `283.31°`，与无人机指向 `(0,0)` 的计算方位一致。因此故障链为：路径完成后动力学资源释放 → 位置查询保留调用方默认零值 → OODA 把零值当成目标新位置 → 感知与压制方向转向地理原点。

本次按三层防护修复：

- 线性和样条航路的当前位置查询在完成时钳制到航程终点，不再对越过终点的里程做外推；
- `Instagent` 在每次有效输出时保存最后世界位置与姿态，动力学退出或复用资源被释放后仍返回该位姿；精确 `(0,0)` 只有在实例此前也位于原点时才作为真实坐标接受，非原点实例回落到 `(0,0)` 时恢复末次有效位置；新实例重新 `from_json` 时清空缓存，避免复用对象串位；
- 两个 `smd_orient` 脚本入口统一拒绝非有限、越界和 `(0,0)` 目标坐标。异常事件不会覆盖当前传感器/压制域方向，因而继续保持最后一次有效目标指向。

构建与部署结果：

- 使用 `TARGET_ARCH=amd64`、`BUILD_MODE=native`、`BUILD_PACKAGE_TARGETS=Release` 完成全量构建，没有构建 Debug；Release 包 SHA-256 为 `cfb67c88aded65fc6cb762fdf94c69db20528bb84f9ce67fa84b4e7f1741bcf3`；
- 包内 `gaeactor-hub`、`gaeactor-process-monitor`、`libinstagent.so` SHA-256 分别为 `2baf1b417cdc82deb7b66b63c96022378a7d7e7da328eaf43c1a73be79936247`、`f4599803f7f84479dc0571cc65256d79219e60c3ac4f26e1ac52096bda610522`、`68b2e60220735b7cb5768f09a033bc8fed064f7032aa43191165f9e3e30d39e3`；
- 218 测试镜像为 `core:runtime-agent-develop-finalpose-full-20260907`，镜像 ID 为 `sha256:2bbc94d9b5729a01e9b53e4db836d0f42db62423222cf3ddbfe21e6cf146ac8a`；Core 和静态引擎均使用同一份完整 Release 包，重启次数均为 0；
- Compose 回退文件为 `/home/node1/lavic-runtime-agent-develop-fdc0169/compose.runtime-agent-develop-fdc0169.yml.before-finalpose-20260907`，旧镜像保留；Core、静态引擎、前端、Nacos 及动态端口烟测通过。

针对性验证使用想定 `sostep_233916276418924544` 的新记录 `sr_234234654333530112`：

- M901 `233927099480264726` 完成初始路径后，三次间隔 5 秒的运行态采样始终停留在 `120.929955, 24.82073144168693, 135`；其挂载弹 `233927099560874007` 始终停留在 `120.9299371124664, 24.82073630997394, 136.4`，均未回退到 `(0,0)`；
- 提交同一挂载弹对电子对抗无人机 `233916261297672230` 的发射指令，Core 返回 200；导弹立即以 420 m/s 运动，连续样本经度由 `120.7433107726765` 更新到 `120.7013302374454`，确认离架和目标跟踪正常；
- SQLite 权威记录中，探测域 `usage=8` 对该弹产生 3 条 ADD、240 条 UPDATE，压制域 `usage=3` 产生 2 条 ADD、203 条 UPDATE；压制链从仿真时刻 645.6 秒、距离约 104.7 km 建立，并持续更新到 887.2 秒；
- 上述 247 条探测记录与 205 条压制记录中，传感器坐标和目标坐标的 `(0,0)` 数量均为 0。目标飞过覆盖范围后，探测与压制分别产生正常 REMOVE，证明 OODA 没有再转向地理原点，也没有因末端无效坐标卡住；
- 想定在约 900 秒按配置自然结束，Core 与静态引擎容器仍为 `running` 且重启次数为 0。运行态接口在动态 Hub 退出后返回连接拒绝属于本轮想定结束，不是容器崩溃。

本次修复完成了“路径结束保持末次有效位置”和“无人机继续建立探测/压制链”的针对性验证。运行态速度字段在父平台路径结束后仍可能保留旧配置值（本轮 M901 为 8），这是既有快照语义，不参与 OODA 目标位置选择；本节不以该字段作为位姿修复通过条件。

### 5.14 OODA 感知/压制指向保持与目标过滤修复（2026-09-07）

记录 `sr_234235068551852032` 的权威 SQLite 数据显示，电子对抗无人机 `233916261297672230` 已与蓝方弹 `233927099560874007` 建立探测和压制连接，但目标方位约为 `89.5°`～`90.3°` 时，两路媒体方位始终约为 `118.6°`～`118.8°`，并与无人机机体航向完全一致。根因是 `smd_orient` 只在 OODA 调用瞬间执行一次定向，而每步被动场刷新又以平台姿态和模板偏角调用 `sense()`，随即覆盖脚本给出的绝对目标方向。

引擎修复将显式脚本定向保存为 `InstSensingMedia` 的运行态覆盖值，并在所有后续 `sense()` 刷新入口统一应用：

- 三类 ChaiScript `smd_orient` 重载和三类旧 ExprTK 对应入口在计算目标俯仰/方位后设置覆盖值；
- 周期刷新仍更新媒体中心位置、覆盖多边形和 H3 数据，但不再用平台航向覆盖已经建立的目标锁定方向；
- 媒体进入 `SLEEP`、回收或复用时清除覆盖值，避免旧目标方向泄漏给下一次实例化；
- 覆盖值使用读写锁保护，并拒绝非有限角度，方位统一归一化到 `[0, 360)`。

218 的测试数据还暴露了两项配置问题。新增 OODA 最初使用 `ooda_scene2_ew_blue_missile_suppression_state`，不符合引擎 `ooda_<数字>` 的脚本 ID 约定，运行态无法按 ID 查询和热更新；已改为唯一数字 ID `ooda_234235500000000001`。此外，脚本只比较事件携带的阵营字段；部分挂载实体事件的阵营元数据不完整时，多条并发事件可能先后争抢初始锁，导致波束短暂对准正确蓝方弹后又转向距离约 2 米的己方挂载弹。脚本现于 `system_other_agent()` 成功后再次比较 `detected._iffcode()` 与 `Agent._iffcode()`，使用实例权威阵营排除己方目标。上述两项属于 218 MongoDB 想定数据修正，不包含在引擎压缩包中，正式环境同步想定时必须一并迁移。

构建与部署结果：

- 使用 `TARGET_ARCH=amd64`、`BUILD_MODE=native`、`BUILD_PACKAGE_TARGETS=Release` 完成完整引擎构建，未生成 Debug；Release 包 SHA-256 为 `a7d8105a16160a0570ceffc8ac38933abdfa7c1131bcb3ccb31b4b376d9de8db`，包内 `libinstagent.so` SHA-256 为 `133a1cc1e79dbf165e765f664a1dfb480cf45ac257085555a78c1dfe5b49f2fa`；
- 218 测试镜像为 `core:runtime-agent-develop-orientlock-full-20260907`，镜像 ID 为 `sha256:c15799cd947144e6129bf9311be1a97b50e306ac3eb1ec75c29d7f2f94ac2835`；该镜像继承上一版完整镜像，只整体替换本次同一 Release 构建生成的引擎目录，继续保留已验证的 Core JAR 和前端；
- Compose 回退文件为 `/home/node1/lavic-runtime-agent-develop-fdc0169/compose.runtime-agent-develop-fdc0169.yml.before-orientlock-20260907`；Core 与静态引擎均使用新镜像，重启次数为 0，`7980`、`7981`、`7982`、`19088` 及运行时动态端口通过检查。

最终针对性验证使用想定 `sostep_233916276418924544` 的记录 `sr_234235724519530499`：

- 蓝方弹 `233927099560874007` 发射接口返回 200，运行速度更新为约 420 m/s；运行态查询确认 OODA `ooda_234235500000000001` 已激活并加载 30 行脚本；
- 连续 10 次、约 50 秒采样中，目标方位从 `91.466°` 连续变化到 `91.069°`，探测域与压制域每次均同步更新到相同方位，显示精度下误差约为 `0.000°`；
- 同期无人机机体航向保持在约 `118.6°`～`118.8°`，证明周期被动场刷新没有再覆盖目标锁定；
- 加入实例权威阵营过滤后，波束未再跳转到此前出现的 `237.395°` 己方挂载弹方向；停止想定后 Core 与静态引擎容器继续运行且重启次数均为 0。

该轮已完成“感知后探测/压制媒体持续对准敌方目标”的针对性验证。压制对导弹制导状态的业务效果仍应由页面继续观察，但定向链、周期保持和己方目标排除三项均已用运行态实测闭环。

### 5.15 H3 边界外溢导致未进入感知半径即转向（2026-09-07）

记录 `sr_234236301383393281` 中，电子对抗无人机 `233916261297672230` 与蓝方弹 `233927099560874007` 在仿真时刻 `249.2s` 建立了首条探测连接，当时 SQLite `sensingconnection.distab_` 为 `135508.81m`，而探测域配置半径仅为 `120000m`。后续距离 `135056.52m`到 `128392.99m` 的多条 `usage=8` 记录仍为有效，证明方向提前变化不是前端显示误差。

根因之一是感知扇区先转换为动态分辨率的 H3 覆盖格（本轮为 `res=6`）：H3 只适合做粗筛，但当前二次事件过滤 `InstSensingMedia::is_deal_event()` 仅检查高度符号，没有按实际距离与传感器半径做精确裁剪，因而覆盖多边形边界的六边形将范围外目标也发布为有效探测。

部署第一版精确半径门限后又发现第二个独立原因：`InstSensingMedia` 的绝对朝向覆盖属于单次运行状态，但 `from_json()` 复用媒体对象并加载下一轮仿真时，若恢复的工作模式不是 `SLEEP`，旧覆盖值不会被清除。于是新记录即使 120 km 外没有有效 detection，也可能继承上一轮 OODA 的目标方向。

修复包含三项：

- 引擎在 `Instagent::update_A_alpha_B_to_sensorcluster_input()` 发布 detection 连接前，使用事件 payload 中的 `PARAM_wave_direction_radius` 与精确 `m_distance` 复核。每个传感器—目标—媒体连接维护独立的精确半径状态：首次入界前丢弃 H3 的范围外候选且不产生 REMOVE tombstone；首次入界时把 H3 UPDATE 提升为 ADD；已入界目标离开精确半径时只发布一次 REMOVE。这样既不会提前建立连接，也不会因范围外伪 REMOVE 导致真正入界后的 UPDATE 被缓存层抑制；
- `InstSensingMedia::from_json()` 在加载运行实例前主动清除绝对朝向覆盖，与媒体休眠、回收和资源复用的清理语义保持一致，防止跨记录继承上一轮目标方向；
- 218 MongoDB 中 OODA `ooda_234235500000000001` 使用 `Agent.event.event_type == E_EVENT_MODE_REMOVE` 明确过滤 REMOVE。曾尝试使用 `event_type == 2.0` 和脚本侧 `abdist` 二次判断，但事件类型是脚本枚举，数字比较不能作为可靠守卫；距离边界由引擎唯一裁决，脚本只处理引擎发布的有效 ADD/UPDATE。

MongoDB 原 Agent 文档已备份到 `AgentRuntimeAgentBackups/AGENTKEY_233882289137373184_before_exact_range_20260907`。该 OODA 数据修正不会进入引擎压缩包，正式环境迁移想定时需与引擎修复一并同步。

构建与部署结果：

- 使用 `TARGET_ARCH=amd64`、`BUILD_MODE=native`、`BUILD_PACKAGE_TARGETS=Release` 完成完整引擎构建，未构建 Debug；Release 包 SHA-256 为 `2d717a0ab91586e949b200d16f6731b2d978135e34b98484f350fd14e8dab5df`，包内及 218 容器内 `libinstagent.so` SHA-256 均为 `48f803d6afe4f6db5eab67505044eac229f961df88f96a85c707b1cab13be6b8`；
- 218 测试镜像为 `core:runtime-agent-develop-exactrange-reset-full-20260907`，镜像 ID 为 `sha256:fa5f9b8410eb1f2c30eaec537b487172f7d8d7308c5efccac7ffa44cec6fde35`；Core 与静态引擎均使用该镜像，重启次数为 0；
- Compose 回退文件为 `/home/node1/lavic-runtime-agent-develop-fdc0169/compose.runtime-agent-develop-fdc0169.yml.before-exactrange-reset-20260907`，构建包保存在 `/home/node1/lavic-runtime-agent-develop-fdc0169/gaeactor_release_runtime-agent-develop_linux_amd64-exactrange-reset-20260907.tar.gz`。

最终一致性验证使用干净重启后的记录 `sr_234237224735789056`：

- 发射前无人机机体航向、探测媒体和压制媒体方位均为 `118.827°`；发射后目标距离从 `192539m` 降至 `187794m` 的 6 次连续采样中，两路媒体始终跟随机体约 `118.6°`～`118.8°`，没有继承上一轮方向，也没有提前对准目标；
- 蓝方弹 `233927099560874007` 发射接口返回 200，链路日志中的首条精确入界事件为距离 `119994.729m` 的 `detection_exact_radius_add`；SQLite 中同一首条 `usage=8` 有效连接为仿真时刻 `251.35s`、距离 `119994.73m` 的 ADD；
- SQL 检查 `bvalid IN (ADD, UPDATE) AND distab_ > 120000` 的结果为 `0`；首条 ADD 的媒体方位变为 `89.998°`，同期机体航向为 `118.606°`，证明朝向改变发生在精确入界事件到达时；
- 验证期间临时启用的 `LAVIC_OODA_CHAIN_FILE_LOG` 和逐行 flush 已在结束后从 Compose 移除并重建容器，218 当前恢复常规 Release 运行配置。

### 5.16 OODA 定向在目标离界后回退及固定角度偏差（2026-09-08）

记录 `sr_234237332385480704` 暴露了精确半径修复后的后续问题：电子对抗无人机 `233916261297672230` 对蓝方弹 `233927099560874007` 的最后一条有效探测 UPDATE 方位为 `89.878°`，目标离界后的 REMOVE 方位为反向的 `270.186°`；OODA 已正确忽略 REMOVE，但运行态的探测/压制媒体随后回退到模板/机体方向 `195.723°`，没有继续指向最后一次有效目标位置。

根因是显式定向状态的生命周期和数据模型均不完整：

- `set_workingmode(SLEEP)` 把短暂休眠错误地当成资源解绑并清除了定向覆盖；媒体随后恢复时只能使用模板/机体方向；
- `smd_orient(..., location, ...)` 只保存调用时算出的方位角。即使不清除，平台继续移动后固定角度也会逐渐偏离最后目标坐标。

修复后，位置型 `smd_orient` 保存最后一次有效目标经纬高，在每次被动场刷新时根据平台当前世界位置重新计算 pitch/azimuth；普通 SLEEP/resume 不再清除该目标锁定。只有加载新运行实例或媒体真正改绑到新运行身份时才清理目标坐标；显式角度型 `smd_orient` 仍保留原有固定角度语义。新目标到达时会直接覆盖旧目标坐标。

构建与部署结果：

- 使用 `TARGET_ARCH=amd64`、`BUILD_MODE=native`、`BUILD_PACKAGE_TARGETS=Release` 完成完整正式包构建，未构建 Debug；Release 包 SHA-256 为 `28eee612d0b2ebf98954eee91e5d2958e5790762f505fade7830ce322ce41c61`，包内及 218 两个容器内 `libinstagent.so` SHA-256 均为 `207dccc617cfeaf38bec7295751ef2231775c4a3d83caaf5c989bf2f7d942f52`；
- 218 测试镜像为 `core:runtime-agent-develop-targetlock-full-20260907`，镜像 ID 为 `sha256:e7fa2956272b57b54f1cb13f94c54ff937bd74d3ba75b623b405d1579ee0801f`；Core 与静态引擎均使用该镜像，重启次数为 0；
- Release 包保存在 `/home/node1/lavic-runtime-agent-develop-fdc0169/gaeactor_release_runtime-agent-develop_linux_amd64-targetlock-20260907.tar.gz`，本次部署前的 Compose 回退文件为 `/home/node1/lavic-runtime-agent-develop-fdc0169/compose.runtime-agent-develop-fdc0169.yml.before-targetlock-20260907`。

最终验证记录 `sr_234237786851926016`：

- 发射前目标约 196 km、尚未进入 120 km 探测半径时，两路媒体保持机体方向约 `118.82°`，没有提前转向；
- 入界后 SQLite 首条有效 detection ADD 位于 `119900.21m`，方位为 `89.909°`，120 km 外有效 ADD/UPDATE 数量为 0；
- 目标受压制并越过无人机后，探测域和压制域同步转向约 `298.96°`；目标再次离开 120 km 后，连续采样距离从 `147653m` 增至 `201303m`，两路媒体始终根据最后目标坐标重算到 `298.96°`～`299.02°`，与实时几何方位误差约为 `0.00°`，且明显不同于机体航向约 `118.6°`；
- 测试记录正常停止，动态 Hub 进程已退出，Core 与静态引擎容器继续运行且重启次数均为 0。

### 5.17 挂载弹离架后航向反转与单向爬升（2026-09-08）

防空反导想定中的东风-15 使用线性轨迹动力学。原运行样式只有“地面起点—50 km 高空终点”两个航路点，因此单向爬升来自已有轨迹数据本身；同时，挂载弹离架时引擎把运行样式的第一个航路点误当作实时目标点。由于离架世界位置包含挂载偏移，`move_onsite()` 随后将整条既有航路旋转到第一个航路点，造成导弹向轨迹反方向飞行。

本次按数据与引擎职责分离修复：

- 普通 `detach()` 只把预设航路平移到实际离架点，保留航路原有方向；只有调用方明确提供实时目标坐标时才旋转航路。`detach_to_location()` 仍按显式目标执行对准，不改变其原有业务语义；
- 线性和样条任务在初始速度为 0 时，姿态统一按“当前点到下一点”计算，修正首帧俯仰和方位反转；
- 运行样式加载保留航路点原有 `useExt` 模式。`useExt=0` 继续按轨迹几何推导姿态，不再因运行样式的默认速度/方位被强制升级为扩展姿态；只有明确使用 `useExt=1` 的点才补齐缺失的扩展字段，避免轨迹平滑点与原始点之间发生航向跳变；
- 218 上仅修改当前运行样式中该弹的 `LaunchingWpk`：从已有起终点派生中点，把原终点高度作为中点顶高，并让终点回到原起点高度，形成“上升—下降”的三点弹道。引擎源码没有想定 ID、实体 ID、坐标或高度常量。

218 数据变更已在 MongoDB 集合 `AgentRunningPatternBackups` 保存完整回退快照，备份键为 `pttn_231558595115929610_before_ballistic_arc_20260908`。修改范围仅限运行样式 `pttn_231558595115929610` 的运行实例 `231558595114750002`，没有修改公共 Agent 定义，因而不会把该想定参数扩散到其他想定。

构建与部署结果：

- 使用 `TARGET_ARCH=amd64`、`BUILD_MODE=native`、`BUILD_PACKAGE_TARGETS=Release` 完成正式包构建，没有构建 Debug 目标；Release 包 SHA-256 为 `9b80498be36ce109c893ef07c40c8ff9b40b4996223640097e6e0eccee0435ff`；
- 包内及 218 两个容器内 `gaeactor-hub` SHA-256 均为 `3a8f78a236c243bef66bd677e9b23b4955438aff7c706b6dd6f4643b73b94e93`，`libinstagent.so` SHA-256 均为 `e9bd9249c5ae5705f1248de5ce3ddd437d35192b234ec8f95f2ac79945afc0eb`；
- 218 测试镜像为 `core:runtime-agent-develop-trajectoryfix-v2-full-20260908`，镜像 ID 为 `sha256:27af9c1d638412229e4f73d05e257a90e18d4dfda09521f4ca31417318c0125c`；Core 与静态引擎均使用该镜像，重启次数均为 0；
- Release 包保存在 `/home/node1/lavic-runtime-agent-develop-fdc0169/gaeactor_release_runtime-agent-develop_linux_amd64-trajectoryfix-v2-20260908.tar.gz`；Compose 回退文件为 `/home/node1/lavic-runtime-agent-develop-fdc0169/compose.runtime-agent-develop-fdc0169.yml.before-trajectoryfix-v2-20260908`。

最终验证记录为 `sr_234238762966212608`：

- Hub 生成的 7 个平滑航路点全部保持 `useExt=0`，不再混入运行样式默认方位；
- 首段连续采样经度从 `119.834298` 增至 `119.968035`、纬度从 `25.338820` 降至 `24.314700`，高度从 `5743.76m` 升至 `48988.95m`；航向连续保持约 `173.26°`，俯仰约 `+20.64°`，没有向后飞；
- 顶点约 `49798.18m` 后，俯仰正常切换为约 `-20.64°`，航向仍连续保持约 `173.25°`，没有旧版本在首段约 `8°`、顶点约 `121°` 的跳变；
- 下降段高度持续降至 0，最终稳定在 `120.1256068366981, 23.10665440274068, 0`，速度归零；随后 23 次采样位置完全不变，没有回退到 `(0,0)` 或继续外推；
- 验证记录已通过停止接口正常关闭，动态端口回收成功；Core 和静态引擎容器继续运行且重启次数为 0。

## 6. 修改日志

- 2026-09-04：根据 218 大想定现场资源数据确认无界记录队列与重复完整 Agent 快照为主因。
- 2026-09-04：加入快照去重和 1 秒旁路采样。
- 2026-09-04：加入有界队列、分批写入、丢旧计数和安全退出。
- 2026-09-04：加入默认 4 GiB SQLite 配额及可配置保护参数。
- 2026-09-04：完成 amd64 native Release 构建并部署到 218 测试环境，基础服务检查通过，等待同规模想定运行验证。
- 2026-09-04：在记录背压恢复后进一步定位到 Hub 的缓存缺失 REMOVE 反向合成闭环。
- 2026-09-04：增加回波 REMOVE tombstone 幂等检查，缓存缺失 REMOVE 不再合成或反向发布。
- 2026-09-04：将 Hub 高频 GAEA-841 标准输出纳入 Release 编译开关，生产默认关闭。
- 2026-09-04：完成第二版 amd64 native Release 构建并部署到 218；同规模想定持续推进、感知查询连续、事件队列未再饱和，发射接口同步返回成功。
- 2026-09-05：确认发射指令处理约 97 ms，页面慢并非动作队列延迟，而是 Core 到 Hub 的数据流每约 120 秒被 Pong 检查误断开。
- 2026-09-05：关闭该数据源客户端不兼容的协议级 Ping 超时，新增回归测试，完成 JDK 11 生产 Jar 构建。
- 2026-09-05：部署 `core:runtime-agent-develop-wsfix-20260905` 到 218，仅重建 Core；入口 Jar 哈希与基础端口/HTTP 烟测通过。
- 2026-09-05：新记录连续接收 150 秒/426,399 帧无异常断链；发射接口 105 ms 返回、198 ms 时原始数据客户端收到脱离位置帧，但该结果尚未覆盖真实页面消费延迟。
- 2026-09-06：确认 Hub 动作执行及时，真实页面延迟来自约 2,756 帧/秒的 WebSocket 显示流和接近饱和的主线程。
- 2026-09-06：修正事件发送入口，确保 ADD/REMOVE 不被全局 UPDATE 门控丢弃；增加关系、SNR、感知显示的按键采样。
- 2026-09-06：增加全量位置显示 5 Hz 采样，内部仿真、感知、OODA 和动作频率不变。
- 2026-09-06：完成第二次 amd64 native Release 构建，部署 `core:runtime-agent-develop-wsflowfix2-20260906` 到 218。
- 2026-09-06：真实页面验证 99 实例持续更新、6 个感知/回波窗口无空窗、发射 API 7.9 ms、Vuex 252.3 ms 收到脱离，FPS 提升到 23。
- 2026-09-06：定位蓝方 `233927099560874007` 的目标发射请求缺少隐藏 `Location`，并与同秒 `libinstagent.so` 段错误、Hub 数据断链和端口关闭建立完整证据链。
- 2026-09-06：Hub 增加目标运行态 Location 补全及不可补全时的安全拒绝；Core 的普通/RSA PoiCmd 增加最低结构校验；补充 Core 回归测试和 218 验证标准。
- 2026-09-06：完成 amd64 native Release 的 Core、前端和完整引擎构建，部署镜像 `core:runtime-agent-develop-launchguard-full-20260906` 与前端 `index-CTVwJaJz.js` 到 218。
- 2026-09-06：使用 `sr_234225271001051136` 复测旧 targetId-only 请求，蓝方弹速度更新至 420；连续运行超过 13 分钟，动态端口、感知及目标信息持续推进且无新增段错误。
- 2026-09-06：记录原生部署约束：Hub 与其余 Release 引擎目录必须成套部署，不允许单文件增量覆盖。
- 2026-09-06：确认“启动后速度为 0”不是仿真停滞，而是挂载弹体的运行态快照返回自身配置速度；同一采样中 17 个实体持续移动，仿真倍率为 x1。
- 2026-09-06：统一挂载实体的运行态速度为父平台世界速度，前端运行树合并实时速度/有效位置，并增加运行树回归测试。
- 2026-09-06：完成非 Debug 的 amd64 native Release 引擎和前端生产构建，部署 `core:runtime-agent-develop-speedfix-20260906` 到 218 测试环境。
- 2026-09-06：新记录 `sr_234225982565429248` 中确认 x1 持续推进，父载机与挂载 FT-7B 返回同一实时速度，容器及动态端口稳定。
- 2026-09-06：用户页面再次启动后确认存在真实停滞，动态 Hub 于首步在 `TaskPackageBase::barycentric_interpolate_()` 因单航路点空插值向量而段错误。
- 2026-09-06：单航路点改用原始航路点输出位姿，并对空/长度不一致的插值向量增加保护。
- 2026-09-06：完成新的 amd64 native Release 全包并部署 `core:runtime-agent-develop-singlewpfix-20260906`；验证记录 `sr_234226306032197632` 中仿真、感知和目标时刻持续推进，未新增 Hub 段错误。
- 2026-09-06：确认前端运行态树已依赖 Core `/AgentRuntimeState`，但合并代码遗漏后端代理，404 后回退配置树导致页面速度持续显示 0。
- 2026-09-06：补齐按 `recordSig` 定位动态 Hub 的 Core 代理与结构化 JSON 返回契约，新增回归测试并构建 JDK 11 正式 Jar。
- 2026-09-06：部署 `core:runtime-agent-develop-runtimeproxy-20260906` 到 218；通过实际登录网关链路确认 44 个实体中 28 个返回非零实时速度，仿真、感知和目标记录持续推进。
- 2026-09-07：真实 Chrome 确认合并后的立即 watcher 在运行态变量初始化前执行，导致前端 setup 中止且主 WebSocket 未创建；同时发现位置路径缺失 `allInstance` 声明。
- 2026-09-07：提前初始化运行态异步状态、恢复 Vuex 实例 Map 引用，并改为本地清空位置告警状态；24 个针对性测试及生产构建通过。
- 2026-09-07：仅更新 218 前端并重建 `lavic_web`；部署后真实页面持续收到数据帧、FPS 恢复，权威运行态相隔 8 秒有 17 个实体位置变化，确认仿真和页面均正常推进。
- 2026-09-07：确认记录 `sr_234226440245514240` 在时刻 `4296.8` 的全局停滞来自 Core 未消费 Hub stderr：导弹离架动作和自定义动力学重连线程均阻塞在 Qt 同步日志输出。
- 2026-09-07：将 Gaeactor 启停子进程 stdout/stderr 合并后持续排空，增加 256 KiB stderr 洪泛回归测试；4 个针对性用例及 JDK 11 正式构建通过。
- 2026-09-07：部署 `core:runtime-agent-develop-stderrdrain-20260907` 到 218，仅重建 Core；JAR 哈希、Nacos 注册、Core API 与前端入口检查通过，等待新一轮长时间仿真和发射验收。
- 2026-09-07：确认蓝方导弹飞向 0,0 的原因是 M901 的 60 秒父级路径结束后不再返回运行态位置，离架入口把未初始化坐标写入临时路径首点；目标 Location 本身有效。
- 2026-09-07：离架前冻结有效世界位姿，增加子/父活动配置航点回退、坐标校验和安全拒绝，覆盖 `detach()` 与 `detach_to_location()` 两条路径。
- 2026-09-07：完成 amd64/native Release-only 全包构建并部署 `core:runtime-agent-develop-detachpose-full-20260907` 到 218；完整发动机哈希、Core API、前端入口及 Nacos 注册检查通过。
- 2026-09-07：使用记录 `sr_234227586215387136` 等待超过 60 秒后实发蓝方弹；载车运行态虽已退化为 0,0，离架逻辑仍回退到 `120.929875, 24.820725, 137`，弹体以 420 速度连续飞行，针对性回归通过。
- 2026-09-07：确认电子对抗无人机 OODA 与压制链实际已执行，异常指向源于目标弹路径结束后运行态位置回落 `(0,0)`，并用实时传感器方位与地理原点方位一致性完成反证。
- 2026-09-07：线性/样条路径完成后钳制到终点，Instagent 跨动力学资源释放保留末次有效世界位姿，OODA `smd_orient` 增加无效目标坐标保护；等待 Release-only 构建和 218 实测补录。
- 2026-09-07：完成 amd64/native Release-only 全包构建并部署 `core:runtime-agent-develop-finalpose-full-20260907` 到 218；Core/静态引擎使用同一完整引擎包，基础烟测通过。
- 2026-09-07：在记录 `sr_234234654333530112` 验证路径结束后的 M901 与挂载弹连续保持末端坐标；实发后导弹以 420 m/s 正常运动，OODA 产生 247 条探测和 205 条压制记录，相关目标坐标均未出现 `(0,0)`。
- 2026-09-07：确认被动场周期刷新会用无人机航向覆盖 `smd_orient` 的目标方向；为感知媒体增加线程安全的显式定向保持，并在休眠、回收和复用时清除。
- 2026-09-07：修正 218 新增 OODA 的非数字脚本 ID，并增加基于目标实例权威 `iffcode` 的同阵营过滤，避免并发初始事件把锁定转向己方挂载弹。
- 2026-09-07：完成 amd64/native Release-only 全包构建并部署 `core:runtime-agent-develop-orientlock-full-20260907`；记录 `sr_234235724519530499` 连续 10 次采样中探测域和压制域均以约 0° 误差持续跟踪蓝方弹。
- 2026-09-07：确认 H3 `res=6` 感知粗筛在 120 km 实际半径外约 15.5 km 提前产生有效 detection，并确认媒体对象复用会泄漏上一轮绝对朝向；增加状态化精确半径 ADD/UPDATE/REMOVE 生命周期、加载时朝向清理及 OODA 枚举 REMOVE 守卫；记录 `sr_234237224735789056` 验证发射后 187 km 外保持机体航向、首条 ADD 位于 119994.73 m、120 km 外有效 detection 为 0。
- 2026-09-08：确认目标离界后媒体的短暂 SLEEP 清理了显式定向，恢复时回退到模板/机体方向；将位置型 `smd_orient` 改为持有最后目标坐标并随平台当前位置持续重算，普通休眠恢复不再丢失目标锁定。
- 2026-09-08：完成 amd64/native Release-only 全包构建并部署 `core:runtime-agent-develop-targetlock-full-20260907`；记录 `sr_234237786851926016` 验证 120 km 外不提前转向、入界后对准目标、再次离界至 201 km 仍以约 0° 误差对准最后目标坐标。
- 2026-09-08：修复挂载弹离架时把预设航路首点误作实时目标所导致的整条航路反转，并统一线性/样条首帧姿态方向；普通离架保留预设航路方向，只有显式目标才执行旋转对准。
- 2026-09-08：保留航路点 `useExt` 的数据语义，禁止运行样式默认方位把几何姿态航路强制改为扩展姿态；调整 218 当前运行样式为数据驱动的三点弹道并保存 MongoDB 回退快照，代码中没有想定专用常量。
- 2026-09-08：完成 amd64/native Release-only 全包构建并部署 `core:runtime-agent-develop-trajectoryfix-v2-full-20260908`；记录 `sr_234238762966212608` 验证东风-15 正向飞行、约 50 km 顶点后下降、全程航向连续并稳定落地。
