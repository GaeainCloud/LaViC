# GAEA-841 Remove Debug Log

结论性复盘、完整链路和后续验收方法见 `GAEA-841-remove-debug-summary.md`。本文保留逐轮
取证、修改、构建部署和运行验证记录。

## 2026-08-12 回波 remove 未收敛

### 用户反馈

- 回波移除仍未解决，当前问题没有收敛。
- 后续每次修改都必须记录对应的调试链路、验证命令和结果。

### 本轮记录规则

- 每个代码改动前先记录调试证据和判断。
- 每个代码改动后记录受影响文件、改动原因、验证命令和验证结果。
- 不把关系线、回波、航线/轨迹混为同一类清理对象；每条链路单独验证。

### 已知事故记录

- 前端关系线 remove 修复时，清理逻辑曾误覆盖 `_dashedLine`、`_prediction`、`_DashedFERLine` 航线/预测线 primitive。
- 已收窄为只在明确 relation remove 时删除关系线；域清理不再匹配航线/预测线关键字。
- 该事故说明：前端兜底清理必须按数据类型和 ID 结构限定，不能用宽泛关键字扫描全 primitive 集合。

### 调试链路 1：确认当前运行 record 与回波输出状态

命令：

```bash
docker exec lavic-dev-mongo mongosh --quiet -u lavic -p "$MONGO_APP_PASSWORD" --authenticationDatabase lavic lavic --eval 'db.DoeInstanceConnect.find({}, {_id:1, recordSig:1, status:1, ports:1, recordName:1, scenarioName:1}).toArray()'
```

结果：

- 当前 running record 是 `sr_233932026694795266`。
- 旧 record `sr_233931230975688705` 已不是 core 认可的 running record，直连 WebSocket 返回 `1008 record not running`。
- 当前端口映射：hub HTTP `30001`，hub WebSocket `30002`，manager HTTP `30005`。

命令：

```bash
curl -fsS http://127.0.0.1:30005/getSensingInfos
```

结果：

- 当前运行 manager 缓存里仍有 `frq_usg:1` 的回波 sensing connection，且 `bvalid:true`。
- 静态 manager `19089/getSensingInfos` 为空；残留发生在当前场景进程，不是静态 manager。

命令：

```bash
node <inline websocket decode script> # ws://127.0.0.1:7982/connect/sr_233932026694795266, 8s
```

结果：

- 8 秒内共收到 1927 帧。
- `0x07` 感知域位置帧 249 个，其中 usage `1` 回波 39 个，全部 polygon 非空，空 polygon 为 0。
- `0x17` 关系帧 33 个，全部 usage `1` 且 `refershtype=3 UPDATE`，没有 `REMOVE`。
- 结论：当前“回波不消失”的主证据是后端仍持续输出回波 update；前端没有收到可执行的回波 remove。

### 调试链路 2：前端回波显示链路

代码位置：

- `LaViC3DWEB/src/views/socketRequest.vue`
- `LaViC3DWEB/public/js/analyProto.js`
- `LaViC3DWEB/src/assets/js/workers/handleAgentPosWorker.js`

结论：

- 回波是感知域 usage `1`，primitive ID 为 `uildsrc + '_' + uilddst + 'ECHOSENSE'`。
- 3D 感知域只对 usage `8` 检测域启用，回波当前只走 2D primitive。
- `msg_transentityhexidxdata` 没有 `refershtype/bvalid` 字段，前端只能用 `polygonlist.length === 0` 表达感知域 remove。
- 当前前端对空 polygon 有删除分支，但该分支只在收到空 polygon 后生效；本轮抓流没有收到空回波 polygon。

### 调试链路 3：后端回波生成链路

代码位置：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`
- `GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionChannels.cpp`

结论：

- `deal_transmitDataCallback` 中，`ECHOSENSE` 事件不会发给 sensor 侧，只发给 entity 侧。
- 检测事件触发 entity 侧 OODA 后，`trigger_smd_update_by_ooda` 让目标 agent 生成直连回波事件。
- 回波事件 remove 依赖 `m_echosenseevents` 缓存命中；未命中时不会生成回波 remove。
- 本轮抓流看到回波 update 持续输出，说明当前运行状态至少没有触发回波 remove 分支。

### 调试链路 4：回波面删除信号缺口

时间：`2026-08-12 00:31:02 CST`

命令：

```bash
rg -n "deal_sense_update_immediately|generate_echo_event_dy_event|m_echosenseevents|transmitSensorData|E_EVENT_MODE_REMOVE" GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp
sed -n '4621,4895p' GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp
sed -n '938,1065p' GaeactorEngineDynaModex/dyniel/gaeactor-hub/transmittool.cpp
```

观察：

- `transmitSensorData` 支持空 `HEXIDX_ARRAY()` 与空 `polygon`，会把数量写为 0 并正常发布。
- `deal_sense_update_immediately` 在直连回波 remove 分支只调用 `generate_echo_event_dy_event` 生成事件/关系 remove。
- 同一分支没有同步发送 usage `1` 的空 polygon，因此前端回波 primitive 没有可靠删除信号。
- remove 之后函数末尾仍可能因为 `smd->polygon()` 非空继续发送非空回波 polygon，导致即便短暂删除也会被同一轮 update 重新绘制。

判断：

- 本轮后端修复必须把“回波事件 remove”和“回波面空 polygon remove”绑定起来。
- 为避免误删同一回波感知器上的其他有效事件，只有同一目标 agent、同一回波 sensing media 的 `m_echosenseevents` 已无剩余事件时，才发送空 polygon。
- 当前前端已有 `polygonInfo` 空 polygon 删除分支，但 worker 消息会先进 `domainDirtyKeys` 待渲染队列；补一层“收到空 polygon 立即删”的保险，避免被帧限流延迟或旧队列重绘。

### 修改记录 1：后端直连回波 remove 发空 polygon

文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`

改动：

- `deal_sense_update_immediately` 在 `E_EVENT_MODE_REMOVE` 分支中，缓存命中时删除对应 `m_echosenseevents` 项；缓存未命中时也生成一次幂等的回波 remove 事件，避免旧关系/SensingGraph 因缓存缺失无法删除。
- 删除缓存后扫描同一目标 agent、同一回波 sensing media 是否还有剩余回波事件；没有剩余时调用 `transmitSensorData(..., HEXIDX_ARRAY(), empty polygon, usage=ECHOSENSE)` 发送空 polygon。
- 空 polygon 已发送时把本轮 `bDeal` 压为 `false`，避免同一轮函数末尾继续用 `smd->polygon()` 的非空数据把回波面重画回来。

预期验证：

- 重新编译并部署 engine 后，触发回波消失场景时，WebSocket `0x07` usage `1` 应出现 `polygonlist.length === 0`。
- 同一条件下 `0x17` usage `1` 应出现 `refershtype=2 REMOVE`，或至少不再持续只有 `refershtype=3 UPDATE`。

### 修改记录 2：前端空回波 polygon 即时删除

文件：

- `LaViC3DWEB/src/views/socketRequest.vue`

改动：

- `purgeDomainCacheByBaseId` 改为删除所有匹配同一 primitive base id 的待绘制缓存，并清理 `domainRenderTimestamps`。
- 新增 `removeDomainPolygonImmediately`，按精确 primitive id 删除 `baseId` 与 `baseId + '_3D_Sensor'`。
- worker 收到 `polygonPosition.polygonArray.length === 0` 时，不再进入 `domainMapData/domainDirtyKeys` 待渲染队列，而是立即删除对应感知域 primitive。

安全边界：

- 删除 key 由 `buildDomainPrimitiveBaseId(domainData)` 生成，只作用于 `uildsrc_uilddst + usageName`。
- 本次没有新增 `_dashedLine`、`_prediction`、`_DashedFERLine` 等航线/预测线匹配。

### 验证记录 1：前端构建

命令：

```bash
cd LaViC3DWEB
npm run build
```

结果：

- 通过，Vite 输出 `✓ built in 47.24s`。
- 构建期间仍有既有字体资源、worker 路径、`sql.js` browser externalized、large chunk warning；未出现本次回波 remove 改动导致的编译错误。

### 验证记录 2：engine Release 编译

命令：

```bash
cd LaViCDeploy
BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh
```

结果：

- 通过，脚本输出 `Engine packages built for TARGET_ARCH=amd64 BUILD_MODE=native.`。
- 产物目录：`/home/node2/LaViC-Mono/gaeactor-build/dist`。
- 生成包：`gaeactor_release_develop_linux_amd64.tar.gz`、`gaeactor_release_develop.tar.gz`。
- 编译 `agentdatadriver.cpp` 期间只有既有 Qt deprecated / macro redefine / link library version warning，未出现本次改动导致的 C++ error。

部署注意：

- 当前运行中的场景进程 `sr_233932026694795266` 已经启动，仍使用启动时加载的旧 engine 文件。
- 静态 engine 重部署后，新启动或重启的场景进程才会加载本轮新二进制。

### 调试链路 5：静态部署影响当前运行场景

命令：

```bash
STATIC_GAEACTOR_STABILITY_SECONDS=5 ./scripts/dev/redeploy-static-engine.sh
ps -p 1907440,2248623 -o pid,lstart,etime,comm,args
ls -l /proc/1907440/exe /proc/2248623/exe
```

结果：

- 静态 engine 重部署通过，脚本输出 `Smoke checks passed.` 和 `[OK] static gaeactor redeployed`。
- 当前运行场景 `sr_233932026694795266` 的 `gaeactor-hub` pid `1907440` 启动于 `2026-08-11 23:56:03 CST`，早于本轮编译部署。
- 新 static `gaeactor-hub` pid `2248623` 启动于 `2026-08-12 00:46:20 CST`。
- `/proc/1907440/exe` 指向 `gaeactor-hub (deleted)`，说明当前运行场景仍在执行已被部署替换的旧二进制。
- 重部署日志中 `reclaiming static runtime pids` 包含当前场景的 `gaeactor-environment-service` pid；部署脚本把无参数的 environment-service 误归为 static 进程。

判断：

- 当前画面还没收敛不能作为本轮后端修复无效的证据，因为当前场景没有重启加载新二进制。
- `redeploy-static-engine.sh` 的 static pid 过滤需要收窄：`gaeactor-environment-service` 只能在父进程链属于 `run_group_cmd.sh static` 时才允许回收。
- `common.sh` 中 static 清理 MPAR/SAR 的兜底也需要避免按 runtime 目录误杀其他运行 record 的进程。

### 修改记录 3：收窄静态部署进程回收范围

文件：

- `LaViCDeploy/scripts/dev/redeploy-static-engine.sh`
- `LaViCDeploy/scripts/dev/common.sh`

改动：

- `redeploy-static-engine.sh` 的 `list_static_pids` 不再无条件匹配所有 `gaeactor-environment-service`。
- 新增父进程链判断：只有进程祖先属于 `run_group_cmd.sh static` 时，才把无参数 `gaeactor-environment-service` 归入 static 回收集合。
- `common.sh` 中 static MPAR/SAR 清理兜底改为只清理命令行或父进程链属于 static group 的进程，不再按 runtime 目录泛化清理。

验证命令：

```bash
bash -n LaViCDeploy/scripts/dev/common.sh
bash -n LaViCDeploy/scripts/dev/redeploy-static-engine.sh
STATIC_GAEACTOR_STABILITY_SECONDS=5 ./scripts/dev/redeploy-static-engine.sh
```

结果：

- 两个脚本语法检查通过。
- 修复后 static 回收列表为 `2248339 2248353 2248355 2248402 2248404 2248619 2248620 2248621 2248622 2248623 2248625`，未包含当前 record 的 `1907xxx` 进程。
- 静态重部署通过，脚本内 smoke 输出 `Smoke checks passed.`。

### 验证记录 3：finish-check

命令：

```bash
./LaViCDeploy/scripts/dev/finish-check.sh --scope changed
```

结果：

- 第一次失败：新建 `docs/GAEA-841-remove-debug-log.md` 仍是 untracked。
- 处理：只执行 `git add docs/GAEA-841-remove-debug-log.md`，没有批量暂存其他既有脏文件。
- 第二次通过：`Finish check passed with tracked changes present.`。

当前限制：

- 当前 running record `sr_233932026694795266` 没有重启，仍在执行旧的 `(deleted)` `gaeactor-hub` 二进制；因此当前画面不能验证本轮后端回波 remove 修复。
- 要验证回波 remove 是否收敛，需要停止当前 record 并重新启动一次场景，让新的 engine 二进制进入业务场景进程。

## 2026-08-12 01:34-01:45 CST 迭代记录

### 调试链路 6：确认当前 record 与抓取 WebSocket 回波流

命令：

```bash
docker exec lavic-dev-mongo mongosh --quiet -u lavic -p "$MONGO_APP_PASSWORD" --authenticationDatabase lavic lavic --eval 'db.DoeInstanceConnect.find({}, {_id:1, recordSig:1, status:1, ports:1, recordName:1, scenarioName:1, updateTime:1, createTime:1}).sort({_id:-1}).limit(10).toArray()'
ps -eo pid,ppid,stat,lstart,etime,pcpu,pmem,comm,args | rg 'sr_|static 0\.0\.0\.0 19088|gaeactor-hub|gaeactor-hub-ma|gaeactor-enviro'
ls -l /proc/2402234/exe /proc/2402089/exe
```

结果：

- 当前 running record 为 `sr_233932706820194306`，场景为 `森林防火德清目标想定（精细化飞行器控制）_副本（1）`。
- 当前业务 `gaeactor-hub` pid `2402234` 启动于 `2026-08-12 01:22:32 CST`。
- `/proc/2402234/exe` 指向 `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/gaeactor-hub`，不再是 `(deleted)` 旧二进制。
- 当前 record 启动时间晚于上一轮 static engine 部署时间 `2026-08-12 00:52:32 CST`，因此本轮抓包可作为新二进制运行态证据。

WebSocket 抓包：

```bash
node --input-type=module <<'NODE'
// 使用 LaViC3DWEB/public/proto 解码 ws://127.0.0.1:7982/connect/sr_233932706820194306，统计 30 秒 0x07/0x10/0x17 帧。
NODE
```

结果：

- 捕获时长：`30006ms`。
- 总帧数：`6766`。
- 感知域 0x07：`828`。
- `PARAM_wave_usage=1` 回波非空 polygon：`38`。
- `PARAM_wave_usage=1` 回波空 polygon：`0`。
- 事件 0x10：`600`，其中 remove `0`，add `0`，update `658`。
- 关系 0x17：`0`。
- 回波 key 只有两个，均持续非空：
  - `233169447719174208=>15379228592341697944:1`，`polygonlist=32`，`modsig=16441342535340417938`。
  - `233169447719174210=>15605990869776536866:1`，`polygonlist=32`，`modsig=6757815605162077295`。

HTTP 当前 sensing info：

```bash
curl -sS http://127.0.0.1:30005/getSensingInfos
```

结果：

- 当前运行态仍有 `frq_usg:1` 回波有效项，`bvalid:true`。
- 与 WebSocket 统计一致：本轮观察窗口内后端仍在持续发送非空回波域，没有发送清空域。

判断：

- 当前问题已经不是“当前 record 没加载新二进制”；这一点已排除。
- 本轮 30 秒证据中没有后端 remove 事件，也没有空回波域帧，因此不能证明上一轮 `E_EVENT_MODE_REMOVE` 分支执行失败；它说明当前回波还处于后端认为有效的状态。
- 仍需处理一个确定风险：前端 worker 并行解析和下一帧绘制之间没有感知域 remove tombstone。只要空回波域与旧非空 update 乱序到达，旧 update 仍会重建同一个 primitive，表现为 remove 不稳定。

### 修改记录 4：感知域 remove tombstone，阻止旧非空回波复活

文件：

- `LaViC3DWEB/src/views/socketRequest.vue`

改动：

- 新增 `domainRemovedAt`，按 `buildDomainPrimitiveBaseId(domainData)` 记录精确感知域 tombstone。
- 新增 `getDomainMessageTime`，优先使用 `PARAM_sim_timestamp`，其次使用 `PARAM_timestamp`。
- 空 `polygonArray` 到达时调用 `markDomainRemoved`，再立即删除 `baseId` 与 `baseId + '_3D_Sensor'`。
- 非空感知域入队前调用 `shouldIgnoreRemovedDomainMessage`：如果消息时间戳不晚于 remove tombstone，则丢弃并清理待绘制缓存。
- `updateDomainPolygonPosition` 出队绘制前再次检查 tombstone，防止已入队的旧帧在下一帧复活。
- tombstone TTL 为 `30000ms`，无时间戳兜底抑制窗口为 `5000ms`。
- 删除缓存时同步清理 `domainLastActiveAt`，避免刚 remove 的回波域又被活跃标记保留。

安全边界：

- 删除和抑制 key 均由 `buildDomainPrimitiveBaseId` 生成，只作用于同一 `src/dst/usage` 感知域。
- 没有新增 `_dashedLine`、`_prediction`、`_DashedFERLine`、关系线 suffix 等航线/预测线匹配。
- 非空新消息如果时间戳晚于 tombstone，会自动解除 tombstone 并正常绘制，避免永久屏蔽真实新回波。

### 验证记录 4：前端构建

命令：

```bash
cd LaViC3DWEB
npm run build
```

结果：

- 通过，Vite 输出 `✓ built in 47.16s`。
- 构建期间仍有既有字体资源、worker 路径、`sql.js` browser externalized、protobuf/loaders eval/export、large chunk warning。
- 未出现本次 `domainRemovedAt` / tombstone 改动导致的语法或打包错误。

### 调试链路 7：90 秒 WebSocket 长抓包

命令：

```bash
CAPTURE_MS=90000 node --input-type=module <<'NODE'
// 使用 LaViC3DWEB/public/proto 解码 ws://127.0.0.1:7982/connect/sr_233932706820194306，统计 90 秒回波 empty/remove。
NODE
```

结果：

- 捕获时长：`90010ms`。
- 总帧数：`21154`。
- 感知域 0x07：`2693`。
- `PARAM_wave_usage=1` 回波非空 polygon：`333`。
- `PARAM_wave_usage=1` 回波空 polygon：`0`。
- 关系 0x17：`236`，其中 usage=1 remove：`0`。
- 事件 0x10：`2032`，其中 remove `0`，add `0`，update `1861`。
- 两个回波 key 全程持续非空，没有 empty/non-empty 转换：
  - `233169447719174210=>15605990869776536866:1`，非空 `144` 次，空 `0` 次。
  - `233169447719174208=>15379228592341697944:1`，非空 `189` 次，空 `0` 次。

判断：

- 当前 90 秒窗口内，后端仍没有进入 remove 分支，也没有向前端发送空回波域。
- `sensorcluster_direct` 对 invalid echosense connection 会发布 `updateTargetInfoList(..., false)`，因此如果这两个目标进入 invalid list，理论上应看到 remove 语义；当前没有看到，说明这两个目标在 sensorcluster 当前判定中仍处于 valid list，或 remove 触发点尚未到达。
- 本轮前端 tombstone 修复解决的是“remove 到达后旧 update 复活”的不稳定路径；它不能删除后端持续判定有效并持续发送的新非空回波。

### 验证记录 5：diff 检查与 LaViC smoke

命令：

```bash
git diff --check -- LaViC3DWEB/src/views/socketRequest.vue docs/GAEA-841-remove-debug-log.md
cd LaViCDeploy
./scripts/dev/smoke.sh
```

结果：

- `git diff --check` 通过，没有 whitespace error。
- smoke 通过：
  - mongo `127.0.0.1:27018`
  - nacos `127.0.0.1:8849`
  - minio `127.0.0.1:9000`
  - neo4j http/bolt `7474/7687`
  - lavic-gateway/user/core `7980/7981/7982`
  - static gaeactor hub/manager `19088/19089`
- 脚本输出 `Smoke checks passed.`。

## 2026-08-12 02:05 CST 迭代：新运行记录仍无 remove/empty 证据

触发原因：

- 用户反馈“回波移除还是没有稳定”，要求持续迭代调试，每次记录日志和问题分析，直到问题收敛。

当前运行态：

- 当前 record：`sr_233932929444675585`。
- 场景：`森林防火德清目标想定（精细化飞行器控制）_副本（1）`。
- record 进程启动时间：`2026-08-12 01:50:50/51 CST`。
- `gaeactor-hub` pid：`2567700`，`SensorClusterService` pid：`2567703`。
- `/proc/2567700/exe` 与 `/proc/2567703/exe` 均指向 `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/...`，不是 `(deleted)`。

WebSocket 60 秒抓包：

```bash
CAPTURE_MS=60000 node --input-type=module <<'NODE'
// 使用 LaViC3DWEB/public/proto 解码 ws://127.0.0.1:7982/connect/sr_233932929444675585。
NODE
```

结果：

- 捕获时长：`60008ms`。
- 总帧数：`13647`。
- 感知域 0x07：`1688`。
- `PARAM_wave_usage=1` 回波非空 polygon：`108`。
- `PARAM_wave_usage=1` 回波空 polygon：`0`。
- 关系 0x17：`34`，全部为 refresh type `3`，其中 usage=1 remove：`0`。
- 事件 0x10：`1232`，其中 remove `0`，add `0`，update `2301`。
- 两个回波 key 全程持续非空，没有 empty/non-empty 转换：
  - `233169447719174210=>15527814270644809645:1`，非空 `69` 次，空 `0` 次，`modsig=3514185478509915094`。
  - `233169447719174208=>7885492651833878098:1`，非空 `39` 次，空 `0` 次，`modsig=16028281208609264780`。

HTTP `getSensingInfos`：

- `frq_usg=1` 当前仍有两个有效回波项，均为 `bvalid:true`：
  - `bid=233169447719174202`，`agnt_aid=233169447719174208`，`distab=170.4829`，`timestamp=769300`，`modsig=16028281208609264780`。
  - `bid=233169447719174205`，`agnt_aid=233169447719174210`，`distab=1243.6926`，`timestamp=750000`，`modsig=3514185478509915094`。
- 对应基础感知 `frq_usg=8` 也仍为 `bvalid:true`，说明后端仍在判定基础探测有效。

本轮问题分析：

- 当前运行记录已经加载新部署的二进制，排除旧二进制未生效。
- 60 秒窗口内后端仍持续发送回波非空 polygon，且没有任何 remove/empty 信号；前端 tombstone 修复只能防止 remove 到达后的旧 update 复活，不能删除后端持续发送的新非空回波。
- 下一步需要继续追后端 remove 生成链路，重点检查 `sensorcluster_direct` 的 invalid echosense 发布、`updateTargetInfoList(..., false)` 到 `ConnectionChannels`/`ConnectionGraph`，以及增量模式下 `sweep_stale_events()` 是否真正生成 usage=1 remove。

### 调试链路 8：定位有效回波被干扰/压制时的静默残留路径

代码检查：

- `sensorcluster_direct::sense_target_route()` 对 `echosense_conn_list_valid` 逐项处理。
- 如果存在干扰或压制连接，并且 `jsr > 10.0`，当前代码直接 `continue`。
- 这个 `continue` 只是不再发布当前 valid target update；它没有发布 `updateTargetInfoList(..., false)`。
- 因此旧 target info、旧回波 SMD 和前端旧 polygon 都没有可靠 remove 触发，表现为“该移除时不移除”。
- 原本 `echosense_conn_list_invalid` 分支会发布 invalid，但它只覆盖底层连接本身 invalid；不覆盖“valid 连接被干扰/压制判定无效”的路径。

判断：

- 这是独立于前端 tombstone 的后端入口缺口。
- 如果目标被高 JSR 干扰/压制，只停止 valid update 会留下旧回波；必须把该目标转入同一条 invalid 发布链路。

### 修改记录 5：高 JSR 干扰/压制显式发布 invalid，直连队列保留回波 remove

文件：

- `GaeactorEngineDynaModex/dyniel/sensorcluster-plugins/sensorcluster_direct/sensorcluster_direct.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`

改动：

- `sensorcluster_direct` 新增 `publish_invalid_echosense_target` 局部函数，统一发布 `updateTargetInfoList(..., false)`。
- `echosense_conn_list_valid` 中 `interference_jsr > 10.0` 和 `suppression_jsr > 10.0` 不再静默 `continue`，而是先发布 invalid，再跳过 valid update。
- 原 `echosense_conn_list_invalid` 分支复用同一 invalid 发布函数，避免 invalid timestamp/extras 清理逻辑分叉。
- invalid 发布新增低频日志：`[GAEA-841][sensorcluster_direct] invalid_echosense reason=...`，记录 reason、target、modsig、handling、sim、jsr。
- `driverpool` 新增 `is_echo_remove_event`，直连回波事件队列背压丢弃时保留 `PARAM_wave_usage=ECHOSENSE` 且 `eventType=REMOVE` 的事件。
- 队列保留新增日志：`[GAEA-841][direct_queue] preserve_echo_remove...` 和 `preserve_incoming_echo_remove...`。
- `agentdatadriver` 新增回波 remove 链路日志：
  - `echo_remove`：记录 remove 是否生成、同一 SMD 是否还有剩余回波事件。
  - `echo_remove_clear_polygon`：记录 remove 绑定空 polygon 的时刻。
  - `clear_invalid_echo_smd` / `generate_echo_event_remove`：记录 OODA 回收 SMD 后的清理入口。

预期效果：

- 高 JSR 干扰/压制时，后端会先把旧回波 target 发布为 invalid，后续触发回波 remove/空 polygon 链路。
- 直连回波事件队列背压时，remove 不再被低价值 update 挤掉。
- 如果部署后仍不收敛，可以通过上述 `[GAEA-841]` 日志判断 remove 是没生成、被队列保护、已进入 agent 清理，还是已发空 polygon 但前端未消费。

验证：

- `git diff --check -- GaeactorEngineDynaModex/dyniel/sensorcluster-plugins/sensorcluster_direct/sensorcluster_direct.cpp GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.cpp GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp docs/GAEA-841-remove-debug-log.md` 通过。

### 构建记录 3：Release engine 重新编译

时间：`2026-08-12 02:21:05 CST`

命令：

```bash
cd LaViCDeploy
BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh
```

结果：

- 构建退出码：`0`。
- `gaeactor-hub`、`SensorClusterService`、`libsensorcluster_direct.so` 均已完成 Release 构建并安装。
- 产物：
  - `gaeactor-build/dist/gaeactor_release_develop_linux_amd64.tar.gz`
  - `gaeactor-build/dist/gaeactor_release_develop.tar.gz`
- 构建期间仍出现既有链接/依赖提示，例如 `libssl.so.3` 与 `libssl.so.1.1`、`libhdf5.so.310` 与 `libhdf5.so.103` 的 warning，以及 runtime staging 的 unresolved report；本次脚本未因此失败。

下一步：

- 部署新 Release 包到静态 engine runtime。
- 部署后检查当前运行想定进程是否仍指向旧 runtime inode；如果仍是旧进程，必须重启想定才能验证本轮后端修复。

### 部署记录 3：静态 engine runtime 重新部署

时间：`2026-08-12 02:21-02:22 CST`

命令：

```bash
cd LaViCDeploy
STATIC_GAEACTOR_STABILITY_SECONDS=5 ./scripts/dev/redeploy-static-engine.sh
```

结果：

- 部署退出码：`0`。
- static 组旧进程已回收，static 组重新启动成功。
- 新进程：
  - `gaeactor-hub`：`2788816`
  - `SensorClusterService`：`2788820`
- redeploy 内置 smoke 全部通过：
  - mongo、nacos、minio、neo4j、lavic-gateway、lavic-user、lavic-core、static-gaeactor-hub、static-gaeactor-manager。
- runtime 文件时间戳：
  - `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/gaeactor-hub`：`2026-08-12 02:17:53 +0800`
  - `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/SensorClusterService`：`2026-08-12 02:17:53 +0800`
  - `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/apps/DynaModex/sensorcluster/plugins/libsensorcluster_direct.so`：`2026-08-12 02:17:53 +0800`
- 部署前观测到的当前想定进程 `2567700/2567703` 在部署后已经不存在；因此当前没有继续指向旧 inode 的想定进程。

验证影响：

- static runtime 已经换成新包。
- 如果前端页面仍停留在旧运行记录，必须重新启动想定/记录后才能验证本轮后端 `invalid_echosense` 和 `echo_remove` 链路。

### 验证记录 4：重启同一想定后回波仍持续 valid

时间：`2026-08-12 02:27-02:38 CST`

启动命令：

```bash
curl -sS -X POST http://127.0.0.1:7982/startSimulation \
  -H 'Content-Type: application/json' \
  -H 'X-UserId: 229023529002975232' \
  --data '{"simulationId":"sostep_233169447725072385","startType":"simulation"}'
```

结果：

- 新 record：`sr_233933215383224322`。
- 场景进程已加载新 runtime：
  - `gaeactor-hub`：`2817964`
  - `SensorClusterService`：`2817967`
  - `/proc/<pid>/exe` 指向 `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/...`，文件时间为 `2026-08-12 02:27:13 +0800`。

WebSocket 60 秒抓流：

```text
recordSig=sr_233933215383224322
frames=13880
0x07 polygonFrames=1740
usage=1 echo non-empty=160 empty=0
relation usage=1 REMOVE=0
event usage=1 REMOVE=0
```

回波 key：

- `233169447719174210=>2922073181520212090:1:13106228903078131453`：`nonEmpty=87`，`empty=0`。
- `233169447719174208=>12099727847571674330:1:10286127598836875184`：`nonEmpty=73`，`empty=0`。

HTTP 当前 manager 缓存：

```bash
curl -sS http://127.0.0.1:30005/getSensingInfos
curl -sS http://127.0.0.1:30005/getTargetInfos
```

结果：

- `getSensingInfos` 中 usage `1` 仍有 2 条 `bvalid:true`：
  - `233169447719174208 -> 233169447719174202`，`modsig=10286127598836875184`。
  - `233169447719174210 -> 233169447719174205`，`modsig=13106228903078131453`。
- `getTargetInfos` 中两个回波 target 都是 `bvalid:true`，`lifespan_ms=2000`，且 `update_timestamp` 持续刷新。

SQLite debug DB：

```bash
python3 - <<'PY'
import sqlite3, glob
record='sr_233933215383224322'
path=glob.glob(f'LaViCDeploy/.dev/runtime/gaeactor/**/{record}/debugdata/gaeactor_data.db', recursive=True)[0]
conn=sqlite3.connect(f'file:{path}?mode=ro', uri=True)
conn.row_factory=sqlite3.Row
cur=conn.cursor()
for row in cur.execute('select frq_usg_,bvalid_,count(*) c,min(asim_timestamp_) min_asim,max(asim_timestamp_) max_asim from sensingconnection group by frq_usg_,bvalid_'):
    print(dict(row))
PY
```

结果：

- `sensingconnection` usage `1`：`bvalid_=3 UPDATE` 共 `1403` 条，`REMOVE=0`。
- `sensingconnection` usage `8`：`ADD=33`，`UPDATE=11526`，`REMOVE=0`。
- `targetinfomation`：`bvalid_=1` 共 `216` 条，`bvalid_=0` 为 `0`。
- 日志中没有出现 `[GAEA-841][sensorcluster_direct] invalid_echosense`、`[GAEA-841][agentdatadriver] echo_remove`、`echo_remove_clear_polygon`。

判断：

- 本轮“高 JSR 时显式 invalid”和“回波 remove 发空 polygon”没有命中当前残留路径。
- 当前问题不是前端未消费 remove，也不是直连队列丢 remove；后端上游仍持续生成 usage `8` 检测和 usage `1` 回波 valid。
- 下一步应补充连接生成/物理层日志，并约束回波 target 的有效性来源，避免 usage `1` target 在没有明确回波失效事件时无限续命。

### 调试链路 9：连接图与目标融合链路定位

代码位置：

- `GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionChannels.cpp`
- `GaeactorEngineDynaModex/dyniel/CommPhysicsLayerService/CommPhysicalLayerServiceManager.cpp`
- `GaeactorEngineDynaModex/dyniel/sensorcluster-plugins/sensorcluster_direct/sensorcluster_direct.cpp`

观察：

- usage `8` 检测连接由 `Instagent::update_A_alpha_B_to_sensorcluster_input` 写入，方向为 `sensor -> entity`。
- usage `1` 回波连接也走同一入口，但方向为 `entity -> sensor`。
- `ConnectionChannels::subscribe_updateSensingGraph` 收到 `E_EVENT_MODE_REMOVE` 时会直接从内存连接表删除，因此 `sensorcluster_direct` 的 `echosense_conn_list_invalid` 并不能覆盖所有 remove 场景。
- `CommPhysicalLayerServiceManager::collectAidsPhysics` 每轮会把已知连接重置为 invalid，再把当前收集到的连接标回 valid；当前 usage `1` 一直 valid，说明它每轮都被收集并通过物理链路处理。
- `sensorfusionunit_simple_target_id_fusion` 的 handle id 使用 sensor fusion unit id；多个 target 共用 handle id 是既有设计风险，但不是当前无 remove 的直接原因。

### 修改记录 6：回波输入时间戳停滞时发布 invalid

时间：`2026-08-12 02:45 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/sensorcluster-plugins/sensorcluster_direct/sensorcluster_direct.h`
- `GaeactorEngineDynaModex/dyniel/sensorcluster-plugins/sensorcluster_direct/sensorcluster_direct.cpp`

改动：

- `sensorcluster_direct` 新增 `m_invalid_echo_input_sim_timestamps`，记录已经因 stale 判定发布 invalid 的回波输入 sim 时间戳。
- 在 usage `1` valid 回波循环中，如果同一 target 的 `asim_timestamp_` 不再前进，且当前仿真时间比上次发布时间超过 `2.0s`，发布 `updateTargetInfoList(..., false)`。
- stale invalid 日志：
  - `[GAEA-841][sensorcluster_direct] stale_echosense_invalid ...`
  - 记录 `target`、`agent_bid`、`modsig`、`handling`、`input_sim`、`prev_sim`、`cur_sim`、`stale_gap`。
- stale invalid 后，同一旧输入时间戳会被 `[GAEA-841][sensorcluster_direct] skip_stale_echosense_revalid ...` 跳过，避免旧连接残留导致 target 下一轮又被置回 valid。
- 如果后续连接时间戳重新前进，会清除 suppress 记录并允许重新发布 valid，避免误伤真实恢复的回波。

预期效果：

- 已不再刷新的 usage `1` 回波 target 会在约 2 秒后变为 invalid，不再无限续命。
- WebSocket/manager 验证应出现以下任一收敛信号：
  - `[GAEA-841][sensorcluster_direct] stale_echosense_invalid` 日志。
  - `getTargetInfos` 对应回波 target `bvalid:false` 或不再持续刷新。
  - 前端 target/回波残留减少；如果 polygon 仍残留，再继续查 usage `1` 空 polygon/前端消费链路。

### 构建记录 4：Release engine 重新编译

时间：`2026-08-12 02:52 CST`

命令：

```bash
cd LaViCDeploy
BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh
```

结果：

- 构建退出码：`0`。
- 产物：
  - `gaeactor-build/dist/gaeactor_release_develop_linux_amd64.tar.gz`
  - `gaeactor-build/dist/gaeactor_release_develop.tar.gz`
- `git diff --check` 对 `sensorcluster_direct.{h,cpp}` 和本日志通过。
- 构建期间仍有既有 runtime dependency staging unresolved report：`gaeactor-build/dist/.generated/runtime-missing-package-release-amd64.txt`；脚本未因此失败。

### 部署记录 4：静态 engine runtime 重新部署

时间：`2026-08-12 02:53 CST`

命令：

```bash
cd LaViCDeploy
STATIC_GAEACTOR_STABILITY_SECONDS=5 ./scripts/dev/redeploy-static-engine.sh
```

结果：

- 部署退出码：`0`。
- static 组旧进程回收列表：`2788604 2788617 2788619 2788667 2788669 2788813 2788814 2788815 2788816 2788817 2788819`。
- 没有回收当前业务 record 的 `2817xxx` 进程。
- 新 static 进程入口：`static-gaeactor pid 2993787`。
- 内置 smoke 全部通过：mongo、nacos、minio、neo4j、lavic-gateway、lavic-user、lavic-core、static-gaeactor-hub、static-gaeactor-manager。

验证前置条件：

- 当前业务 record `sr_233933215383224322` 是部署前启动的进程，仍需停止并重启同一想定才能加载本轮 stale invalid 修复。

### 验证记录 5：target 层收敛但 0x07 回波域仍未收敛

时间：`2026-08-12 02:58 CST`

record：`sr_233933376685670401`

现象：

- `sensorcluster_direct` stale 修复已命中：
  - `[GAEA-841][sensorcluster_direct] stale_echosense_invalid ... target=233169447719174210 ... input_sim=47.9 prev_sim=47.9 cur_sim=51.1 stale_gap=3.2`
  - `[GAEA-841][sensorcluster_direct] invalid_echosense reason=stale_echosense_timestamp ... sim=48.636`
  - `target=233169447719174208` 也出现 stale invalid。
- `getTargetInfos` 对应回波目标已收敛为空数组：`[]`。
- SQLite `targetinfomation` 已出现 `bvalid_=0` invalid 记录。

60 秒 WebSocket 抓包：

```json
{
  "recordSig": "sr_233933376685670401",
  "captureMs": 60000,
  "frames": 14037,
  "polygonFrames": 1780,
  "echoNonEmpty": 202,
  "echoEmpty": 0,
  "relationUsage1Remove": 0,
  "relationUsage1Update": 137,
  "echoKeys": [
    {
      "key": "233169447719174208=>16209530409868808462:1:6538512597348653617",
      "nonEmpty": 116,
      "empty": 0
    },
    {
      "key": "233169447719174210=>8855986417098702312:1:6725017563025593669",
      "nonEmpty": 86,
      "empty": 0
    }
  ]
}
```

判断：

- 第 6 次修改只收敛了 `targetinfomation`，没有收敛 0x07 可视化回波域。
- 0x07 的 `uilddst` 是 SMD/感知域 ID，不是目标实体 ID；因此 target invalid 不会自动清掉地图上的回波 polygon。
- 当前 0x07 非空 polygon 来自 `AgentDataDriver::deal_timer_driver` 对 ECHOSENSE SMD 的周期性发送；该路径不依赖 `targetinfomation` 是否 invalid。
- 必须在 `AgentDataDriver` 内部让 echo SMD 受“活动回波事件”约束，否则 SMD 缓存会继续把旧 polygon 发给前端。

### 修改记录 7：AgentDataDriver 回波 SMD 增加 active-event/suppress 约束

时间：`2026-08-12 02:59 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.h`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`

改动：

- 新增 `m_suppressed_echosense_smds`，记录已经清空且暂不允许复发的 ECHOSENSE SMD。
- 新增 `is_echo_sensingmedia_output_stale(...)`：
  - 汇总同一 agent/SMD 下 `m_echosenseevents` 的数量和最新事件仿真时间。
  - 当没有活动 echo event，或最新事件仿真时间超过 `2.0s` 未前进时，判定输出应清空。
  - 已 suppressed 的 SMD 会继续跳过周期性非空 polygon，直到新鲜事件到来。
- 新增 `clear_echo_sensingmedia_output(...)`：
  - 调用 `generate_echo_event_remove(...)` 生成回波 remove 事件。
  - 发送一次空 `HEXIDX_ARRAY` + 空 polygon 的 0x07 包。
  - 清空 SMD old data，设置 last speed 为 `0.0`，并写入 suppression。
  - 日志：`[GAEA-841][agentdatadriver] clear_echo_smd_output ...`。
- `deal_sense_update_immediately(...)`：
  - 非 remove 事件只有在同一 SMD 的事件仿真时间继续前进时才允许重建非空回波。
  - 如果输入事件时间戳未前进且超过 `2.0s`，记录 `[GAEA-841][agentdatadriver] stale_echo_event_input ...` 并清空回波域。
  - 正常新鲜事件会解除 suppression，允许真实恢复的回波重新显示。
- `deal_timer_driver(...)`：
  - ECHOSENSE SMD 周期性发送前先检查 active-event 状态。
  - 没有活动事件或事件 stale 时，发空 polygon 后 `continue`，阻止旧 SMD polygon 继续周期性复发。

本轮预期收敛信号：

- 启动新 record 后日志出现 `[GAEA-841][agentdatadriver] clear_echo_smd_output ...`。
- WebSocket 0x07 抓包中 usage `1` 应出现空 polygon，且随后 `echoNonEmpty` 不再持续增长。
- `relationUsage1Remove` 或 `sensingconnection` remove/消失应随 `generate_echo_event_remove` 出现；若仍没有 remove，但 0x07 已停止，也说明可视层残留已被切断。

### 构建记录 5：Release engine 重新编译

时间：`2026-08-12 03:04 CST`

命令：

```bash
cd LaViCDeploy
BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh
```

结果：

- 构建退出码：`0`。
- `agentdatadriver.cpp` 编译、链接 `gaeactor-hub` 通过。
- 产物：
  - `gaeactor-build/dist/gaeactor_release_develop_linux_amd64.tar.gz`
  - `gaeactor-build/dist/gaeactor_release_develop.tar.gz`
- 构建期间仍出现既有 runtime dependency staging unresolved report：`gaeactor-build/dist/.generated/runtime-missing-package-release-amd64.txt`；脚本未因此失败。

### 部署记录 5：静态 engine runtime 重新部署

时间：`2026-08-12 03:05 CST`

命令：

```bash
cd LaViCDeploy
STATIC_GAEACTOR_STABILITY_SECONDS=5 ./scripts/dev/redeploy-static-engine.sh
```

结果：

- 部署退出码：`0`。
- 回收 static 旧进程：`2993787 2993800 2993802 2993850 2993852 2993997 2993998 2993999 2994000 2994002 2994008`。
- 新 static 进程入口：`static-gaeactor pid 3169643`。
- static gaeactor 端口：
  - `127.0.0.1:19088`
  - `127.0.0.1:19089`
- 内置 smoke 全部通过：mongo、nacos、minio、neo4j、lavic-gateway、lavic-user、lavic-core、static-gaeactor-hub、static-gaeactor-manager。

验证前置条件：

- 当前业务 record `sr_233933376685670401` 是部署前启动的进程，需要停止并重启同一想定后才会加载第 7 次修改。

### 验证记录 6：第 7 次修改后 0x07 回波域收敛

时间：`2026-08-12 03:10 CST`

record：`sr_233933512713109505`

启动链路：

```bash
curl -sS -X POST http://127.0.0.1:7982/startSimulation \
  -H 'Content-Type: application/json' \
  -H 'X-UserId: 229023529002975232' \
  --data '{"simulationId":"sostep_233169447725072385","startType":"simulation"}'
```

结果：

- 新 record：`sr_233933512713109505`。
- `getStartSse` 通过 POST 返回 `Running`。
- 业务进程已启动：
  - `gaeactor-hub`：`3175182`
  - `SensorClusterService`：`3175186`
  - `CommPhysicsLayerService`：`3175188`

日志命中：

- `[GAEA-841][agentdatadriver] clear_echo_smd_output reason=no_active_echo_event agent=233169447719174210 ... cur_sim=42.4`
- `[GAEA-841][agentdatadriver] generate_echo_event_remove agent=233169447719174210 ... count=1`
- `[GAEA-841][agentdatadriver] clear_echo_smd_output reason=stale_cached_echo_event agent=233169447719174210 ... latest_event_sim=47.9 cur_sim=49.9`
- `[GAEA-841][sensorcluster_direct] invalid_echosense reason=invalid_connection ... target=233169447719174210 ...`
- `agent=233169447719174208` 也出现同样的 `clear_echo_smd_output`、`generate_echo_event_remove`、`invalid_connection` 链路。

60 秒 WebSocket 抓包：

```json
{
  "recordSig": "sr_233933512713109505",
  "captureMs": 60000,
  "frames": 13907,
  "polygonFrames": 1714,
  "echoNonEmpty": 0,
  "echoEmpty": 0,
  "relationUsage1Remove": 2,
  "relationUsage1Update": 136,
  "echoKeys": []
}
```

30 秒复核抓包：

```json
{
  "recordSig": "sr_233933512713109505",
  "captureMs": 30000,
  "frames": 7046,
  "echoNonEmpty": 0,
  "echoEmpty": 0,
  "relationUsage1Remove": 0,
  "relationUsage1Update": 89,
  "echoKeys": []
}
```

接口快照：

- `getSensingInfos` 仍会出现瞬时 usage `1` valid，例如 `233169447719174210 -> 233169447719174205`，`modsig=10264052080311105168`。
- `getTargetInfos` 也可能出现对应 target valid。
- 但在同一时间段 WebSocket 有大量 usage `1` relation update 时，0x07 usage `1` 非空 polygon 连续两轮抓包均为 `0`。

结论：

- 第 6 次修改解决 target invalid；第 7 次修改解决可视化 0x07 回波 polygon 复发。
- 当前收敛点是“地图回波域不再因为 SMD 周期发送而复活”，并且 relation remove/target invalid 仍保持可观测日志。
- 后续如果业务希望 usage `1` 连接/target valid 也立即从接口层消失，需要再定义连接层语义；当前可视化 remove 问题已经收敛。

## 2026-08-12 12:56 CST 迭代：航线被连带清理的前端原因

触发原因：

- 用户反馈“航线怎么都不见了”，追问为什么回波移除会连航线一起清理。

问题分析：

- 后端第 7 次修改只对 `WAVE_PTY_USAGE_ECHOSENSE` 的 SMD 发 remove/空 polygon，不会主动删除航线。
- 航线/航点在前端使用 `agentId + 'lineEntity'`、`agentId + 'linePointEntity' + i` 作为 key，并存放在全局 `primitiveModel`、`linePrimitiveColl`、`pointPrimitiveColl`。
- `TopControlBar` 在停止仿真成功和切换运行记录时会触发父级 `clearCesiumEntities`。
- 父级 `clearCesiumEntities` 旧逻辑会执行：
  - `viewer.entities.removeAll()`
  - `linePrimitives.removeAll()`
  - `pointPrimitives.removeAll()`
  - `CLEAR_PrimitiveModel`
  - 以及按 `line`、`point`、`PolylineCollection` 等宽泛条件遍历清理。
- 因此只要该入口被触发，航线作为共享集合中的 primitive/entity 会被一起清掉；这不是回波 remove 本身的后端语义，而是前端运行态清理范围过宽。

### 修改记录 8：停止/切换运行记录时保留想定图形

文件：

- `LaViC3DWEB/src/components/situation/TopControlBar.vue`
- `LaViC3DWEB/src/views/situation/situationPage.vue`

改动：

- `TopControlBar` 在停止仿真成功和切换运行记录时，向 `clearCesiumEntities` 事件传入 `{ preserveScenarioGraphics: true }`。
- `situationPage` 的事件绑定改为透传 payload。
- `clearCesiumEntities` 新增 `preserveScenarioGraphics` 分支：
  - 只执行 socketRequest/runtime 数据清理。
  - 跳过 `viewer.entities.removeAll()`、各 primitive collection 的 `removeAll()`、scene primitive 宽泛遍历、`CLEAR_PrimitiveModel`。
  - 同时不再提前关闭 `viewer.clock.shouldAnimate`，避免切换运行记录时画面时间轴被停住。
  - 新增前端日志：`[GAEA-841][front_cleanup] preserveScenarioGraphics=true, skipped broad Cesium entity/primitive cleanup`。

预期效果：

- 停止仿真或切换运行记录时，回波/关系线运行态数据仍会清理。
- 初始航线、航点、模型等想定图形不再被运行态清理连带删除。
- 真正离开页面或完整重建时仍可走原全清链路。

验证：

- `git diff --check -- LaViC3DWEB/src/views/situation/situationPage.vue LaViC3DWEB/src/components/situation/TopControlBar.vue docs/GAEA-841-remove-debug-log.md` 通过。
- `cd LaViC3DWEB && npm run build` 通过；抽取 helper、前移保护分支并避免切换运行记录时停住 viewer clock 后复跑通过，耗时约 `40.55s`。
- 构建仅出现既有 warning：
  - Inter 字体资源 build-time 未解析。
  - `handleAgentPosWorker.js` 的 `new URL(...)` build-time 未解析。
  - `sql.js` 浏览器外部化 `fs/path/crypto`。
  - protobuf `eval` 和大 chunk warning。

## 2026-08-12 13:24 CST 纠偏：回退前端修改，先标记 gaeactor OODA remove 链路

用户反馈：

- 前端改动过多，业务不应集中在前端，前端只作为呈现层。
- 要求回退前端相关修改。
- 要求先在 gaeactor 中标记 OODA remove 相关链路，再继续调试。

处理：

```bash
git restore --staged --worktree -- \
  LaViC3DWEB/src/components/situation/TopControlBar.vue \
  LaViC3DWEB/src/views/situation/situationPage.vue \
  LaViC3DWEB/src/views/socketRequest.vue
```

复核：

```bash
git status --short -- \
  LaViC3DWEB/src/components/situation/TopControlBar.vue \
  LaViC3DWEB/src/views/situation/situationPage.vue \
  LaViC3DWEB/src/views/socketRequest.vue
```

结果：

- 命令无输出，前端相关工作树修改已回退。
- 上方“修改记录 2 / 4 / 8”保留为事故分析和历史尝试，不再是当前有效方案。

为什么航线会被连带清理：

- 航线消失来自前端共享 Cesium 容器的宽泛清理路径，不是 gaeactor OODA remove 的业务语义。
- 该路径会清 `viewer.entities`、line/point primitive collection 和全局 primitive model，航线/航点与运行态回波同处共享呈现容器时会被误伤。
- 当前已回退这类前端修改，后续不再通过前端扩大清理范围处理回波 remove。

### 修改记录 9：gaeactor OODA remove 链路日志标记

文件：

- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionRedis.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`

新增日志前缀：

- `[GAEA-841][ooda_remove]`

链路节点：

- `redis_enqueue`：`remove_ooda_content` 收到 remove，并准备进入 OODA 线程池。
- `driverpool_debug_callback`：remove 进入已有 OODA debug callback；之前 remove 不会走该 callback。
- `redis_dequeue`：OODA 线程池消费到 remove item。
- `redis_apply_skip_locked`：OODA publish locked 时跳过 remove。
- `redis_apply_missing_frame`：remove 到达时内存 update frame 不存在，仍向 Redis 写空值并发布 remove trigger。
- `redis_apply_remove_frame`：remove 命中内存 update frame，写 `ooda_status=remove` 并擦除 frame。
- `driverpool_action_ooda_update`：动作侧生成 OODA update，用来对齐后续是否存在 remove。
- `driverpool_trigger_smd_update`：DriverPool 收到 OODA 触发 SMD 更新请求，记录目标 driver 是否命中。
- `agent_ooda_trigger_dispatch`：AgentDataDriver 将 OODA 触发派发回 DriverPool。
- `agent_ooda_trigger_no_callback`：OODA 触发链路缺少回调。
- `agent_ooda_trigger_drop_echo_direct`：direct echo 模式下 `ECHOSENSE` 事件被策略性跳过。
- `agent_ooda_trigger_smd_update`：目标 AgentDataDriver 实际收到 OODA 触发的 SMD 更新。

调试判读：

- 没有 `redis_enqueue`：上游没有生成 OODA remove，重点查 `ConnectionGraph` / `ConnectionChannels` 的 valid 判定。
- 有 `redis_enqueue` 但没有 `redis_dequeue`：OODA 线程池或队列消费异常。
- 有 `redis_dequeue` 但只有 `redis_apply_missing_frame`：remove 到达时 update frame 已不存在或从未建立，需要判断是否是幂等删除还是 update/remove 时序问题。
- 有 `driverpool_trigger_smd_update hit_driver=0`：remove 触发到了 DriverPool，但目标 agent driver 路由失败。
- 有 `agent_ooda_trigger_drop_echo_direct`：事件被 direct echo 策略跳过，不是链路未触发；需要确认该跳过是否符合回波 remove 语义。

当前验证：

```bash
git diff --check -- \
  GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionRedis.cpp \
  GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.cpp \
  GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp
```

结果：

- 通过，没有 whitespace error。

下一步：

- 重新编译并部署 gaeactor。
- 抓取 gaeactor 日志中 `[GAEA-841][ooda_remove]` 前缀，按上述节点判断 remove 链路断点。

## 2026-08-12 13:55 CST 调试轮次：确认 remove 过早发空面

运行记录：

- `sr_233938564229955586`
- 想定：`sostep_233169447725072385`
- gaeactor-hub PID：`2441711`

部署确认：

- `gaeactor-hub` 已包含 `driverpool_*` / `agent_ooda_*` 标记。
- `libgaeacomm.so` 已包含 `redis_enqueue` / `redis_dequeue` / `redis_apply_*` 标记。
- 业务记录是重新启动后的新进程，不是 `(deleted)` 旧二进制。

日志证据：

- 运行日志已出现 `redis_enqueue -> redis_dequeue -> redis_apply_remove_frame`，说明 OODA remove 能进入 Redis 应用链路。
- 同时出现大量 `agent_ooda_trigger_drop_echo_direct`，说明 direct echo 模式下 ECHOSENSE 的 OODA->SMD 回调被策略分支直接跳过。
- `usage` 字段被按 `uint8_t` 字符输出，日志中显示为控制字符，影响判读。

旁路 WebSocket 抓包：

- URL：`ws://127.0.0.1:7982/connect/sr_233938564229955586`
- 时长：45 秒
- 总帧数：`11100`
- 0x07 感知域面：`1457`
- 0x17 关系线：`269`
- 0x10 事件：`1167`

关键统计：

- 0x07 usage=1 回波面：`269` 次非空，`4` 次空面。
- 0x17 usage=1 回波关系：`265` 次 update，`4` 次 remove。
- 0x07 usage=8 非回波检测面：`1184` 次，没有观察到空面。

判读：

- 当前“清掉”不是纯前端误删；服务端确实向客户端发出了 usage=1 的空回波面和 usage=1 的关系 remove。
- 非回波 usage=8 没有空面，说明问题集中在 echo remove/clear 分支，不是所有感知域都被清。
- step refresh 分支此前对 direct echo 使用 `clear_when_missing=true`：只要当前 SMD 没有 active echo event，就会发空面。
- 该条件对启动阶段、事件空窗、缓存刚被 remove 清掉后的下一轮 step 都过于激进，可能造成 remove 不稳定和显示闪断。

### 修改记录 10：收紧 direct echo step refresh 清空条件

文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.cpp`

改动：

- `AgentDataDriver::deal_sensing_media` 的 direct echo step refresh 分支：
  - `is_echo_sensingmedia_output_stale(..., clear_when_missing=true, ...)`
  - 改为 `clear_when_missing=false`
- 保留 explicit remove 分支的空面清理。
- 保留 stale cached event 分支的空面清理。
- 仅去掉“没有 active echo event 就立即清空”的路径。
- 将 `[GAEA-841][ooda_remove]` 日志中的 `usage` 输出改为 `static_cast<int>(...)`，避免 `uint8_t` 打印成不可见字符。

预期：

- 仍能删除明确 remove 的回波关系和最后一个回波面。
- 不再因事件空窗或启动阶段无 active event 过早发空面。
- 后续日志能直接显示 `usage=1`，便于链路判读。

下一步：

- 重新编译 gaeactor release 包。
- 覆盖部署运行目录并重启业务记录。
- 再抓一轮 WebSocket，对比 usage=1 空面次数是否下降、关系 remove 是否仍与真实 echo remove 对齐。

### 编译与部署记录

编译：

```bash
cd LaViCDeploy
BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh
```

结果：

- `gaeactor-hub` 链接成功。
- 生成 `/home/node2/LaViC-Mono/gaeactor-build/dist/gaeactor_release_develop_linux_amd64.tar.gz`。
- 生成 `/home/node2/LaViC-Mono/gaeactor-build/dist/gaeactor_release_develop.tar.gz`。
- 仍有既有依赖 staging 报告：`unresolved_needed=21`，脚本退出码为 0。

部署：

- 先通过 `stopSimulation` 正常停止旧业务记录 `sr_233938564229955586`。
- 停止静态 gaeactor。
- 使用新 tar 包覆盖 `LaViCDeploy/.dev/runtime/gaeactor`，保留 `OriginalData`。
- 重新启动静态 gaeactor。
- `./scripts/dev/smoke.sh` 通过。

新运行记录：

- `sr_233938712297013249`
- gaeactor-hub PID：`2667399`
- `readlink /proc/2667399/exe` 指向当前运行目录，确认不是 `(deleted)` 旧二进制。

### 验证记录：45 秒窗口

旁路 WebSocket 抓包：

- URL：`ws://127.0.0.1:7982/connect/sr_233938712297013249`
- 时长：45 秒
- 总帧数：`10220`
- 0x07 感知域面：`1234`
- 0x17 关系线：`52`

对比：

- 修改前 45 秒：usage=1 回波面 `269` 次非空、`4` 次空面；usage=1 关系 `265` 次 update、`4` 次 remove。
- 修改后 45 秒：usage=1 回波面 `52` 次非空、`0` 次空面；usage=1 关系 `52` 次 update、`0` 次 remove。
- 修改后 45 秒：usage=8 检测面 `1182` 次，未观察到空面。

日志判读：

- 新日志 `usage` 已显示为数字，例如 `usage=1`。
- 未再出现 `reason=no_active_echo_event`。
- 仍存在 `reason=stale_cached_echo_event`，这属于保留的旧事件超时清理路径。

当前结论：

- 本轮修复已去掉“没有 active echo event 即清空”的过早 remove 来源。
- 45 秒窗口内回波空面和关系 remove 降为 0，问题开始收敛。
- 还需要更长窗口确认 stale 清理是否仍会造成用户可见闪断。

### 验证记录：90 秒窗口

旁路 WebSocket 抓包：

- URL：`ws://127.0.0.1:7982/connect/sr_233938712297013249`
- 时长：90 秒
- 总帧数：`20596`
- 0x07 感知域面：`2508`
- 0x17 关系线：`142`

关键统计：

- 0x07 usage=1 回波面：`143` 次非空，`1` 次空面。
- 0x17 usage=1 回波关系：`141` 次 update，`1` 次 remove。
- 0x07 usage=8 检测面：`2364` 次，没有观察到空面。

日志对齐：

- 剩余空面对应 `reason=stale_cached_echo_event`。
- 未出现 `reason=no_active_echo_event`。
- stale 触发点是 `latest_event_sim` 与 `cur_sim` 相差刚超过 `2.0s`。

判读：

- 第 10 轮改动已经去掉 no-active 的误清理。
- 剩余不稳定来自 stale fallback 的 2 秒阈值过短；direct echo 的短暂感知空窗仍可能被误判为 stale，从而产生一次空面和一次关系 remove。

### 修改记录 11：放宽 direct echo stale fallback 阈值

文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`

改动：

- 新增 `kEchoStaleClearGapS = 5.0`。
- `is_echo_sensingmedia_output_stale` 使用该常量判断 stale。
- `stale_echo_event_input` 分支使用同一常量，避免两个 stale 判断不一致。

预期：

- 明确 remove 事件仍即时清理。
- 没有明确 remove 时，只有缓存事件落后超过 5 秒才触发兜底清理。
- 减少 direct echo 因短暂感知空窗造成的回波闪断和关系 remove 抖动。

下一步：

- 重新编译、部署、重启业务记录。
- 再跑 90 秒 WebSocket 抓包，确认 usage=1 空面是否降为 0。

### 验证记录：5 秒 stale 阈值后的 90 秒窗口

运行记录：

- `sr_233938822373638147`

旁路 WebSocket 抓包：

- 时长：90 秒
- 总帧数：`20815`
- 0x07 感知域面：`2564`
- 0x17 关系线：`187`

关键统计：

- 0x07 usage=1 回波面：`193` 次非空，`3` 次空面。
- 0x17 usage=1 回波关系：`184` 次 update，`3` 次 remove。
- 0x07 usage=8 检测面：`2368` 次，没有观察到空面。

时序证据：

- 同一回波链路在 `dt=5.4s` 仍有非空面。
- `dt=5.7s` 出现 usage=1 关系 remove 和 usage=1 空面。
- 同一时间片随后又出现 usage=1 非空面和关系 update，并在后续 0.1 秒窗口继续刷新。

日志对齐：

- gaeactor 日志出现：
  - `reason=stale_cached_echo_event`
  - `latest_event_sim=47.9`
  - `cur_sim=52.9`
- 这说明 5 秒 stale fallback 已生效，但仍会把短暂刷新空窗误判为应清理。

判读：

- 5 秒阈值只能降低误触发频率，不能解决不稳定。
- 对 direct echo 来说，step-refresh 不具备足够上下文判断“旧事件是真的消失”还是“下一帧马上恢复”。
- 由 step-refresh 兜底发送空面会造成用户可见闪断；该路径应退出 remove 决策，只由明确 remove 事件触发清理。

### 修改记录 12：停用 direct echo step-refresh stale 空面清理

文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`

改动：

- `deal_timer_driver` 的 direct echo step-refresh 分支不再使用 stale 判定结果发空面。
- 该分支只读取 `m_suppressed_echosense_smds`：
  - 如果 SMD 已被 explicit remove 清空并标记 suppressed，则跳过 step refresh，避免刚 remove 后被旧 polygon 重新画回来。
  - 如果未 suppressed，则继续正常 step refresh。
- explicit remove 分支仍即时发送空面并标记 suppressed。
- 新的非 remove echo 事件仍会擦除 suppressed 标记并恢复刷新。

预期：

- 去掉“无明确 remove 但 step-refresh 误发空面”的来源。
- 保留明确 remove 的即时清理能力。
- `stale_echo_event_input` 事件即时处理分支暂时保留并继续用日志观察。
- 后续 90 秒窗口中不应再出现 step-refresh stale 导致的 usage=1 空面和 usage=1 关系 remove；如果仍有空面，需要用 `stale_echo_event_input` / `echo_remove_clear_polygon` 日志继续区分来源。

### 编译与部署记录：修改记录 12

编译：

```bash
cd LaViCDeploy
BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh
```

结果：

- `gaeactor-hub` 链接成功。
- 生成 `/home/node2/LaViC-Mono/gaeactor-build/dist/gaeactor_release_develop_linux_amd64.tar.gz`。
- 生成 `/home/node2/LaViC-Mono/gaeactor-build/dist/gaeactor_release_develop.tar.gz`。
- 仍有既有依赖 staging 报告：`unresolved_needed=21`，脚本退出码为 0。

部署：

- 通过 `stopSimulation` 正常停止旧业务记录 `sr_233938822373638147`。
- 停止 static gaeactor。
- 使用新 tar 包覆盖 `LaViCDeploy/.dev/runtime/gaeactor`，保留 `OriginalData`。
- 重新启动 static gaeactor。
- `./scripts/dev/smoke.sh` 通过。

新运行记录：

- `sr_233938949056299014`
- gaeactor-hub PID：`3086801`
- `/proc/3086801/exe` 指向 `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/gaeactor-hub`，确认不是 `(deleted)` 旧二进制。
- 运行包中已包含 `stale_echo_event_input`、`agent_ooda_trigger_drop_echo_direct`、`echo_remove_clear_polygon`、`redis_enqueue`、`redis_dequeue`、`redis_apply_remove_frame` 标记。

### 验证记录：停用 step-refresh stale 空面后的 90 秒窗口

旁路 WebSocket 抓包：

- URL：`ws://127.0.0.1:7982/connect/sr_233938949056299014`
- 时长：90 秒
- 总帧数：`21004`
- 0x07 感知域面：`2654`
- 0x17 关系线：`183`

关键统计：

- 0x07 usage=1 回波面：`284` 次非空，`0` 次空面。
- 0x17 usage=1 回波关系：`183` 次 update，`0` 次 remove。
- 0x07 usage=8 检测面：`2370` 次，没有观察到空面。
- 解码错误：`0`。

日志对齐：

- `redis_enqueue`：`32`
- `redis_dequeue`：`32`
- `redis_apply_remove_frame`：`12`
- `redis_apply_missing_frame`：`20`
- `agent_ooda_trigger_drop_echo_direct`：`490`
- `clear_echo_smd_output`：`0`
- `stale_echo_event_input`：`0`
- `echo_remove_clear_polygon`：`0`
- `generate_echo_event_remove`：`0`

判读：

- OODA remove 仍然完整进入 Redis remove 链路，说明链路标记有效且 remove 未丢。
- 同一窗口内没有服务端 usage=1 空面，也没有 usage=1 relation remove，说明上一轮的闪断来源确认为 step-refresh stale fallback。
- 当前数据层没有再发出会让前端清空回波面的帧；前端若仍出现航线被清，应优先排查前端共享 entity/primitive 清理逻辑，而不是 gaeactor remove。

关于航线被一起清理：

- 之前的前端修补把 remove 清理放在呈现层做，存在按共享 collection/entity 误清的风险；这会把非回波对象也扫掉。
- 本轮已回退 `LaViC3DWEB` 的前端差异，不再通过前端清理来修复 remove。
- 服务端抓包显示 usage=8 检测面没有空面，说明当前 gaeactor 修复没有向前端发送“清空非回波/航线”的数据。

## 2026-08-12 15:03 CST 调试轮次：remove 到 Redis 但未触达 direct echo 清理

运行记录：

- `sr_233939095525851137`
- gaeactor-hub PID：`3291156`
- 运行包：`LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/gaeactor-hub`

旁路 WebSocket 抓包：

- URL：`ws://127.0.0.1:7982/connect/sr_233939095525851137`
- 时长：180 秒
- 总帧数：`41992`
- 0x07 感知域面：`5310`
- 0x17 关系线：`373`

关键统计：

- 0x07 usage=1 回波面：`576` 次非空，`0` 次空面。
- 0x17 usage=1 回波关系：`373` 次 update，`0` 次 remove。
- 0x07 usage=8 检测面：`4734` 次，没有观察到空面。

日志对齐：

- `invalid_echosense`：`13`
- `stale_echosense_invalid`：`13`
- `redis_enqueue`：`52`
- `redis_dequeue`：`52`
- `redis_apply_remove_frame`：`17`
- `redis_apply_missing_frame`：`35`
- `agent_ooda_trigger_drop_echo_direct`：`963`
- `clear_echo_smd_output`：`0`
- `echo_remove_clear_polygon`：`0`
- `generate_echo_event_remove`：`0`

判读：

- sensorcluster 已判定回波无效，并且 OODA remove 已进入 Redis remove 链路。
- direct echo 模式下 `trigger_smd_update_by_ooda()` 对 `WAVE_PTY_USAGE_ECHOSENSE` 全量 return，包括 `E_EVENT_MODE_REMOVE`。
- 结果是 remove 状态进入 OODA/Redis，但没有触发 direct echo 的可视输出清理，表现为回波面持续非空刷新。

### 修改记录 13：允许 direct echo REMOVE 触达 SMD 清理

文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`

改动：

- direct echo 模式下：
  - ADD/UPDATE 仍保持 `agent_ooda_trigger_drop_echo_direct`，避免重复刷新。
  - REMOVE 不再被 drop，改为继续派发到 `DriverPool::trigger_smd_update_by_ooda_callback`。
- `deal_trigger_smd_update_by_ooda()` 对 direct echo REMOVE 增加直接清理路径：
  - 按 `eventItem.m_eventinfo.m_sensorproprety.PARAM_wave_modsig_id` 定位当前 Agent 的 echo SMD。
  - 未 suppressed 时调用已有 `clear_echo_sensingmedia_output(..., reason=ooda_remove_echo_direct, ...)`。
  - 已 suppressed 时跳过重复空面。
  - 输出 `agent_ooda_trigger_echo_direct_remove` 日志，记录 `has_agent/has_smd/usage_match/already_suppressed/cleared/cached_events`。

预期：

- OODA remove 不再只停留在 Redis 状态层。
- 对 direct echo，明确 REMOVE 能稳定发出 usage=1 空面和 relation remove。
- ADD/UPDATE 不走该路径，避免恢复上一轮 step-refresh 误清和重复刷新。

## 2026-08-12 15:32 CST 调试轮次：Redis remove 已应用但未转换成 direct echo 清理事件

运行记录：

- `sr_233939227342733313`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 151140_sr_233939227342733313_start.log`

旁路 WebSocket 抓包：

- URL：`ws://127.0.0.1:7980/api/v1/lavic-core/connect/sr_233939227342733313`
- 时长：180 秒
- 总帧数：`42028`
- 0x07 感知域面：`5319`
- 0x17 关系线：`382`

关键统计：

- 0x07 usage=1 回波面：`585` 次非空，`0` 次空面。
- 0x17 usage=1 回波关系：`382` 次 update，`0` 次 remove。
- 0x07 usage=8 检测面：`4734` 次非空，`0` 次空面。
- 解码错误：`0`。

日志对齐：

- `redis_apply_remove_frame` 出现，例如：
  - `src=tgtfsn_id_233169447719174208_11215313904817899373 dst=233169447719174202 type=o1_senseby sim=219`
  - `src=tgtfsn_id_233169447719174210_11215313904817899373 dst=233169447719174205 type=o1_senseby sim=261`
- 同一窗口没有 `driverpool_debug_callback` / `driverpool_trigger_smd_update` / `agent_ooda_trigger_echo_direct_remove` / `clear_echo_smd_output`。
- `agent_ooda_trigger_drop_echo_direct event_type=3 usage=1` 是 direct echo UPDATE 被抑制；枚举确认 `E_EVENT_MODE_REMOVE=2`，`E_EVENT_MODE_UPDATE=3`，不能把这条日志当作 remove 被 drop。

判读：

- 本轮问题不是“REMOVE 被 direct drop”，而是 `ConnectionRedis::deal_remove_ooda_content()` 成功更新 Redis 后，没有把 remove 转换为 gaeactor-hub 可处理的 `BaseDataDriver::tagEventItem`。
- `ConnectionRedis::remove_ooda_content()` 的即时 callback 只携带 `src/dst/ooda_type`，不带 `EVENT_INFO`；`DriverPool::collect_debugl_ooda_data_callback()` 只生成 DebugInfo，没有触发 SMD 清理。
- direct echo 的真实显示状态保存在 `AgentDataDriver::m_echosenseevents` 中，key 为 `(target agent, source sensor, echo smd ulid)`；清理必须按 source sensor 精确命中，不能扫目标 agent 的全部 SMD。

### 修改记录 14：Redis remove callback 精确派发 direct echo REMOVE

文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.h`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.h`

改动：

- `DriverPool::collect_debugl_ooda_data_callback()` 收到 `E_OODA_PROCESS_TYPE_REMOVE` 后，新增 `dispatch_ooda_remove_echo_direct()`：
  - 只处理 `ooda_type=o1_senseby`。
  - 只接受 `src=tgtfsn_id_<source_sensor>_<fusion>` 且 `dst=<target_agent>` 的 remove。
  - 构造 synthetic `E_EVENT_MODE_REMOVE + WAVE_PTY_USAGE_ECHOSENSE` 事件并调用既有 `trigger_smd_update_by_ooda_callback(source_sensor, target_agent, event)`。
  - 输出 `driverpool_ooda_remove_echo_direct_dispatch/skip` 日志。
- `AgentDataDriver::deal_trigger_smd_update_by_ooda()` 对 direct echo REMOVE 增加 cache fallback：
  - 如果事件没有携带可定位的 modsig，按 `eventItem.m_eventinfo.m_sensorid` 到 `m_echosenseevents` 查 `(当前 target agent, source sensor)`。
  - 只清理命中的 echo SMD，调用 `clear_echo_sensingmedia_output(..., reason=ooda_remove_echo_direct_cache, ...)`。
  - 输出 `agent_ooda_remove_echo_cache_lookup` 日志，记录 `candidates/cleared/suppressed/missing_smd`。

编译迭代：

- 第一次编译失败：`dispatch_ooda_remove_echo_direct()` 作为匿名函数访问了 `DriverPool::get_driver_by_agent_id()` 和 `DriverPool::trigger_smd_update_by_ooda_callback()` 私有方法。
- 修正：将 `dispatch_ooda_remove_echo_direct()` 改为 `DriverPool` 私有成员函数，并在 `driverpool.h` 增加私有声明。

预期：

- Redis remove 应连续出现：
  - `driverpool_debug_callback`
  - `driverpool_ooda_remove_echo_direct_dispatch`
  - `driverpool_trigger_smd_update`
  - `agent_ooda_trigger_smd_update`
  - `agent_ooda_remove_echo_cache_lookup`
  - `clear_echo_smd_output`
  - `generate_echo_event_remove`
- WebSocket 应出现 usage=1 空 polygon 和 usage=1 relation remove。
- 因为只处理 `o1_senseby + ECHOSENSE + 缓存命中的 source sensor`，不应影响 usage=8 检测面或航线数据。

## 2026-08-12 15:56 CST 调试轮次：Redis callback 进程边界确认

运行记录：

- `sr_233939481437732865`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 153439_sr_233939481437732865_start.log`

旁路 WebSocket 抓包：

- URL：`ws://127.0.0.1:7980/api/v1/lavic-core/connect/sr_233939481437732865`
- 时长：180 秒
- 总帧数：`42053`
- 0x07 感知域面：`5319`
- 0x17 关系线：`386`

关键统计：

- 0x07 usage=1 回波面：`586` 次非空，`0` 次空面。
- 0x17 usage=1 回波关系：`386` 次 update，`0` 次 remove。
- 0x07 usage=8 检测面：`4733` 次非空，`0` 次空面。

日志对齐：

- `redis_enqueue/dequeue/apply_remove_frame` 存在，`has_callback=1`。
- 没有 `driverpool_debug_callback`、`driverpool_ooda_remove_echo_direct_dispatch`、`agent_ooda_trigger_echo_direct_remove`。

判读：

- `ConnectionRedis` 的 remove callback 确实被设置，但触发进程不是 `gaeactor-hub` 的 `DriverPool`。
- `SensorClusterService` 持有该 callback；因此把 `DriverPool::dispatch_ooda_remove_echo_direct()` 挂在 hub 本地 callback 不会收到 Redis remove。
- 问题从“Redis remove 未转 SMD 清理”进一步收敛到“SensorClusterService 与 hub 之间缺少 remove 命令转发”。

### 修改记录 15：SensorClusterService 将 OODA remove 转发给 hub

文件：

- `GaeactorEngineDynaModex/dyniel/SensorClusterService/sensor_cluster_service_manager.cpp`
- `GaeactorEngineDynaModex/dyniel/SensorClusterService/sensor_cluster_service_manager.h`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/gaeactor_hub_instance.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.h`

改动：

- `SensorClusterServiceManager::collect_deal_ooda_data_callback()` 对 `REMOVE + o1_senseby + src=tgtfsn_id_*` 发布 `infotype=ooda_remove_echo_direct` 自定义命令。
- 命令 payload 携带 `src/dst/ooda_type`，仍不引入前端逻辑。
- `GaeactorHubInstance::deal_receive_data_callback()` 接收该命令后构造 `ConnectionRedis::tagOODAItem`，调用 `DriverPool::dispatch_ooda_remove_echo_direct()`。
- 将 `DriverPool::dispatch_ooda_remove_echo_direct()` 暴露为 public，供 hub instance 调用。

预期：

- Redis remove 应跨进程进入 hub，并出现：
  - `sensor_ooda_remove_echo_direct_publish`
  - `hub_ooda_remove_echo_direct_command`
  - `driverpool_ooda_remove_echo_direct_dispatch`
  - `agent_ooda_trigger_echo_direct_remove`

## 2026-08-12 16:10 CST 调试轮次：跨进程转发成功，但 echo cache 为空

运行记录：

- `sr_233939633722032129`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 160320_sr_233939633722032129_start.log`

日志计数：

- `sensor_ooda_remove_echo_direct_publish=2`
- `hub_ooda_remove_echo_direct_command=2`
- `driverpool_ooda_remove_echo_direct_dispatch=2`
- `driverpool_trigger_smd_update=2`
- `agent_ooda_trigger_smd_update=2`
- `agent_ooda_trigger_echo_direct_remove=2`
- `agent_ooda_remove_echo_cache_lookup=2`
- `clear_echo_smd_output=0`
- `generate_echo_event_remove=0`
- `redis_apply_remove_frame=6`
- `agent_ooda_trigger_drop_echo_direct=122`

关键日志：

- `driverpool_ooda_remove_echo_direct_dispatch ... hit_driver=1 sim=90.1`
- `agent_ooda_remove_echo_cache_lookup ... source_sensor=233169447719174208 candidates=0 cleared=0`

判读：

- 跨进程链路已经打通；remove 已到 `AgentDataDriver`。
- `candidates=0` 表示 direct echo UPDATE 在进入 `trigger_smd_update_by_ooda()` 时被 drop，没有写入 `m_echosenseevents`。
- 枚举确认：`E_EVENT_MODE_REMOVE=2`，`E_EVENT_MODE_UPDATE=3`；`agent_ooda_trigger_drop_echo_direct event_type=3 usage=1` 是 UPDATE，不是 REMOVE。

### 修改记录 16：direct echo UPDATE drop 前写 cache

文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.h`

改动：

- 新增 `cache_echo_sensingmedia_event_for_direct_remove()`。
- direct echo UPDATE 仍不派发给前端/下游处理，但在 drop 前记录 `(target agent, source sensor, echo smd)` 到 `m_echosenseevents`。
- `agent_ooda_trigger_drop_echo_direct` 增加 `cached=` 字段。

预期：

- remove 到来时 `agent_ooda_remove_echo_cache_lookup` 应出现 `candidates>0`。
- 如果仍不清理，下一步看 `missing_smd` 和 `usage_match`。

## 2026-08-12 16:25 CST 调试轮次：cache 命中但 sensingmedia 反查失败

运行记录：

- `sr_233939794172772353`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 162344_sr_233939794172772353_start.log`

日志计数：

- `agent_ooda_cache_echo_direct_update=244`
- `sensor_ooda_remove_echo_direct_publish=3`
- `hub_ooda_remove_echo_direct_command=3`
- `driverpool_ooda_remove_echo_direct_dispatch=3`
- `agent_ooda_remove_echo_cache_lookup=3`
- `clear_echo_smd_output=0`
- `generate_echo_event_remove=0`
- `redis_apply_remove_frame=7`
- `agent_ooda_trigger_drop_echo_direct=244`

关键日志：

- `agent_ooda_cache_echo_direct_update ... smd=7051718405619335177 modsig=8377177390036846509 has_smd=1 usage_match=0 cached=1`
- `agent_ooda_remove_echo_cache_lookup ... candidates=1 cleared=0 suppressed=0 missing_smd=1`

判读：

- 问题已从 `candidates=0` 收敛到 `candidates=1`，说明 direct echo UPDATE cache 生效。
- 清理失败原因变为 `missing_smd=1`：cache 中的 echo smd id 不是 `getSeningMediaId()` 可反查到的配置型 sensingmedia。
- 不能回到前端兜底清理；应在 gaeactor 内用已缓存的 direct echo eventItem 构造 remove event 和空回波 payload。

### 修改记录 17：使用 direct echo cache context 清理输出

文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.h`

改动：

- `clear_echo_sensingmedia_output_by_source_sensor()` 的候选项记录最新 cached eventItem。
- 新增 `clear_echo_sensingmedia_output_from_cache()`：
  - 当 `getSeningMediaId()` 或 `sensingmedia_or_null()` 无法拿到 ECHOSENSE smd 时，使用 cached event 的 `transdata_sensorposinfo`。
  - 发送相同 `source_sensingmediaid/modsig/usage` 的空 polygon/hex 回波 payload。
  - 标记 `m_suppressed_echosense_smds`，避免重复 remove 后继续发送空面。
- 新增 `generate_echo_event_remove_from_cache()`：
  - 从 `m_echosenseevents` 中取出同一 echo smd 的 cached event，改写为 `E_EVENT_MODE_REMOVE` 后发送 relation remove。
  - 日志沿用 `generate_echo_event_remove`，增加 `source=cache_context`。
- `clear_echo_smd_output` 增加 `source=runtime_smd|cache_context` 字段。

第四轮编译/部署：

- `BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh` 成功。
- 生成 `/home/node2/LaViC-Mono/gaeactor-build/dist/gaeactor_release_develop_linux_amd64.tar.gz`。
- 停止旧 record `sr_233939794172772353`，停止 static gaeactor，覆盖运行态包，重新启动 static gaeactor。
- `./scripts/dev/smoke.sh` 通过。

第四轮运行记录：

- `sr_233939915474141185`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 163910_sr_233939915474141185_start.log`

日志计数：

- `agent_ooda_cache_echo_direct_update=157`
- `sensor_ooda_remove_echo_direct_publish=4`
- `hub_ooda_remove_echo_direct_command=4`
- `driverpool_ooda_remove_echo_direct_dispatch=4`
- `driverpool_trigger_smd_update=8`
- `agent_ooda_trigger_smd_update=8`
- `agent_ooda_trigger_echo_direct_remove=8`
- `agent_ooda_remove_echo_cache_lookup=6`
- `clear_echo_smd_output=4`
- `source=cache_context=4`
- `generate_echo_event_remove=4`
- `redis_apply_remove_frame=6`
- `agent_ooda_trigger_drop_echo_direct=157`

关键日志：

- `generate_echo_event_remove ... source=cache_context count=1`
- `clear_echo_smd_output reason=ooda_remove_echo_direct_cache ... source=cache_context events=1 remove_events=1`
- `agent_ooda_remove_echo_cache_lookup ... candidates=1 cleared=1 suppressed=0 missing_smd=0 cache_context=1`
- 重复 remove 后出现 `candidates=0 cleared=0 missing_smd=0`，表示前一次已清理缓存，没有继续误清。

判读：

- gaeactor 内部 remove 链路已经从 Redis remove 收敛到实际清理回波输出。
- 本轮未修改 `LaViC3DWEB`，也没有向 usage=8 检测面或航线数据发送清空语义。
- 仍需 WebSocket 180 秒采样确认前端通道收到 usage=1 空回波和 relation remove。

### 第四轮 WebSocket 验证：前端通道收到回波 remove

旁路 WebSocket 抓包：

- URL：`ws://127.0.0.1:7980/api/v1/lavic-core/connect/sr_233939915474141185`
- 时长：180 秒
- 总帧数：`41685`
- 0x07 感知域面：`5139`
- 0x17 关系线：`392`
- 解码错误：`0`

关键统计：

- 0x07 usage=1 回波面：`399` 次非空，`6` 次空面。
- 0x17 usage=1 回波关系：`386` 次 update，`6` 次 remove。
- 0x07 usage=8 检测面：`4734` 次非空，`0` 次空面。

第一条回波空面：

- `sim=1922999999`
- `src=233169447719174205`
- `sourceSmd=17393886470188689400`
- `modsig=4391774746919482625`
- `usage=1`
- `polygons=0`
- `hexes=0`

第一条回波关系 remove：

- `usage=1`
- `relationtype=3`
- `refershtype=2`
- `updatetimestamp=1786524149288`

180 秒后日志计数：

- `agent_ooda_cache_echo_direct_update=766`
- `sensor_ooda_remove_echo_direct_publish=20`
- `hub_ooda_remove_echo_direct_command=20`
- `driverpool_ooda_remove_echo_direct_dispatch=20`
- `driverpool_trigger_smd_update=40`
- `agent_ooda_trigger_smd_update=40`
- `agent_ooda_trigger_echo_direct_remove=40`
- `agent_ooda_remove_echo_cache_lookup=30`
- `clear_echo_smd_output=20`
- `source=cache_context=20`
- `generate_echo_event_remove=20`
- `redis_apply_remove_frame=14`
- `agent_ooda_trigger_drop_echo_direct=773`
- `missing_smd=1`：`0`

最终判读：

- `ooda remove -> SensorClusterService -> hub -> DriverPool -> AgentDataDriver -> WebSocket` 链路已经闭环。
- WebSocket 已收到 usage=1 空回波和 usage=1 relation remove。
- 同一窗口内 usage=8 检测没有空面，说明这次修复没有发送检测/航线类清理语义。
- 后续若仍出现航线消失，应按前端对象生命周期单独排查，但本轮 gaeactor remove 数据链路已经收敛。

## 2026-08-12 18:28 CST 第五轮：对齐“出感知域后约 20s 才清理”的链路

用户补充现象：

- 不是 remove 链路触发后延迟 20s。
- 是火源已经离开 UAV 感知域约 20s 后，前端回波才消失。

第五轮假设：

- 上一轮日志只能证明 `sensorcluster invalid/Redis OODA remove -> WebSocket clear` 不是 20s，实际只有约 2-5s。
- 20s 更可能发生在“几何出感知域 -> sensorcluster 收到 invalid/remove”之前。
- 代码检查发现 `ConnectionGraph::updateSensingGraph()` 会把 `E_EVENT_MODE_REMOVE` 写入 Redis；但 `SensingConnectionHash::update_sensing_connection()` 对本轮扫描第一次看到的 invalid/REMOVE 连接直接忽略。
- 结果是 sensorcluster 可能看不到即时出域 REMOVE，只能等后续 stale/timeout 链路触发，因此表现为稳定延后。

第五轮修改：

- `GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp`
  - 在 `update_A_alpha_B_to_sensorcluster_input()` 对所有 `E_EVENT_MODE_REMOVE` 记录：
    - `[GAEA-841][outdomain_remove] instagent_sensing_graph_input`
    - 字段：event_type、usage、sensor、entity、modsig、field、distance、sensor_sim、entity_sim、wall_ms。
- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionGraph.cpp`
  - 在 `updateSensingGraph()` 对所有 REMOVE 记录：
    - `[GAEA-841][outdomain_remove] graph_update_sensing`
    - 字段：event_type、redis_update、usage、sensor、entity、modsig、field、distance、sensor_sim、entity_sim、wall_ms。
  - 在 `getSensingConnectionHash()` 扫描到 REMOVE 时记录：
    - `[GAEA-841][outdomain_remove] graph_hash_remove_seen`
  - 在输出 invalid 列表时记录：
    - `[GAEA-841][outdomain_remove] graph_hash_invalid_emit`
  - 修正 `SensingConnectionHash::update_sensing_connection()`：
    - 新连接即使是 REMOVE，也插入 `scs` 并以 `bValid=false` 标记。
    - 这样 `get_invalid_sensing_connections()` 可以把 Redis 中首次扫描到的 REMOVE 交给 sensorcluster。
- `GaeactorEngineDynaModex/dyniel/sensorcluster-plugins/sensorcluster_direct/sensorcluster_direct.cpp`
  - 在 echosense invalid 列表消费前记录：
    - `[GAEA-841][outdomain_remove] sensorcluster_invalid_echo_connection`
    - 字段：sensorCoreId、target、agent_bid、modsig、field、raw_valid、distance、sensor_sim、entity_sim、wall_ms。

第五轮预期验证：

- 如果出感知域已经产生即时 REMOVE，日志应出现：
  - `instagent_sensing_graph_input -> graph_update_sensing -> graph_hash_remove_seen -> graph_hash_invalid_emit -> sensorcluster_invalid_echo_connection -> invalid_echosense reason=invalid_connection`。
- 如果 `instagent_sensing_graph_input` 没出现，但 stale 仍出现，则说明几何出域没有生成 REMOVE，下一轮应继续上溯到 sensingmedia/事件生成层。
- 如果以上链路出现，出感知域到 OODA remove 的延迟应从约 20s 收敛到 sensorcluster 扫描周期级别，当前配置约 `sensorcluster_deal_interval=800ms`，后续 WebSocket clear 仍应保持前轮观测的 2-5s 范围。

### 第五轮构建部署

时间：`2026-08-12 18:28-18:36 CST`

命令：

```bash
cd LaViCDeploy
BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh
./scripts/dev/redeploy-static-engine.sh
```

结果：

- Release 编译退出码：`0`。
- 产物：
  - `gaeactor-build/dist/gaeactor_release_develop_linux_amd64.tar.gz`
  - `gaeactor-build/dist/gaeactor_release_develop.tar.gz`
- 静态 engine redeploy 退出码：`0`。
- 新 static gaeactor 启动并通过 smoke：
  - `static-gaeactor-hub`：`127.0.0.1:19088`
  - `static-gaeactor-manager`：`127.0.0.1:19089`
  - 后端 `7980/7981/7982` 均通过。

### 第五轮运行验证

启动命令：

```bash
curl -sS -X POST http://127.0.0.1:7982/startSimulation \
  -H 'Content-Type: application/json' \
  -H 'X-UserId: 229023529002975232' \
  --data '{"simulationId":"sostep_233169447725072385","startType":"simulation"}'
```

结果：

- 新 record：`sr_233940857421889541`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 183857_sr_233940857421889541_start.log`

当前计数：

- `outdomain_remove=3`
- `instagent_sensing_graph_input=2`
- `sensorcluster_invalid_echo_connection=1`
- `invalid_echosense reason=invalid_connection=1`
- `stale_echosense_invalid=1`
- `sensor_ooda_remove_echo_direct_publish=2`
- `clear_echo_smd_output=2`
- `generate_echo_event_remove=2`
- `agent_ooda_trigger_echo_direct_remove=4`

关键样例：

- `stale_echosense_invalid ... input_sim=48 prev_sim=48 cur_sim=51.1 stale_gap=3.1`
- `clear_echo_smd_output ... latest_event_sim=48 cur_sim=51.7`
- `instagent_sensing_graph_input event_type=2 usage=1 ... distance=1243.54 sensor_sim=48 entity_sim=48 wall_ms=48000`
- `sensorcluster_invalid_echo_connection ... raw_valid=3 distance=1243.54 sensor_sim=48 entity_sim=48 wall_ms=48000`
- `getTargetInfos` 当前返回 `[]`。

判读：

- 新 record 未复现“出域后稳定 20s”这个延迟；当前可见的是 stale 后约 2.3-3.1s 进入 OODA remove，后续 clear 约 0.6s。
- 但当前运行路径是 `USING_TRANS_BY_ECAL`，`Instagent` 的 sensing graph REMOVE 先进入 `ConnectionChannels`，不是直接进入 `ConnectionGraph`。
- 因此第五轮 `ConnectionGraph` 日志不能覆盖真实运行路径，需要继续在 `ConnectionChannels` 标记：
  - publish REMOVE
  - subscribe/remove 内存连接
  - sensorcluster 扫描时 invalid emit

### 修改记录 18：补齐 ECAL ConnectionChannels remove 链路日志

时间：`2026-08-12 18:41 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionChannels.cpp`

改动：

- `publish_updateSensingGraph()` 对 `E_EVENT_MODE_REMOVE` 记录：
  - `[GAEA-841][outdomain_remove] channel_publish_sensing`
- `subscribe_updateSensingGraph()` 收到 `E_EVENT_MODE_REMOVE` 并删除内存 sensing connection 前记录：
  - `[GAEA-841][outdomain_remove] channel_subscribe_remove_sensing`
- `getSensingConnectionHash()` 输出 invalid 列表前记录：
  - `[GAEA-841][outdomain_remove] channel_hash_invalid_emit`

第六轮预期验证：

- ECAL 路径下完整链路应变为：
  - `instagent_sensing_graph_input -> channel_publish_sensing -> channel_subscribe_remove_sensing -> channel_hash_invalid_emit -> sensorcluster_invalid_echo_connection -> invalid_echosense reason=invalid_connection`
- 如果 `instagent_sensing_graph_input` 在火源真正出域时不出现，只能等 `stale_echosense_invalid`，则下一步继续上溯到 sensingmedia/物理连接生成层，定位为什么几何出域没有即时事件。

### 第六轮运行验证：ECAL 链路已打通，但 20s 延迟发生在更上游

时间：`2026-08-12 18:50-18:58 CST`

record：`sr_233940949897641985`

日志：

- `LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 185042_sr_233940949897641985_start.log`
- DB：
  - `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608121050-sostep_233169447725072385/sr_233940949897641985/debugdata/gaeactor_data.db`

关键计数：

- `instagent_sensing_graph_input=10`
- `channel_publish_sensing=10`
- `channel_subscribe_remove_sensing=40`
- `channel_hash_invalid_emit=5`
- `sensorcluster_invalid_echo_connection=5`
- `stale_echosense_invalid=5`
- `clear_echo_smd_output=10`

关键结论：

- ECAL remove 链路已经闭合；一旦 `Instagent` 有 remove 输入，`ConnectionChannels -> sensorcluster -> OODA -> clear_echo_smd_output` 是秒级完成。
- 示例：`target=233169447719174210` 在 `input_sim=48` 后，`stale_echosense_invalid` 于 `cur_sim=51.1` 出现，`clear_echo_smd_output` 于 `cur_sim=51.8` 完成。
- DB 中 echosense valid 仍存在 `dist=1243.54` 的记录，说明 `distance>1200` 时仍可能作为 valid 输入进入 sensorcluster；用户反馈的约 20s 延迟应发生在“几何出域 -> Instagent remove 输入”之前。

### 修改记录 19：清理 InstSensingMedia 空 polygon 时的旧缓存

时间：`2026-08-12 19:01 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/instagent/InstSensingMedia.cpp`

改动：

- 修正 `sense()` 中当前 polygon 为空时的缓存清理条件。
- 旧逻辑只有旧缓存本身为空时才 clear，导致旧 `m_h3indexlist` / `polygon_` 可能保留。
- 新逻辑在当前 polygon 为空时清理非空旧缓存，并记录：
  - `[GAEA-841][sensingmedia_empty] clear_cached_empty_polygon`

第七轮结果：

- record：`sr_233941080422023169`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 190718_sr_233941080422023169_start.log`
- `sensingmedia_empty=0`
- `valid rows dist>=1200` 仍可由原 valid 链路产生，说明本场景中不是 empty polygon 缓存导致主要延迟。

### 修改记录 20：补充 sensorcluster near-boundary valid 输入日志

时间：`2026-08-12 19:14 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/sensorcluster-plugins/sensorcluster_direct/sensorcluster_direct.cpp`

改动：

- 对 `ECHOSENSE` 且 `distab_ >= 950m` 的 valid 输入记录：
  - `[GAEA-841][sensorcluster_direct] valid_echosense_near_boundary`
- 字段包括：target、agent_bid、modsig、raw_valid、distance、input_sim、prev_sim、cur_sim、age。

第八轮结果：

- record：`sr_233941173870592000`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 191911_sr_233941173870592000_start.log`
- `valid_echosense_near_boundary=10`
- `stale_echosense_invalid=1`
- 关键证据：
  - `distance=1243.54 input_sim=48 raw_valid=3` 被 sensorcluster 当 valid 输入重复看到。
  - 直到 `cur_sim=51.1` 才由 `stale_echosense_invalid` 触发 invalid。
- 结论：20s 体感延迟对应的是上游没有在出域时发布 remove，sensorcluster 只能等待重复旧 valid 变 stale。

### 修改记录 21：Instagent 按半径越界强制转 REMOVE，首版取错半径

时间：`2026-08-12 19:22 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp`

改动：

- 在 `update_A_alpha_B_to_sensorcluster_input()` 增加 echosense 越界保护：
  - valid/update 输入在半径外时改为 `E_EVENT_MODE_REMOVE`。
  - 记录 `[GAEA-841][outdomain_remove] instagent_force_echosense_radius_remove`。

第九轮结果：

- record：`sr_233941244641345541`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 192811_sr_233941244641345541_start.log`
- 结果不接受：
  - 日志显示 `radius=200`，而目标场景有效 sensing 半径应为 `1200`。
  - DB 中大量 `dist>200` 被写成 `bvalid=2`，属于过度清理。
- 结论：
  - `PARAM_wave_direction_radius` 是波/媒体参数，不等于当前 agent sensing 域半径。
  - 必须改为从当前 `InstSensingMedia` 实例读取 `custom_radius()`。

### 修改记录 22：Instagent 越界 remove 改用 InstSensingMedia::custom_radius()

时间：`2026-08-12 19:31 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp`

改动：

- 通过 `sensingmedia_or_null(modsig)->custom_radius()` 获取有效 sensing 半径。
- 半径不可解析时不强制 remove。
- 日志字段改为同时记录：
  - `sensing_radius`
  - `wave_radius`

第十轮结果：

- record：`sr_233941313027637251`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 193652_sr_233941313027637251_start.log`
- DB：
  - `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608121136-sostep_233169447725072385/sr_233941313027637251/debugdata/gaeactor_data.db`
- 关键计数：
  - `instagent_force_echosense_radius_remove=7`
  - `sensing_radius=1200=7`
  - `valid rows dist>=1200=0`
  - `remove rows dist>=1200` 包含 sim `47.9/48.0/112.5/112.6/118.1/118.2`
- 关键结论：
  - 原 `distance=1217/1243m` 的 valid 输入已在 Instagent 阶段转为 remove。
  - `clear_echo_smd_output` 从 `latest_event_sim=48` 到 `cur_sim=48.5`，已从约 20s 等待收敛到约 0.5 sim 秒。
- 剩余问题：
  - `stale_echosense_invalid` 仍会对域内距离如 `1082m/1086m/1108m` 触发 invalid，造成域内闪断。

### 修改记录 23：降级 sensorcluster stale fallback，避免域内误清

时间：`2026-08-12 19:40 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/sensorcluster-plugins/sensorcluster_direct/sensorcluster_direct.cpp`

改动：

- 将重复旧 valid 输入超过 `target_residence_s=2.0` 的处理从“发布 invalid”改为“只记录观测日志并跳过本轮插值”。
- 日志从：
  - `[GAEA-841][sensorcluster_direct] stale_echosense_invalid`
- 改为：
  - `[GAEA-841][sensorcluster_direct] stale_echosense_duplicate_observed`
- 不再写 `m_invalid_echo_input_sim_timestamps`，不再发布 `invalid_echosense reason=stale_echosense_timestamp`。
- 真正 remove 保持由两条链路触发：
  - Instagent 半径外强制 remove。
  - sensorcluster invalid 列表中的显式 invalid connection。

第十一轮构建部署：

```bash
cd LaViCDeploy
BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh
./scripts/dev/redeploy-static-engine.sh
```

结果：

- Release 编译退出码：`0`。
- redeploy 通过 smoke：
  - `static-gaeactor-hub`：`127.0.0.1:19088`
  - `static-gaeactor-manager`：`127.0.0.1:19089`
  - backend `7980/7981/7982` 均通过。

第十一轮验证：

- record：`sr_233941370070958085`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 194408_sr_233941370070958085_start.log`
- DB：
  - `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608121144-sostep_233169447725072385/sr_233941370070958085/debugdata/gaeactor_data.db`

最终日志计数：

- `instagent_force_echosense_radius_remove=21`
- `sensing_radius=1200=21`
- `stale_echosense_invalid=0`
- `stale_echosense_duplicate_observed=252`
- `invalid_echosense reason=stale_echosense_timestamp=0`
- `sensorcluster_invalid_echo_connection=5`
- `invalid_echosense reason=invalid_connection=4`
- `clear_echo_smd_output=10`
- `generate_echo_event_remove=10`

最终 DB 统计：

- `sensingconnection where frq_usg_=1`：
  - `bvalid=2 count=11 min_sim=47.9 max_sim=118.2 min_dist=1205.3058 max_dist=1243.6926`
  - `bvalid=3 count=314 min_sim=42.5 max_sim=118.0 min_dist=159.0083 max_dist=1192.8578`
- `valid dist>=1200`：`0`
- `remove dist<1200`：`0`
- `targetinfomation bvalid=0`：
  - target `233169447719174210` at sim `47.4670001`
  - target `233169447719174210` at sim `117.832`

当前结论：

- 用户描述的“火源离开感知域约 20s 后才消失”可以匹配旧链路：上游越界没有显式 remove，sensorcluster 只能等待 stale/缓存超时。
- 当前版本中，半径外输入在 Instagent 阶段直接转 remove，`distance>=1200` 不再以 valid 进入 DB。
- 域内重复旧输入不再触发 OODA remove；所有 DB remove 均在 `distance>=1200`。
- 当前收敛标准满足：
  - 没有半径外 valid。
  - 没有半径内 remove。
  - 没有 stale invalid。
  - remove/clear 从约 20s 等待收敛到显式 remove 后的秒级链路。

### 第十二轮分析：双火源下第二条回波残留

时间：`2026-08-12 22:55 CST`

用户反馈：

- 场景中有两个火源，因此会产生两个独立回波。
- 当前仍有明显回波残留。

最新记录：

- record：`sr_233942792539930626`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 224500_sr_233942792539930626_start.log`
- DB：
  - `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608121445-sostep_233169447725072385/sr_233942792539930626/debugdata/gaeactor_data.db`

双火源 key：

- `233169447719174208 -> 233169447719174202`，modsig `-8703123104248661512`
- `233169447719174210 -> 233169447719174205`，modsig `8641169174536977682`

日志统计：

- `instagent_force_echosense_radius_remove=140`
- `sensorcluster_invalid_echo_connection=31`
- `stale_echosense_duplicate_observed=1824`
- `stale_echosense_invalid=0`
- `clear_echo_smd_output=62`
- `generate_echo_event_remove=62`

分 target 现象：

- `233169447719174210`
  - `targetinfomation bvalid=0 count=28`
  - 后续 invalid/clear 持续产生，链路相对完整。
- `233169447719174208`
  - `targetinfomation bvalid=0 count=4`
  - 后续 sensingconnection 仍持续出现 `bvalid=2` remove rows，例如 sim `536.2/662.6/764.9/.../1908.5`。
  - 但 `targethanding` 最新仍为 `bvalid=1`，最新 valid sim 为 `1942.2469999`。
  - 日志中该 key 出现大量 `stale_echosense_duplicate_observed`，末端 stale gap 达 `80s+`，但因为第 23 轮把 stale fallback 降级为只记录日志，没有补发 target invalid。

结论：

- 第 22 轮“半径外强制 remove”方向有效，但只覆盖 `distance >= sensing_radius` 的显式越界。
- 第 23 轮把 stale fallback 完全关闭的方向不完整：它避免了域内误清，但双火源场景下第二个火源的旧 valid 回波会在 invalid/clear 后重新把 target 拉回 valid。
- 当前残留不是前端问题，也不是航线清理问题，而是 `sensorcluster_direct -> targetinfomation/OODA` 之间缺少按 `(handling,target)` 的旧输入屏蔽。

### 修改记录 24：恢复带 guard 的 stale invalid，并阻止旧 valid revalidate

时间：`2026-08-12 23:03 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/sensorcluster-plugins/sensorcluster_direct/sensorcluster_direct.cpp`

改动：

- `publish_invalid_echosense_target()` 在发布任意 echosense invalid 后，记录：
  - key：`(handling_agnt_ids_hash_key, target)`
  - value：invalid 对应的 `echosensesc->asim_timestamp_`
- valid 处理入口已有 `skip_stale_echosense_revalid` guard；现在 invalid 发布后该 guard 会真正生效，阻止同一旧 `input_sim` 的 valid 再次把 target 拉回。
- stale duplicate 处理改为两级：
  - `target_residence_s=2.0` 后继续记录 `stale_echosense_duplicate_observed`。
  - `stale_invalid_grace_s=8.0` 后发布 `invalid_echosense reason=stale_echosense_timestamp`，并记录 `stale_echosense_invalid`。
- `stale_echosense_invalid` 发布后清理 `m_extras`，后续必须等待新 `input_sim` 才允许重新 valid。

预期：

- 两个火源各自独立按 `(handling,target)` 清理，不影响航线。
- 显式 remove 后旧 valid 不再复活。
- 无显式 remove 但旧输入长期重复时，最多等待约 `8` 个仿真秒补发 invalid，不再依赖约 `20s+` 的自然超时。

第十二轮验证：

- record：`sr_233943156462387202`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 233117_sr_233943156462387202_start.log`
- DB：
  - `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608121531-sostep_233169447725072385/sr_233943156462387202/debugdata/gaeactor_data.db`
- 构建部署：
  - `BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh` 退出码 `0`
  - `./scripts/dev/redeploy-static-engine.sh` 通过 smoke

日志结果：

- 总计：
  - `stale_echosense_invalid=4`
  - `invalid_echosense reason=stale_echosense_timestamp=4`
  - `invalid_echosense reason=invalid_connection=11`
  - `clear_echo_smd_output=24`
  - `generate_echo_event_remove=24`
  - `instagent_force_echosense_radius_remove=38`
- target `233169447719174208`：
  - `stale_echosense_invalid=4`
  - `invalid_echosense reason=stale_echosense_timestamp=4`
  - `invalid_echosense reason=invalid_connection=4`
  - `clear_echo_smd_output=4`
  - `generate_echo_event_remove=4`
  - 关键样例：
    - `invalid_connection sim=341 input_sim=341 guard_sim=341`
    - `stale_echosense_timestamp sim=341.549 input_sim=341 guard_sim=341`
    - `clear_echo_smd_output latest_event_sim=341 cur_sim=351.1`

DB 结果：

- `targetinfomation` 中 target `233169447719174208` 只落到了：
  - invalid sim `112.299/112.951/214.499/215.304`
  - 最新 targetinfo 仍为 valid sim `340.751`
- 同一时段日志已经显示 target `233169447719174208` 在 sim `341/341.549` 发布 invalid，并在 sim `351.1` 清理 OODA echo。
- `gaeactor_data.db-journal` 在停止后仍存在，说明当前 DB snapshot 不能完整代表最后一段运行期状态。

当前结论：

- 修改记录 24 已经把第二个火源的 stale invalid/OODA clear 链路打通，但最终呈现仍可能卡在 targetinfo publish/subscribe/落库链路。
- 下一轮需要在 `ConnectionChannels::publish_updateTargetInfoList()`、`subscribe_updateTargetInfoList_callback()`、`subscribe_updateTargetInfoList()` 增加 `[GAEA-841][targetinfo_flow]` 日志，确认 invalid 是否进入 targetinfo 通道。

### 修改记录 25：标记 targetinfo 发布/接收链路

时间：`2026-08-12 23:49 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionChannels.cpp`

改动：

- 新增 `should_trace_gaea841_targetinfo()`，只跟踪：
  - invalid targetinfo
  - 双火源相关 target/source：`233169447719174208/233169447719174210/233169447719174202/233169447719174205`
- 在 `publish_updateTargetInfoList()` 增加：
  - `[GAEA-841][targetinfo_flow] publish_updateTargetInfoList`
- 在 proto callback 增加：
  - `[GAEA-841][targetinfo_flow] subscribe_updateTargetInfoList_callback`
- 在内存订阅入口增加：
  - `[GAEA-841][targetinfo_flow] subscribe_updateTargetInfoList`
  - 记录 `erase_info_enabled`，确认 `USING_ERASE_INFO` 编译状态。
- 在 targethanding agentdetect 转换前增加：
  - `[GAEA-841][targetinfo_flow] subscribe_targethanding_agentdetect`

验证目的：

- 区分 `341` 附近 invalid 是：
  - sensorcluster 没有 publish；
  - publish 了但 eCAL/proto callback 没收到；
  - 收到了但 targethanding/DB 没更新。

第十三轮 targetinfo_flow 验证：

- record：`sr_233943316066926593`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-12 235134_sr_233943316066926593_start.log`

关键结果：

- `targetinfo_flow=612`
- target `233169447719174208`：
  - `stale_echosense_invalid=1`
  - `invalid_echosense reason=stale_echosense_timestamp=1`
  - `invalid_echosense reason=invalid_connection=1`
  - `clear_echo_smd_output=1`
  - `targetinfo_flow=424`
- target `233169447719174210`：
  - `invalid_echosense reason=invalid_connection=2`
  - `clear_echo_smd_output=3`
  - `targetinfo_flow=192`

链路样例：

- target `233169447719174208`
  - `invalid_echosense reason=stale_echosense_timestamp sim=112.602 input_sim=112.4 guard_sim=112.4`
  - `publish_updateTargetInfoList ... sim=112.602 bvalid=0`
  - `subscribe_updateTargetInfoList ... sim=112.602 bvalid=0 erase_info_enabled=0`
  - `subscribe_targethanding_agentdetect ... bvalid=0`
  - `clear_echo_smd_output latest_event_sim=112.4 cur_sim=123.8`
- target `233169447719174210`
  - `invalid_echosense reason=invalid_connection sim=118.202 input_sim=118.1 guard_sim=118.1`
  - `publish_updateTargetInfoList ... bvalid=0`
  - `subscribe_updateTargetInfoList_callback ... bvalid=0`
  - `subscribe_targethanding_agentdetect ... bvalid=0`

结论：

- targetinfo 通道已经确认不是断链：invalid 能从 sensorcluster publish 到 subscribe callback、内存 subscribe 和 targethanding agentdetect。
- 当前 `USING_ERASE_INFO` 未开启，`erase_info_enabled=0`。invalid 不走 erase 分支，但会以 `bvalid=0` 更新 targetinfo 和 agentdetect。
- 第 24 轮 stale invalid 已把第二火源 remove 链路接通；剩余主要是触发时延。

### 修改记录 26：stale invalid grace 从 8.0 收紧到 6.0

时间：`2026-08-13 00:00 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/sensorcluster-plugins/sensorcluster_direct/sensorcluster_direct.cpp`

依据：

- target `233169447719174208` 的 stale duplicate 采样点为：
  - `stale_gap=4.7`
  - `stale_gap=7.7`
  - `stale_gap=10.7`
- `8.0` 阈值导致实际在 `10.7` 才触发 invalid。
- `6.0` 阈值会在 `7.7` 触发，同时避开 `4.7` 这一档，降低域内误清风险。

预期：

- 第二火源旧回波清理从约 `10.7` 仿真秒提前到约 `7.7` 仿真秒。
- 不恢复早期 `2.0` 秒 stale invalid 的过度清理风险。

第十四轮验证：

- record：`sr_233943430609829893`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 000608_sr_233943430609829893_start.log`
- DB：
  - `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608121606-sostep_233169447725072385/sr_233943430609829893/debugdata/gaeactor_data.db`

关键结果：

- 总计：
  - `stale_echosense_invalid=1`
  - `invalid_echosense reason=stale_echosense_timestamp=1`
  - `invalid_echosense reason=invalid_connection=3`
  - `clear_echo_smd_output=6`
  - `generate_echo_event_remove=6`
  - `instagent_force_echosense_radius_remove=6`
  - `targetinfo_flow=600`
- target `233169447719174208`：
  - `stale_echosense_invalid=1`
  - `invalid_echosense reason=stale_echosense_timestamp=1`
  - `clear_echo_smd_output=1`
  - `stale_gap=7.6` 时触发 stale invalid，符合 `6.0` 阈值预期。
- target `233169447719174210`：
  - `invalid_echosense reason=invalid_connection=2`
  - `clear_echo_smd_output=3`
  - 出现 `118.052 bvalid=0` 后，在 `183.6/184.428/185.227/186.026/186.825/187.626` 又连续 `bvalid=1`，随后 `187.626 bvalid=0`。

DB 结果：

- `targetinfomation`：
  - target `233169447719174208` 最新两条为 `bvalid=0`，sim `112.457/112.399`。
  - target `233169447719174210` 有 `118.052 bvalid=0`，但 `183.6` 到 `187.626` 又出现连续 `bvalid=1`，最后 `187.626 bvalid=0`。
- `targethanding`：
  - target `233169447719174210` 最新行仍为顶层 `bvalid=1`，但 `agentdetectstr` 已经是 `id:233169447719174205 ... bvalid:0`。
  - 这说明 invalid 已进入 agentdetect 子链路，但 targethandling 顶层状态没有同步拉低，可能造成呈现/下游仍认为目标有效。

结论：

- 修改记录 26 已验证生效：第二火源 stale invalid 从上一轮约 `10.7s` 提前到本轮约 `7.6s`。
- 当前未收敛的主要问题从“stale invalid 触发太晚”转为两类：
  - target `233169447719174210` 的真实/疑似二次进入感知域会重新产生 valid，不能用长时间 quarantine 粗暴压制，否则会误伤真实二次感知。
  - invalid 后 `targethandinghandleinfo.bvalid`/location valid 未稳定同步为 false，导致 top-level target 状态可能残留。

### 修改记录 27：同步 agentdetect invalid 到 targethandling 顶层状态

时间：`2026-08-13 00:25 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionChannels.cpp`

改动：

- `targethandinghandleinfo::targethandinghandleinfo()` 显式初始化 `bvalid=false`，避免新建结构使用未初始化状态。
- 新增 `count_active_agentdetects()`，用于统计同一 `(target, handling)` 下仍为 active 的探测源数量。
- `subscribe_TargetHandingInformation_agentdetect()` 写入 `agentdetect_type=false` 后：
  - 若 `active_count=0`，同步设置 `targethandinghandleinfo.bvalid=false`。
  - 同步设置 `location.bvalid_=false`，避免旧位置继续被下游认为有效。
  - 新增 `[GAEA-841][targetinfo_flow] subscribe_targethanding_agentdetect_applied` 日志，记录 `active_count/top_bvalid/location_valid`。
- `subscribe_TargetHandingInformation_content()` 改为按本次 `pData->bvalid_` 更新 location：
  - valid 帧刷新 location。
  - invalid 帧将 `location.bvalid_=false`。
  - 避免旧逻辑因“上一帧 top bvalid=false”导致真实 re-entry 第一帧不能刷新 location。
- 新增 `[GAEA-841][targetinfo_flow] publish_targethanding_content` 与 `subscribe_targethanding_content` 日志，直接验证 content 层是否发出并应用 `bvalid=0`。

预期：

- 两个火源仍按各自 `(handling,target)` 独立 remove，不互相清理。
- invalid 后 targetinfo、agentdetect、targethandling content 三层都能看到 `bvalid=0`。
- 若后续 `233169447719174210` 是真实二次进入感知域，则会重新 valid；若不是，则下一轮日志会继续暴露 revalidation 来源。

第十五轮验证：

- record：`sr_233943575858053123`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 002436_sr_233943575858053123_start.log`
- DB：
  - `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608121624-sostep_233169447725072385/sr_233943575858053123/debugdata/gaeactor_data.db`
- 构建部署：
  - `BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh` 退出码 `0`
  - `./scripts/dev/redeploy-static-engine.sh` 通过 smoke

日志结果：

- 新增日志均出现：
  - `subscribe_targethanding_agentdetect_applied=390`
  - `publish_targethanding_content=78`
  - `subscribe_targethanding_content=312`
- target `233169447719174208`：
  - 第一段：`112.52 stale_echosense_timestamp -> content_bvalid=0 -> clear latest_event_sim=112.4 cur_sim=120.5`
  - 第二段：`214.865 stale_echosense_timestamp -> content_bvalid=0 -> clear latest_event_sim=214.3 cur_sim=222.6`
  - invalid 后均出现 `agentdetect_valid=0 active_count=0 top_bvalid=0 location_valid=0`。
- target `233169447719174210`：
  - `47.846 invalid_connection -> content_bvalid=0`
  - `117.315 invalid_connection -> content_bvalid=0 -> clear latest_event_sim=118.1 cur_sim=118.1`
  - `187.681 invalid_connection -> content_bvalid=0 -> clear latest_event_sim=188.4 cur_sim=188.4`
  - 停止前继续跑到 `257.851 invalid_connection -> content_bvalid=0 -> clear latest_event_sim=258.6 cur_sim=258.6`
  - 每次 invalid 后均出现 `agentdetect_valid=0 active_count=0 top_bvalid=0 location_valid=0`。

DB 结果：

- `targetinfomation` 最新状态已经正确落 invalid：
  - target `233169447719174208` 最新为 `214.299 bvalid=0`。
  - target `233169447719174210` 最新为 `257.851 bvalid=0`。
- `targethanding` 最新仍停留在上一条 valid：
  - target `233169447719174208` 最新顶层 `bvalid=1`，`agentdetectstr bvalid:1`。
  - target `233169447719174210` 最新顶层 `bvalid=1`，`agentdetectstr bvalid:1`。

结论：

- 修改记录 27 在 runtime 内存链路已经生效：targethandling content 和 agentdetect 顶层状态都能被同步置为 invalid。
- DB/process-monitor 残留不是 sensorcluster/OODA 未触发，而是 `get_all_target_handling_handleinfos(querytargethandingids)` 查询单个 target 时过滤掉了 `bvalid=false` 的 targethandling，导致 monitor 收到 invalid 事件后拿不到 invalid 对象保存，只能停留在上一条 valid。

### 修改记录 28：targethandling 单点查询允许返回 invalid 状态

时间：`2026-08-13 00:42 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionChannels.cpp`

改动：

- `ConnectionChannels::get_all_target_handling_handleinfos(querytargethandingids)` 在 query 非空时不再过滤 `_targethandinghandleinfo.bvalid`。
- 保持 query 为空的全量分支原有行为。
- 新增 `[GAEA-841][targetinfo_flow] get_targethanding_info` 日志，记录 query 返回的 `top_bvalid/location_valid`。

原因：

- `gaeactor-process-monitor::update_targethanding_slot()` 收到 targethandling content/agentdetect 事件后，会调用 `get_all_target_handling_handleinfos({key})` 获取当前 target 状态再落 DB。
- 原实现只返回 `bvalid=true` 的对象，invalid 帧被直接过滤，导致 DB 和任何基于该查询的呈现层无法看到 top-level invalid。

预期：

- invalid 后 process-monitor 能保存 `targethanding.bvalid=0` 和 `locationbvalid_=0`。
- 控制台/下游如果依赖同一 query 读取 targethandling，也能看到 invalid 状态并刷新掉旧目标。

第十六轮验证：

- record：`sr_233943700169228289`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 004025_sr_233943700169228289_start.log`
- DB：
  - `LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608121640-sostep_233169447725072385/sr_233943700169228289/debugdata/gaeactor_data.db`
- 构建部署：
  - `BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh` 退出码 `0`
  - `./scripts/dev/redeploy-static-engine.sh` 通过 smoke

日志结果：

- `get_targethanding_info` 已能在 invalid 后返回顶层 invalid：
  - target `233169447719174208`：`top_bvalid=0 location_valid=0` 出现 `98` 次。
  - target `233169447719174210`：`top_bvalid=0 location_valid=0` 出现 `132` 次。
- 两条目标仍各自独立：
  - target `233169447719174208`：`112.583 stale invalid -> 112.199 invalid_connection`，content/query 均为 invalid。
  - target `233169447719174210`：`117.381 invalid_connection`，content/query 均为 invalid。

DB 结果：

- target `233169447719174208`：
  - `targetinfomation` 最新：`112.199 bvalid=0`。
  - `targethanding` 最新：`bvalid=0, locationbvalid_=0, agentdetectstr bvalid:0`。
  - `targethanding` 计数：`bvalid=0` 共 `98` 条。
- target `233169447719174210`：
  - `targetinfomation` 最新：`117.381 bvalid=0`。
  - `targethanding` 最新：`bvalid=0, locationbvalid_=0, agentdetectstr bvalid:0`。
  - `targethanding` 计数：`bvalid=0` 共 `132` 条。

结论：

- 修改记录 28 验证通过：process-monitor/DB 已能保存 targethandling invalid，不再停留在上一条 valid。
- 两个火源对应的两个回波 key 独立清理，没有出现相互清理或航线清理。
- 当前日志量偏大，`get_targethanding_info` 在 query 循环中频繁打印，需要收窄为只打印 invalid query。

### 修改记录 29：收窄 targethandling query 诊断日志

时间：`2026-08-13 00:54 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionChannels.cpp`

改动：

- `get_all_target_handling_handleinfos(querytargethandingids)` 仍返回 valid/invalid 当前状态。
- `[GAEA-841][targetinfo_flow] get_targethanding_info` 改为仅在 `_targethandinghandleinfo.bvalid=false` 时打印。

原因：

- 第十六轮验证中 `get_targethanding_info=45952`，日志量过大。
- 调试关注点是 invalid 能否被 query/保存，valid 高频 query 不需要持续输出。

预期：

- 保留 invalid 查询证据。
- 明显降低后续仿真日志噪声。

### 修改记录 30：补齐生成回波输出 usage=8 的 remove

时间：`2026-08-13 00:54 CST`

用户反馈：

- 回波残留仍明显。
- 场景中有两个火源，会产生两个不同回波，需要确认修改方向是否仍正确。

第十六轮日志复盘：

- 两个火源仍是两条独立链路：
  - `233169447719174208 -> 233169447719174202`
  - `233169447719174210 -> 233169447719174205`
- `targetinfomation` 与 `targethanding` 对两个 target 的最新状态都已经能落到 `bvalid=0`。
- 新发现的残留点在 `sensingconnection` 反向输出链：
  - `233169447719174202 -> 233169447719174208` 有 usage=8 valid 历史行，remove 只落了 usage=1。
  - `233169447719174205 -> 233169447719174210` 最新仍有 `frq_usg_=8, bvalid_=3`，而对应 remove 是 `frq_usg_=1, bvalid_=2`。

问题判断：

- 之前修改方向只覆盖了 echosense 输入链与 targethandling 状态，方向不够完整。
- 可视残留更可能来自“生成后的 detection 回波输出链”，即反向 `agent -> fire source` 的 usage=8 connection 没收到同 usage remove。
- 两个火源不应合并处理，必须按各自 `(source_fire, echo_agent, modsig)` 独立 remove。

文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.h`

改动：

- 新增 `echo_remove_extra_output_usage()`：
  - 优先使用 cached event 的 entity sensor usage。
  - 若无法取得，回退到 `WAVE_PTY_USAGE_DETECTION`，用于清理生成回波输出。
- 新增 `generate_echo_event_remove_for_extra_usage()`：
  - 在原 usage=1 echosense remove 之外，额外生成一条 usage=8 remove。
  - 记录 `[GAEA-841][agentdatadriver] generate_echo_event_remove_extra_usage`，包含 `base_usage/extra_usage/sensor/entity/modsig`。
- `generate_echo_event_remove_from_cache()` 增加 `extra_output_usage` 参数：
  - 清 cache context 时同时发 echosense remove 与生成输出 usage remove。
- `deal_sense_update_immediately()` 的 cached remove 分支也补发 extra usage remove。

预期：

- 下轮 `sensingconnection` 中两条反向回波输出链的 latest usage=8 状态应变为 `bvalid_=2`。
- targetinfo/targethandling 仍保持第十六轮的 `bvalid=0` 收敛结果。
- 两个火源各自独立清理，不应影响航线或其他非回波对象。

验证：

- `BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh` 通过。
- `./scripts/dev/redeploy-static-engine.sh` 通过，static gaeactor 与 smoke checks 均正常。

### 第十七轮验证：usage=8 补发只对第二个火源收敛

时间：`2026-08-13 01:06 CST`

记录：

- `recordSig=sr_233943880559034369`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 010321_sr_233943880559034369_start.log`
- DB：`LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608121703-sostep_233169447725072385/sr_233943880559034369/debugdata/gaeactor_data.db`

本轮实际链路：

- 火源 A：`233169447719174202 -> 233169447719174208`，`modsig=5702262134331998978`。
- 火源 B：`233169447719174205 -> 233169447719174210`，`modsig=17671375641034213615`，SQLite signed 值为 `-775368432675338001`。

结果：

- 火源 B 收敛：
  - `source->echo usage=8` 最新行：`id=3465, sim=118.1999999, bvalid_=2`。
  - 同一时间点先有 valid：`id=3463, bvalid_=3`，随后 remove 覆盖为 latest。
- 火源 A 未收敛：
  - `source->echo usage=8` 最新行：`id=3359, sim=112.2999999, bvalid_=3`。
  - 同 pair 只有 `usage=1` remove：`id=3467, sim=112.2999999, bvalid_=2`。
- 日志显示火源 A 已打印 `generate_echo_event_remove_extra_usage reason=cache_context ... extra_usage=8`，但没有对应 `channel_publish_sensing usage=8`，说明 extra remove 在 agentdatadriver 发起后未稳定进入 sensing graph 出域写库链路。

结论：

- 修改记录 30 的方向正确但不完整：它能清第二个火源的 `usage=8` 输出链，但在 stale 触发的第一个火源链上，二次投递事件没有稳定到达 channel/graph。
- 问题进一步收敛为：`extra_usage` remove 不能只依赖 `generate_echo_event_dy_event -> DriverPool -> AgentDataDriver callback -> Instagent sensing graph` 的二次派发路径。

### 修改记录 31：extra usage remove 直接发布 sensing graph

时间：`2026-08-13 01:12 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.h`

改动：

- 新增 `publish_echo_event_remove_sensing_connection()`。
- `generate_echo_event_remove_for_extra_usage()` 在保留原 `generate_echo_event_dy_event()` 调试链路的同时，直接发布一条等价的 sensing graph remove：
  - sensor/entity 方向与生成回波输出一致：`source_agent -> echo_entity`。
  - usage 使用额外输出 usage，当前为 `WAVE_PTY_USAGE_DETECTION(8)`。
  - 只在 `E_EVENT_MODE_REMOVE` 时生效。
- 新增日志 `[GAEA-841][agentdatadriver] publish_echo_event_remove_sensing_connection`，记录 `reason/sensor/entity/smd/modsig/usage/event_type/distance/sim`。

原因：

- 第十七轮证明：仅“再投一次 event”在两个火源上表现不一致。
- 直接发布 sensing graph remove 可以避免同 key、同时间戳、多 usage 的二次派发不确定性，同时仍限制在 `extra_usage` remove，不改常规航线对象。

预期：

- 下一轮两个火源的 `source->echo usage=8` latest 都应为 `bvalid_=2`。
- 日志应同时出现：
  - `generate_echo_event_remove_extra_usage`
  - `publish_echo_event_remove_sensing_connection`
  - `channel_publish_sensing usage=8`

验证：

- `BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh` 通过。
- `./scripts/dev/redeploy-static-engine.sh` 通过，static gaeactor 与 smoke checks 均正常。

### 第十八轮验证：extra remove 已到 channel，但火源 A 未稳定落库

时间：`2026-08-13 01:25 CST`

记录：

- `recordSig=sr_233944033958232067`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 012251_sr_233944033958232067_start.log`
- DB：`LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608121722-sostep_233169447725072385/sr_233944033958232067/debugdata/gaeactor_data.db`

本轮实际链路：

- 火源 A：`233169447719174202 -> 233169447719174208`，`modsig=4256348963802588932`。
- 火源 B：`233169447719174205 -> 233169447719174210`，`modsig=9435322959851702595`，SQLite signed 值为 `-9011421113857849021`。

结果：

- 火源 B 收敛：
  - `source->echo usage=8` 最新行：`id=3523, sim=118.4999999, bvalid_=2`。
- 火源 A 未收敛：
  - `source->echo usage=8` 最新行：`id=3417, sim=112.3999999, bvalid_=3`。
  - `source->echo usage=1` 最新行：`id=3525, sim=112.3999999, bvalid_=2`。
- 但火源 A 日志已出现：
  - `publish_echo_event_remove_sensing_connection ... usage=8`
  - `channel_publish_sensing event_type=2 usage=8 sensor=233169447719174202 entity=233169447719174208`
  - `channel_subscribe_remove_sensing event_type=2 usage=8 sensor=233169447719174202 entity=233169447719174208`

结论：

- 修改记录 31 将 extra remove 推进到了 channel/subscribe 层。
- DB 未稳定落库的原因继续收敛为批量发布/过程数据保存链路中的 key 覆盖：`m_sensingConnections_array` 使用 `(bid, modsig, aid)`，不含 `usage`，同一 pair 的 `usage=1` 和 `usage=8` 在数组聚合中可能互相覆盖。
- 不宜立即大改全局 key 结构；先让 extra usage remove 即时发布，绕开批量数组等待窗口。

### 修改记录 32：extra usage remove 改为即时发布

时间：`2026-08-13 01:29 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`
- `docs/GAEA-841-remove-debug-log.md`

改动：

- `publish_echo_event_remove_sensing_connection()` 调用 `ConnectionChannels::publish_updateSensingGraph(..., bInArraySend=false)`。
- 目的：让 `usage=8` remove 立即发布到订阅/过程数据链路，而不是只放入批量数组等待后续 flush。

原因：

- 第十八轮已证明火源 A 的 `usage=8` remove 能到 channel，但 DB 仍保留 valid latest。
- 直接即时发布可以降低 `usage=1/usage=8` 同 key 聚合覆盖风险，同时改动面比重构 sensing graph key 更小。

预期：

- 下一轮火源 A/B 的 `source->echo usage=8` latest 都应为 `bvalid_=2`。
- 若仍失败，再考虑把 sensing graph 聚合 key 扩展到包含 `frq_usg_`。

### 第十九轮验证：两火源独立，第二火源 remove 后被 valid 回灌

时间：`2026-08-13 01:42 CST`

记录：

- `recordSig=sr_233944127075713026`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 013442_sr_233944127075713026_start.log`
- DB：`LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608121734-sostep_233169447725072385/sr_233944127075713026/debugdata/gaeactor_data.db`

本轮实际链路：

- 火源 A：`233169447719174202 -> 233169447719174208`，`modsig=-6292753742650252375`。
- 火源 B：`233169447719174205 -> 233169447719174210`，`modsig=1076249766071863336`。

结果：

- 火源 A 收敛：
  - `source->echo usage=8` 最新行：`id=3537, sim=112.2999999, bvalid_=2`。
  - `source->echo usage=1` 最新行：`id=3539, sim=112.2999999, bvalid_=2`。
- 火源 B 未收敛：
  - `source->echo usage=8` 在 `118.0999999s` 有 remove：`id=3534, bvalid_=2`。
  - 随后 `118.1999999s` 又写入 valid：`id=3536, bvalid_=3`，成为 latest。
  - 同一时间反向 `echo->source usage=1` remove 存在：`id=3535, bvalid_=2`。

日志事实：

- `118.099s` 已出现火源 B 的完整 extra remove 链路：
  - `publish_echo_event_remove_sensing_connection ... sensor=233169447719174205 entity=233169447719174210 ... usage=8`
  - `generate_echo_event_remove_extra_usage ... base_usage=1 extra_usage=8`
  - `channel_publish_sensing event_type=2 usage=8 sensor=233169447719174205 entity=233169447719174210 ... wall_ms=118099`
  - `channel_subscribe_remove_sensing event_type=2 usage=8 sensor=233169447719174205 entity=233169447719174210 ... wall_ms=118099`
- `118.199s` 只观察到反向 `echo->source usage=1` remove：
  - `channel_publish_sensing event_type=2 usage=1 sensor=233169447719174210 entity=233169447719174205 ... wall_ms=118199`
  - DB 却同步出现正向 `source->echo usage=8 valid`。

结论：

- 方向仍然集中在 gaeactor sensing remove 链路，且两个火源确认为两条独立 source/echo/modsig，不应合并处理。
- 修改记录 32 解决了“extra remove 没有稳定进入 channel”的一部分问题，但仍存在 remove 后迟到/派生 valid 回灌。
- 代码核对发现 `ConnectionChannels::m_sensingConnections_array` 与 `ConnectionGraph::m_sensingGraphData` 的 key 都只使用三元组 `{bid, modsig, aid}`，没有 `frq_usg_`。
- 该 key 会让同一 source/echo/modsig 下的 `usage=1` 和 `usage=8` 互相覆盖；第十八轮和第十九轮的交替失败现象与这个模型一致。

### 修改记录 33：sensing 聚合 key 加入 usage 维度

时间：`2026-08-13 01:47 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionGraph.h`
- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionGraph.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionChannels.h`
- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionChannels.cpp`

改动：

- 新增 sensing 专用 `SensingConnectionKey`，字段为 `{agnt_bid, modsig, agnt_aid, usage}`。
- `ConnectionChannels::m_sensingConnections_array` 从 `EVENT_KEY_TYPE` 切换为 `SensingConnectionKey`。
- `ConnectionGraph::m_sensingGraphData` 从 `EVENT_KEY_TYPE` 切换为 `SensingConnectionKey`。
- 构造 key 时使用实际 `frq_usg_`，避免 `usage=1` 与 `usage=8` 在同一 source/echo/modsig 下互相覆盖。

边界：

- 不修改全局 `EVENT_KEY_TYPE`，避免影响 OODA event、targetinfo、agent relation 等其他三元 key 场景。
- 不改 Redis key/DB schema/前端，只修正 sensing 内存聚合维度。

预期：

- 下一轮两个火源各自的 `source->echo usage=8` latest 都应稳定为 `bvalid_=2`。
- 若仍有残留，下一步继续看 remove 后 valid 的生成源头是否需要按 stale/invalid guard 抑制。

验证：

- `BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh` 通过。
- `./scripts/dev/redeploy-static-engine.sh` 通过，static gaeactor 与 smoke checks 均正常。

### 第二十轮验证：两个火源的 sensing/output 与 targethandling 均收敛

时间：`2026-08-13 02:12 CST`

记录：

- `recordSig=sr_233944367822995459`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 020519_sr_233944367822995459_start.log`
- DB：`LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608121805-sostep_233169447725072385/sr_233944367822995459/debugdata/gaeactor_data.db`

本轮实际链路：

- 火源 A：`233169447719174202 -> 233169447719174208`，`modsig=5274201776371167849`。
- 火源 B：`233169447719174205 -> 233169447719174210`，`modsig=-7064975491217335774`，日志 unsigned 值为 `11381768582492215842`。

`sensingconnection` 结果：

- 火源 A 收敛：
  - `source->echo usage=8` 最新行：`id=3506, sim=112.0999999, bvalid_=2`。
  - `source->echo usage=1` 最新行：`id=3508, sim=112.0999999, bvalid_=2`。
  - `echo->source usage=1` 最新行：`id=3507, sim=112.0999999, bvalid_=2`。
- 火源 B 收敛：
  - `source->echo usage=8` 最新行：`id=3504, sim=118.0999999, bvalid_=2`。
  - `source->echo usage=1` 最新行：`id=2337, sim=47.9, bvalid_=2`。
  - `echo->source usage=1` 最新行：`id=3503, sim=118.0999999, bvalid_=2`。

`targetinfomation/targethanding` 结果：

- target `233169447719174208`：
  - `targetinfomation` 最新行：`id=50, sim=112.099, bvalid_=0`。
  - `targethanding` 最新行：`id=45511, bvalid=0, locationbvalid_=0, agentdetectstr bvalid:0`。
- target `233169447719174210`：
  - `targetinfomation` 最新行：`id=48, sim=117.995, bvalid_=0`。
  - `targethanding` 最新行：`id=44018, bvalid=0, locationbvalid_=0, agentdetectstr bvalid:0`。

日志事实：

- 火源 A：
  - `invalid_echosense reason=stale_echosense_timestamp`
  - `channel_publish_sensing event_type=2 usage=8 sensor=233169447719174202 entity=233169447719174208`
  - `generate_echo_event_remove_extra_usage`
- 火源 B：
  - `channel_hash_invalid_emit query_bid=233169447719174205 query_modsig=11381768582492215842`
  - `invalid_echosense`
  - `channel_publish_sensing event_type=2 usage=8 sensor=233169447719174205 entity=233169447719174210`
  - `generate_echo_event_remove_extra_usage`

结论：

- 修改记录 33 后，两个火源不是合并处理，而是按各自 `(source, echo, modsig, usage)` 独立收敛。
- `sensingconnection`、`targetinfomation`、`targethanding` 三层在本轮 DB 中均没有保留 latest valid 回波。
- 这说明“两个火源导致两个回波”的方向没有偏；之前不稳定来自 `usage=1/usage=8` 同 key 覆盖，而不是两个火源被当作一个目标。
- 如果画面仍有残留，下一步应只核对呈现消费链路读取的是哪条 `recordSig`、哪张表、哪个实时事件，重点排查旧 record/历史轨迹缓存或 invalid event 没被消费；暂不改前端业务逻辑。

### 第二十一轮复盘：残留时间未下降，触发时机仍被 stale grace 控制

时间：`2026-08-13 14:05 CST`

用户反馈：

- 回波残留时间和上一轮几乎一致。

记录：

- 最新用户运行 record：`sr_233949825433141249`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 133917_sr_233949825433141249_start.log`
- DB：`LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608130539-sostep_233169447725072385/sr_233949825433141249/debugdata/gaeactor_data.db`

DB 事实：

- 两个回波最终仍能落 invalid：
  - target `233169447719174208` 最新 `targetinfomation.bvalid_=0`，`targethanding.bvalid=0`。
  - target `233169447719174210` 最新 `targetinfomation.bvalid_=0`，`targethanding.bvalid=0`。
- `sensingconnection` 最新 remove 也存在：
  - `233169447719174208 -> 233169447719174202 usage=8` 最新 `bvalid_=2`。
  - `233169447719174210 -> 233169447719174205 usage=8` 最新 `bvalid_=2`。

日志事实：

- target `233169447719174208` 示例：
  - stale 输入固定在 `input_sim=671.8`。
  - `cur_sim=675.4` 时 `stale_gap=3.6`，但旧逻辑只记录 duplicate，不发布 invalid。
  - `cur_sim=678.4` 时 `stale_gap=6.6`，超过旧 `stale_invalid_grace_s=6.0` 后才触发：
    - `invalid_echosense reason=stale_echosense_timestamp`
    - `stale_echosense_invalid`
- agentdatadriver 同时存在 `kEchoStaleClearGapS=5.0`，用于清理回波 SMD 输出。

结论：

- 修改记录 33 解决的是 remove 与 valid 的落库竞争，不解决触发延迟。
- 当前“残留时间几乎一致”可以和日志匹配：remove 触发仍受固定 stale grace 控制。
- 问题继续收敛到触发时机：stale duplicate 已被识别，但代码额外等待 6s；回波 SMD 输出清理另有 5s 阈值。

### 修改记录 34：收紧 stale duplicate 与回波 SMD 输出清理阈值

时间：`2026-08-13 14:10 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/sensorcluster-plugins/sensorcluster_direct/sensorcluster_direct.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/agentdatadriver.cpp`
- `docs/GAEA-841-remove-debug-log.md`

改动：

- `sensorcluster_direct`：
  - `stale_invalid_grace_s` 从固定 `6.0` 改为 `target_residence_s`。
  - 当前 `target_residence_s=2.0`，stale duplicate 超过目标驻留时间即发布 invalid，不再额外等 6s。
- `agentdatadriver`：
  - `kEchoStaleClearGapS` 从 `5.0` 改为 `2.0`。
  - 回波 SMD 输出清理与 target residence 对齐，减少视觉输出残留窗口。

边界：

- 不改前端。
- 不改全局 sensing graph key、DB schema 或 Redis schema。
- 改动只作用于 direct echo remove 的 stale 触发时机。

预期：

- 新一轮日志中 `stale_echosense_duplicate_observed` 的 `invalid_grace` 应显示 `2`。
- 同一 stale 输入的 `stale_gap` 超过约 `2s` 后应直接触发 `invalid_echosense reason=stale_echosense_timestamp`。
- `stale_echo_event_input` / `clear_echo_smd_output` 的 gap 应从大于 `5s` 收敛到大于 `2s`。

### 第二十二轮排查：第 34 轮已生效，但派生回波输出仍可 valid 回灌

时间：`2026-08-13 14:34 CST`

用户反馈：

- 最近一轮修改后，remove 问题仍未收敛，需要继续检查相关日志。

记录：

- 最新验证 record：`sr_233950013055631361`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 140308_sr_233950013055631361_start.log`
- DB：`LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608130603-sostep_233169447725072385/sr_233950013055631361/debugdata/gaeactor_data.db`
- runtime 文件时间戳：
  - `gaeactor-hub`：`2026-08-13 13:54:52 +0800`
  - `SensorClusterService`：`2026-08-13 13:54:52 +0800`
  - `libsensorcluster_direct.so`：`2026-08-13 13:54:52 +0800`

日志事实：

- 第 34 轮阈值已生效，不是旧 runtime：
  - `stale_echosense_duplicate_observed ... stale_gap=2.1 invalid_grace=2`
  - `invalid_echosense reason=stale_echosense_timestamp ... input_sim=88`
  - `clear_echo_smd_output ... latest_event_sim=88 cur_sim=90.2`
- 同一 target 在后续帧仍出现 remove 后 valid 路径：
  - `118.199s`：`channel_publish_sensing event_type=2 usage=8 sensor=233169447719174205 entity=233169447719174210`
  - `118.299s`：`instagent_force_echosense_radius_remove original_event_type=3 usage=1 sensor=233169447719174210 entity=233169447719174205`

DB 事实：

- `targetinfomation` 和 `targethanding` 均已 invalid：
  - target `233169447719174208` 最新 `bvalid_=0` / `targethanding.bvalid=0`
  - target `233169447719174210` 最新 `bvalid_=0` / `targethanding.bvalid=0`
- 火源 A sensing 输出已收敛：
  - `233169447719174202 -> 233169447719174208 usage=8` 最新 `id=3566, bvalid_=2, sim=112.2999999`
- 火源 B sensing 输出未收敛：
  - `233169447719174205 -> 233169447719174210 usage=8` 在 `118.1999999s` 有 remove：`id=3585/3586, bvalid_=2`
  - 随后 `118.2999999s` 又写入 valid：`id=3590, bvalid_=3`，成为 latest
  - 同时反向 `233169447719174210 -> 233169447719174205 usage=1` 最新为 remove：`id=3589, bvalid_=2`

判断：

- 第 34 轮解决了 stale invalid 的额外等待；本轮剩余异常不是阈值没生效。
- 剩余缺口是“派生回波输出”：
  - `generate_echo_event_dy_event()` 生成的输出链为 `sensor usage=8`，但 `entityproprety` 仍带原始 `ECHOSENSE`。
  - `Instagent::update_A_alpha_B_to_sensorcluster_input()` 现有半径强制 remove 只判断 `sensor usage=ECHOSENSE`。
  - 因此 `sensor usage=8 && entity usage=1(ECHOSENSE)` 的派生输出没有走同一半径 remove，可能在 remove 后重新写入 `source->echo usage=8 valid`。

### 修改记录 35：派生回波输出纳入半径 remove 判定

文件：

- `GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp`
- `docs/GAEA-841-remove-debug-log.md`

改动：

- 在 `Instagent::update_A_alpha_B_to_sensorcluster_input()` 中识别派生回波输出：
  - `sensor_usage == WAVE_PTY_USAGE_DETECTION`
  - `m_entityisSensorProprety == true`
  - `entity_usage == WAVE_PTY_USAGE_ECHOSENSE`
- 这类派生输出复用现有 `custom_radius()` 半径 remove 逻辑。
- `instagent_force_echosense_radius_remove` 日志新增：
  - `entity_usage`
  - `generated_output`

边界：

- 不改前端。
- 不改 `ConnectionGraph` / `ConnectionChannels` key。
- 不全局抑制普通 `usage=8` detection；只处理 entity 端明确带 `ECHOSENSE` sensor property 的派生回波输出。

验证：

- `git diff --check -- GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp` 通过。

预期：

- 下一轮日志中，若出现 `sensor=233169447719174205 entity=233169447719174210 usage=8 distance>1200`，应看到：
  - `instagent_force_echosense_radius_remove ... usage=8 entity_usage=1 generated_output=1`
  - `channel_publish_sensing event_type=2 usage=8 sensor=233169447719174205 entity=233169447719174210`
- DB 中 `233169447719174205 -> 233169447719174210 usage=8` latest 应保持 `bvalid_=2`，不再被 `118.2999999` 这类后续 valid 回灌覆盖。

### 构建记录 4：Release engine 编译

时间：`2026-08-13 14:38 CST`

命令：

```bash
cd LaViCDeploy
BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh
```

结果：

- 构建退出码：`0`。
- `Instagent.cpp` 已重新编译，`gaeactor-hub`、`SensorClusterService` 完成链接。
- 产物：
  - `gaeactor-build/dist/gaeactor_release_develop_linux_amd64.tar.gz`，时间 `2026-08-13 14:38:34 +0800`
  - `gaeactor-build/dist/gaeactor_release_develop.tar.gz`，时间 `2026-08-13 14:38:34 +0800`
- 构建期间仍有既有 warning：
  - Qt `endl` deprecated
  - 宏重定义
  - `libssl/libcrypto/libhdf5` 版本冲突提示
  - runtime dependency staging `unresolved_needed=21`
- 本次 `Instagent.cpp` 改动未引入 C++ 编译错误。

下一步：

- 重新部署 static engine runtime。
- 启动同一想定新 record，验证 `generated_output=1` 的派生回波输出是否被强制写为 remove。

### 部署记录 6：Release static engine redeploy

时间：`2026-08-13 14:39 CST`

命令：

```bash
cd LaViCDeploy
STATIC_GAEACTOR_STABILITY_SECONDS=5 ./scripts/dev/redeploy-static-engine.sh
```

结果：

- 脚本退出码：`0`。
- release package 已重新解包到 static runtime。
- static `gaeactor-hub` / `SensorClusterService` 启动并通过脚本内置 smoke。
- runtime 二进制时间戳：
  - `gaeactor-hub`：`2026-08-13 14:36:29 +0800`
  - `SensorClusterService`：`2026-08-13 14:36:29 +0800`

### 第二十三轮验证：source->echo usage=8 latest 已保持 remove

时间：`2026-08-13 14:44 CST`

记录：

- 新验证 record：`sr_233950303233703938`
- 启动接口：

```bash
curl -sS -X POST http://127.0.0.1:7982/startSimulation \
  -H 'Content-Type: application/json' \
  -H 'X-UserId: 229023529002975232' \
  --data '{"simulationId":"sostep_233169447725072385","startType":"simulation"}'
```

- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 144003_sr_233950303233703938_start.log`
- DB：`LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608130640-sostep_233169447725072385/sr_233950303233703938/debugdata/gaeactor_data.db`
- 停止日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 144327_sr_233950303233703938_stop.log`

日志事实：

- 第 34 轮 stale 阈值仍生效：
  - `stale_echosense_duplicate_observed ... stale_gap=4.6 invalid_grace=2`
  - `invalid_echosense reason=invalid_connection ... target=233169447719174210 ... sim=117.893`
- target `233169447719174210` 在 `118.2s/118.3s` 仍触发半径 remove：
  - `instagent_force_echosense_radius_remove ... sensor=233169447719174210 entity=233169447719174205 ... sensor_sim=118.2/118.3`
  - `channel_publish_sensing event_type=2 usage=8 sensor=233169447719174205 entity=233169447719174210 ... wall_ms=118299`
- 本轮未观测到 `generated_output=1` 日志分支；实际链路仍由原始 `usage=1` 半径 remove 触发，并派生出 `source->echo usage=8` remove 输出。

DB 事实：

- 火源 A：
  - `233169447719174202 -> 233169447719174208 usage=8` latest：`id=3605, bvalid_=2, sim=112.2999999, timestamp_=112299`
  - `233169447719174202 -> 233169447719174208 usage=1` latest：`id=3607, bvalid_=2`
  - `233169447719174208 -> 233169447719174202 usage=1` latest：`id=3606, bvalid_=2`
- 火源 B：
  - `233169447719174205 -> 233169447719174210 usage=8` latest：`id=3633, bvalid_=2, sim=118.2999999, timestamp_=118299`
  - `233169447719174205 -> 233169447719174210 usage=1` latest：`id=3635, bvalid_=2`
  - `233169447719174210 -> 233169447719174205 usage=1` latest：`id=3634, bvalid_=2`
- target 状态：
  - `targetinfomation.target_index_=233169447719174208` latest：`bvalid_=0, agent_bid=233169447719174202, rt_target_sim_timestamp=112.299`
  - `targetinfomation.target_index_=233169447719174210` latest：`bvalid_=0, agent_bid=233169447719174205, rt_target_sim_timestamp=117.893`
  - `targethanding.target_index=233169447719174208` latest：`bvalid=0, locationbvalid_=0, rt_target_sim_timestamp=113.0949999`
  - `targethanding.target_index=233169447719174210` latest：`bvalid=0, locationbvalid_=0, rt_target_sim_timestamp=117.8929999`

结论：

- `sr_233950013055631361` 中火源 B 的 `118.2999999s source->echo usage=8 valid` 回灌没有在新 record 复现。
- 新 record 中两个火源回波 target 的 `targetinfomation`、`targethanding`、双向 `sensingconnection` latest 均为 invalid/remove。
- 修改记录 35 的新增分支没有被本轮日志直接命中；但部署后的实际关键指标已收敛：`233169447719174205 -> 233169447719174210 usage=8` latest 保持 `bvalid_=2`。

收尾：

- `stopSimulation` 正常结束，返回 `无等待中的运行，关闭成功！`。
- 停止后未残留 `sr_233950303233703938` 相关运行进程。
- `cd LaViCDeploy && ./scripts/dev/smoke.sh` 通过：
  - mongo
  - nacos
  - minio
  - neo4j
  - `lavic-gateway` / `lavic-user` / `lavic-core`
  - static `gaeactor-hub` / `SensorClusterService`

### 第二十四轮排查：最新运行仍有延迟，回灌点转为 usage=8 detection 半径外 valid

时间：`2026-08-13 15:28 CST`

用户反馈：

- 最近修改后现象没有变化，仍然是离开火源感知范围后大概 `20s` 才回收。
- 需要解释“回灌”到底是什么。

记录：

- 最新用户运行 record：`sr_233950551341203458`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 151135_sr_233950551341203458_start.log`
- DB：`LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608130711-sostep_233169447725072385/sr_233950551341203458/debugdata/gaeactor_data.db`
- runtime 二进制时间戳：
  - `gaeactor-hub`：`2026-08-13 14:36:29 +0800`
  - `SensorClusterService`：`2026-08-13 14:36:29 +0800`

日志事实：

- 运行确实加载了第 35 轮代码：`instagent_force_echosense_radius_remove` 已带 `entity_usage` / `generated_output` 字段。
- 原始 ECHOSENSE 链路仍能在 `distance>1200` 时强制 remove：
  - `182.8s`：`usage=1 sensor=233169447719174210 entity=233169447719174205 distance=1230.36 sensing_radius=1200`
  - `182.9s`：`usage=1 sensor=233169447719174210 entity=233169447719174205 distance=1205.31 sensing_radius=1200`
  - `188.4s/188.5s`、`258.6s/258.7s` 也有同类 remove。
- 但随后仍出现 target valid 回灌：
  - `183.7s`：`valid_echosense_near_boundary ... target=233169447719174210 ... distance=1027.84 ... bvalid=1`
  - `183.7s-187.75s`：`targetinfomation` 连续写 `bvalid=1`
  - `187.751s`：再次写 `bvalid=0`
- 同一时间段 `usage=8` 仍有半径外 valid 输入：
  - `233169447719174205 -> 233169447719174210 usage=8` 在 `182.7999999s` / `182.8999999s` 仍写 `bvalid_=3`，距离 `1230.36` / `1205.31`
  - `188.3999999s` / `188.4999999s` 仍写 `bvalid_=3`，距离 `1218.32` / `1243.69`
  - `258.5999999s` / `258.6999999s` 仍写 `bvalid_=3`，距离 `1218.32` / `1243.69`

DB 事实：

- `usage=1` 不再有 `dist>=1200 && bvalid_=3`，说明原始回波半径 remove 已生效。
- `usage=8` 仍有 `dist>=1200 && bvalid_=3`，说明剩余回灌不是第 35 轮处理的派生 ECHOSENSE 分支，而是基础 detection 链路半径外 valid 仍进入 ConnectionGraph。
- `targetinfomation` 对 target `233169447719174210`：
  - `183.6999999s` 到 `187.7509999s` 连续 `bvalid_=1`
  - `187.751s` 才写 `bvalid_=0`
- `targetinfomation` 对 target `233169447719174208`：
  - `207.7359999s` 到 `214.9329999s` 连续 `bvalid_=1`
  - `214.599s` / `214.933s` 后写 `bvalid_=0`

判断：

- 用户看到的“回灌”不是前端回放旧包，也不是 `targethanding` 单独延迟。
- 实际是后端重新发布了 valid：
  - `sensorcluster_direct` 对 ECHOSENSE valid 输入重新写 `targetinfomation/targethanding bvalid=1`。
  - 同时基础 `usage=8` detection 在 `distance>1200` 时仍有 valid rows，和第 22 轮“valid dist>=1200 应为 0”的标准不一致。
- 第 35 轮只覆盖了 `sensor usage=8 && entity usage=ECHOSENSE` 的派生输出假设；最新证据显示实际剩余链路中 `usage=8` 是 UAV 的基础 detection sensing media，本身也需要按 `custom_radius()` 做半径外 remove。

### 修改记录 36：基础 detection 也纳入 Instagent 半径 remove 判定

时间：`2026-08-13 15:34 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp`
- `docs/GAEA-841-remove-debug-log.md`

改动：

- `Instagent::update_A_alpha_B_to_sensorcluster_input()` 的半径守卫从：
  - `WAVE_PTY_USAGE_ECHOSENSE`
  - `sensor usage=DETECTION && entity usage=ECHOSENSE` 的派生回波输出
- 扩展为：
  - `WAVE_PTY_USAGE_ECHOSENSE`
  - `WAVE_PTY_USAGE_DETECTION`
- 对上述 usage 均通过当前 `sensingmedia_or_null(modsig)->custom_radius()` 取有效半径。
- 当 `bValid != REMOVE && distance > custom_radius` 时统一强制转 `E_EVENT_MODE_REMOVE`。

边界：

- 不使用 `PARAM_wave_direction_radius`，仍使用实例运行时 `custom_radius()`。
- 不改 target residence/stale 阈值。
- 不改前端、DB schema、Redis schema。
- 普通 detection 只在有可解析 `custom_radius()` 且明确半径外时转 remove，避免无半径信息时误清。

预期：

- 新 record 中 `sensingconnection where frq_usg_=8 and bvalid_=3 and distab_>=1200` 应收敛为 `0`。
- 日志应能看到 `instagent_force_echosense_radius_remove ... usage=8 ... generated_output=0 ... sensing_radius=1200`。
- `targetinfomation/targethanding` 不应再被半径外 detection valid 持续拉回 `bvalid=1`。

收尾：

- `sr_233950551341203458` 已通过 `stopSimulation` 正常停止，返回 `无等待中的运行，关闭成功！`。

### 第二十五轮排查：第 36 轮仍未收敛，原因是 detection 半径源仍错

时间：`2026-08-13 15:42 CST`

记录：

- 第 36 轮首个验证 record：`sr_233950651748122625`
- 第 36 轮完整验证 record：`sr_233950718647009280`
- 第 37 轮验证 record：`sr_233950788228546561`

第 36 轮失败事实：

- `sr_233950651748122625` 在约 `47s` 已复现：
  - `233169447719174205 -> 233169447719174210 usage=8` 仍有 `dist>=1200 && bvalid in (1,3)`。
  - 日志出现 `instagent_force_echosense_radius_remove ... usage=8 ... distance=1208.9 sensing_radius=200 wave_radius=1200`。
- `sr_233950718647009280` 跑到 `215s` 后仍复现：
  - `usage=8` detection 分支在 `182.699/182.799/188.299/188.399` 仍可写入 `dist>=1200` valid。
  - 反向 echosense 分支已经能使用 `sensing_radius=1200`，但正向 detection 分支仍取 `custom_radius=200`。

判断：

- 第 36 轮说“基础 detection 也纳入半径 remove”是对的，但半径源选错。
- 本场景 detection 事件 payload 的 `PARAM_wave_direction_radius` 为 `1200`，运行时 `custom_radius()` 在该分支拿到的是 `200`，导致 `distance=1208/1230/1243` 仍可能被当成 valid 继续进入后续链路。
- 因此第 36 轮对用户体感没有明显变化是合理的：真正的 usage=8 valid 回灌没有被压住。

### 修改记录 37：detection 半径优先使用事件 payload 的 wave radius

时间：`2026-08-13 15:41 CST`

文件：

- `GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp`
- `docs/GAEA-841-remove-debug-log.md`

改动：

- 在 `Instagent::update_A_alpha_B_to_sensorcluster_input()` 中，若当前事件是 `WAVE_PTY_USAGE_DETECTION` 且 `PARAM_wave_direction_radius > 0`：
  - 直接使用 `PARAM_wave_direction_radius` 作为 `sensing_radius`。
  - 日志标记 `radius_source=sensor_wave_radius`。
- 仅当 payload 半径不可用时，才回落到 echosense 派生来源或 `sensingmedia_or_null(modsig)->custom_radius()`。

验证：

- `BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh` 通过。
- `STATIC_GAEACTOR_STABILITY_SECONDS=5 ./scripts/dev/redeploy-static-engine.sh` 通过，redeploy 内置 smoke 通过。
- 验证 record：`sr_233950788228546561`
- 首个 DB checkpoint 到 `47.1s`：
  - `233169447719174205 -> 233169447719174210 usage=8 dist>=1200 valid`：`0`
  - `233169447719174205 -> 233169447719174210 usage=8 dist>=1200 remove`：`1`，`42.4s distance=1208.9009`
- 完整日志跑到 `258.6s`：
  - `usage=8` 半径外 valid 输入均被改写为 remove，例如 `42.4/47.9/48.0/112.5/112.6/118.1/118.2/182.7/182.8/188.3/188.4/252.9/253.0/258.5/258.6`。
  - 对应日志均为 `instagent_force_echosense_radius_remove ... usage=8 ... sensing_radius=1200 radius_source=sensor_wave_radius`，随后进入 `instagent_sensing_graph_input event_type=2` 和 `channel_publish_sensing event_type=2`。

关于“回灌”的最新解释：

- 最新日志中仍能看到 `targetinfo_flow bvalid=1`，但这些样本不是 `dist>=1200` 的半径外 valid。
- 可解析样本：
  - `253.3s distance=1134.51`
  - `254.1s distance=987.002`
  - `257.3s distance=955.887`
  - `258.1s distance=1116.43`
- 这些距离均小于当前后端真实 detection 半径 `1200`，所以后端会把目标重新判为有效。
- 随后 `258.5/258.6s` 距离重新超过 `1200`，立刻触发 remove；`258.104s` 的 `invalid_connection` 进入 `targetinfo_flow` 后，`agentdetect_valid=0 active_count=0 top_bvalid=0 location_valid=0`。

结论：

- 第 37 轮已经把“`dist>=1200` 的 usage=8 valid 回灌”压住。
- 现在剩余用户体感里的“离开感知范围后约 20s 才回收”，从日志看不是半径外 valid 继续写入，而是前端/用户观察到的感知范围与后端实际使用的 `1200m` detection 半径、或实体轨迹回入/显示坐标之间存在口径差异。
- 如果后续仍要按前端显示圈即时回收，需要先确认前端显示的感知范围是否也是 `1200m`；若显示的是 `200m`，则不能再用当前 backend detection 判定口径解释 UI 现象。

### 修改记录 38：覆盖索引 clear/miss 候选补全，不再扩大距离兜底

时间：`2026-08-13 16:49 CST`

背景：

- 用户明确要求不要继续把 remove 主语义绑到距离或硬编码半径上。
- 第 37 轮的距离 guard 只作为异常兜底，不能代替覆盖索引生命周期。
- 本轮改动目标是完善 gaeactor 事件生产侧的索引覆盖路径，让 remove 依据 `bNeedClear`、主事件表和覆盖 miss 状态收敛。

文件：

- `GaeactorEngine/gaeactor-environment/gaeactor_processor.cpp`
- `GaeactorEngine/gaeactor-environment-ex/gaeactor_processor.cpp`
- `docs/GAEA-841-remove-debug-log.md`

改动：

- `SensorCleared` 路径改为显式 clear：
  - `trigger_refresh_event_by_sensor(..., bNeedClear=true, ...)` 直接调用 `remove_events_by_sensor(..., EventInvalidReason::SensorCleared, ...)`。
  - 不再继续处理旧 H3 intersect 快照，避免空覆盖帧被历史 intersect 反向标记为 seen。
- `remove_events_by_sensor()` 不再只依赖二级索引 `m_sensor_events_map`：
  - 先收集二级索引中同一 `(sensorid, sensingmediaid)` 的事件。
  - 再补扫主事件表 `m_exist_events_map` 中同一 `(sensorid, sensingmediaid)` 的事件。
  - 合并去重后统一 emit remove，防止二级索引漏项导致 clear 漏删。
- 非 clear 的 sensor refresh 候选集也改为“二级索引 + 主事件表”合并：
  - `CoverageMiss` 不再完全依赖 `m_sensor_events_map` 覆盖。
  - 若主事件表数量大于二级索引数量，输出 `sensor_event_index_repaired` 诊断日志。
- 新增 `[GAEA-841][coverage_remove]` 覆盖索引日志：
  - `sensor_clear_refresh`
  - `remove_events_by_sensor`
  - `sensor_event_index_repaired`
  - `mark_missing`
  - `emit_remove`

预期：

- 明确 sensor/media 覆盖清空时，所有同 `(sensorid, sensingmediaid)` 的历史事件都应立即进入 `SensorCleared` remove。
- 普通覆盖 miss 仍保留现有 `CoverageMiss` grace，不按距离或硬编码半径判断。
- 下一轮若仍残留，可直接从 `[GAEA-841][coverage_remove]` 判断：
  - 是否收到 `sensor_clear_refresh`。
  - 是否发生二级索引漏项并由主事件表补救。
  - 是否只是进入 `CoverageMiss` grace。
  - 是否索引仍认为目标 covered，因此没有 `mark_missing`。

验证：

- `git diff --check -- GaeactorEngine/gaeactor-environment/gaeactor_processor.cpp GaeactorEngine/gaeactor-environment-ex/gaeactor_processor.cpp docs/GAEA-841-remove-debug-log.md` 通过。
- 第一次 `BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh` 失败：
  - 原因：恢复 sensor refresh 外层 `curTimestamp` 时，误删了 `trigger_refresh_event_by_entity_update()` 内部的同名时间戳。
  - 修正：只恢复 entity update 函数自己的 `curTimestamp`，保留 sensor refresh 的外层 clear/miss 分流时间戳。
- 第二次 `BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh` 通过：
  - 生成 `/home/node2/LaViC-Mono/gaeactor-build/dist/gaeactor_release_develop_linux_amd64.tar.gz`。
- `STATIC_GAEACTOR_STABILITY_SECONDS=5 ./scripts/dev/redeploy-static-engine.sh` 通过：
  - static gaeactor 已从最新 release 包重新准备并启动。
  - 内置 smoke checks 通过。
- 新 record 日志对齐待用户重新巡逻/启动想定后继续检查。

### 修改记录 39：活动感知连接索引补齐 usage 维度

时间：`2026-08-13 17:14 CST`

最新复现 record：`sr_233951383761256450`

日志与数据证据：

- 最新 record 中 `[GAEA-841][coverage_remove]` 为 `0` 条，说明第 38 轮修正的 environment 事件覆盖索引不在当前火源回波回收的实际链路上。
- 火源回波最终进入 `ConnectionChannels::subscribe_updateSensingGraph()`，由活动索引 `m_sensingconnections` 提供给 sensor cluster 和脚本查询。
- 第 33 轮虽然已将批量聚合 `m_sensingConnections_array` 和 `ConnectionGraph::m_sensingGraphData` 扩展为完整 `SensingConnectionKey`，但活动索引的最内层仍只使用 `agnt_aid`：
  - 实际覆盖范围只有 `(agnt_bid, modsig, agnt_aid)`。
  - 同一实体、同一传感器、同一媒体的 `usage=1` 与 `usage=8` 会覆盖同一个槽位。
  - remove 也只按 `agnt_aid` 删除，因此一种 usage 的 remove 可能误删另一种 usage，随后另一链路的 valid 又写回，形成间歇性残留/回灌。
- 数据库在仿真时刻 `468.452s` 附近出现 top-level `bvalid=0` 与内嵌 agentdetect 状态先后不一致，和活动索引发生跨 usage 覆盖、不同订阅快照到达顺序不一致的症状相符。

文件：

- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionChannels.h`
- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionChannels.cpp`
- `GaeactorEngineDynaModex/dyniel/instagent/script/AgentHandle_script_func.cpp`
- `GaeactorEngineDynaModex/dyniel/instagent/InstagentScript/scriptfunx_set_agent_var_strings_by_target_ids.cpp`
- `docs/GAEA-841-remove-debug-log.md`

改动：

- `AGENTA_SENSINGCONNCTIONS` 改用已有 `SensingConnectionKey`，活动索引覆盖完整 `(agnt_bid, modsig, agnt_aid, usage)`。
- valid/update 按完整键插入和更新，不再让不同 usage 相互覆盖。
- remove 按完整键精确删除，只删除对应 usage 的连接；空的内层 map 仍按既有逻辑逐级清理。
- 两处曾直接使用 map key 作为目标 aid 的脚本调用改为读取 `SensingConnection::agnt_aid_`，保持返回语义不变。
- 新增 `[GAEA-841][sensing_index] remove ... removed=0|1`，用于下一轮直接确认每个 usage 的 remove 是否命中活动索引。

约束：

- 本轮没有新增或修改任何距离、感知半径、目标 ID、等待时间常量。
- 回收依据仍是上游 remove 事件；本轮只修正活动索引的身份覆盖和精确删除语义。

验证：

- `git diff --check` 通过。
- `BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh` 通过：
  - `gaeacomm`、`instagent`、sensor cluster、hub、hub manager 和 AgentService 等完整依赖链均编译、链接成功。
  - 生成 `/home/node2/LaViC-Mono/gaeactor-build/dist/gaeactor_release_develop_linux_amd64.tar.gz`。
- 第一次 `STATIC_GAEACTOR_STABILITY_SECONDS=5 ./scripts/dev/redeploy-static-engine.sh` 在清理旧运行目录时失败：
  - 原因是复现 record `sr_233951383761256450` 仍在运行并持续写入 `OriginalData`，不是本轮代码或包错误。
  - 后端停止接口已先保存评估和过程数据，但旧 kill 脚本已随首次清理被移除，接口最后返回关闭失败；随后按已核实 PID 终止该旧 record。
- 第二次 redeploy 通过：
  - static gaeactor 启动稳定，内置 smoke checks 全部通过。
  - 部署后的 `libgaeacomm.so` 时间为 `2026-08-13 17:20:53 CST`，且包含 `[GAEA-841][sensing_index] remove` 标记，确认新索引实现已经进入运行包。
  - 旧 record 已完全退出，业务端口 `30001-30007` 已释放。
- 新 record 的多轮巡逻行为验证待执行；旧 record 在 redeploy 前加载，不能作为本轮索引修改的效果样本。

最新运行验证：

- record：`sr_233951675491090434`
- 检查时间：`2026-08-13 17:43 CST`，仿真时间已超过 `570s`。
- 新增 `[GAEA-841][sensing_index]` 日志已生效：
  - 日志中同时存在 `removed=1` 和 `removed=0`。
  - `removed=1` 表示对应进程内的完整 `(bid, modsig, aid, usage)` 索引首次删除命中。
  - 同一 remove 会被多个进程订阅并重复广播，因此首次删除后的后续重复回调为 `removed=0`，不能将其解释为首次删除失败。
- 火源目标 `233169447719174210` 共观察到 8 次完整离场：
  - sensing remove 时间约为 `48.0/118.2/188.4/258.6/328.8/399.0/469.2/539.5s`。
  - target invalid 时间约为 `47.552/117.723/188.089/258.447/328.023/398.223/468.605/538.973s`。
  - 两条链路时间戳绝对差均小于 `0.8s`，最大约 `0.777s`。
- 目标 `233169447719174208` 共观察到 11 次完整离场：
  - remove 到 target invalid 的时间戳绝对差均小于 `0.8s`，最大约 `0.731s`。
- 两个目标的压缩状态序列中，invalid 后均保持 invalid，直到下一次真实入场才重新变 valid；本轮未发现离场后约 `20s` 的残留或 invalid 后异常回灌。
- 检查时 `GET /getHandleInfos` 返回：
  - target `208`：top-level `bvalid=false`，detect agent `bvalid=false`。
  - target `210`：top-level `bvalid=false`，detect agent `bvalid=false`。
- 清理了上一轮遗留的 `gaeactor-environment-service` 孤立进程：其 cwd 已指向 deleted 旧运行目录且无活动连接；本轮 record 使用独立的新 environment 进程。

本次只补充运行验证记录，没有新增代码或距离/半径判断。

### 更正：第 39 轮“最新运行验证”结论无效

时间：`2026-08-13 18:05 CST`

更正原因：

- 上一节使用 sensing payload 的 `sensor_sim` 与 target payload 的 `rt_target_sim_timestamp` 计算时间差。这两个字段都可能来自旧事件，不能代表 invalid 的实际产生和写入时间。
- 按 `targetinfomation.update_timestamp_` 的真实写入时间重算后，目标 `233169447719174208` 的多次“最后 valid -> 首个 invalid”实际延迟为约 `2.4-4.8s`，并非上一节所述的 `<0.8s`。
- 当前 record 后段再次复现：remove payload 为 `1027.2s`，其后旧 valid 将 target 更新为 `sim=1027.44 bvalid=1`；直到当前仿真时钟到 `1032.0s`，`sensorcluster_direct` 才以 `reason=stale_echosense_timestamp stale_gap=4.8` 再次发布 invalid。
- 因此上一节“未发现约 20s 残留、已保持 invalid”的结论被本节明确推翻，不能作为收敛证据。

### 修改记录 40：批量合并 latest-wins 与活动索引 remove 墓碑

时间：`2026-08-13 18:05 CST`

最新复现 record：`sr_233951675491090434`

日志证据：

- 活动索引已经出现对应完整键的 `removed=1`，说明第 39 轮 usage 维度补齐本身已生效。
- 但同一离场周期中，remove 后仍出现相同 sensing 逻辑版本派生的 target valid，随后依赖 `stale_echosense_timestamp` 兜底 invalid。
- `ConnectionChannels::publish_updateSensingGraph()` 对 `m_sensingConnections_array` 使用 `unordered_map::insert`：同一个完整键在一次批量发布周期内只能保留第一次写入，后续 remove 无法覆盖先到 valid。
- 如果该周期先写 valid，其他进程收到的仍是 valid，形成回灌；如果先写 remove，则可及时回收。这与多轮巡逻中“部分稳定、部分延迟”的间歇性特征一致。

文件：

- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionChannels.h`
- `GaeactorEngineDynaModex/dyniel/gaeacomm/ConnectionChannels.cpp`
- `docs/GAEA-841-remove-debug-log.md`

改动：

- 批量 sensing 合并不再采用 first-insert-wins：
  - 按完整 `SensingConnectionKey(bid, modsig, aid, usage)` 查找已有项。
  - 仅接受更新的逻辑版本；同一逻辑版本固定由 remove 覆盖 add/update。
- 活动 sensing 索引新增同完整键的最近生命周期版本记录：
  - remove 删除活动项后仍保留版本墓碑。
  - 迟到的旧版本事件，以及 remove 后迟到的同版本 valid，不再重新插入活动索引。
  - 真正重新入场产生更新逻辑版本后可正常恢复 valid。
- `resetdb()` 同步清理版本记录，避免跨 record 污染。
- 新增通用诊断日志 `[GAEA-841][sensing_index] suppress_stale_event`，不按目标 ID、距离或半径筛选。
- 移除 `should_trace_gaea841_targetinfo()` 中固定目标/平台 ID 条件，仅保留通用 invalid 诊断。

约束：

- 本轮没有新增距离、感知半径、目标 ID 或等待时间判断。
- remove 优先只作用于同一个完整索引键和同一个逻辑版本；更新版本的真实重新入场不受影响。

验证状态：

- 当前 record 加载的是修改前动态库，只用于根因取证，不能验证修改效果。
- `TARGET_ARCH=amd64 BUILD_MODE=native BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh` 编译通过：
  - 生成 `gaeactor-build/dist/gaeactor_release_develop_linux_amd64.tar.gz`，时间为 `2026-08-13 18:22:14 CST`。
  - 构建过程存在既有 SSL/HDF5 链接告警，但无编译或链接错误。
- `TARGET_ARCH=amd64 BUILD_MODE=native STATIC_GAEACTOR_STABILITY_SECONDS=5 ./scripts/dev/redeploy-static-engine.sh` 已完成新包切换：
  - static hub、hub manager 和 environment 均已启动，`19088/19089/19092/31769/31770` 正常监听。
  - 部署后的 `libgaeacomm.so` 包含 `[GAEA-841][sensing_index] suppress_stale_event`，确认本轮代码已进入运行目录。
- redeploy 尾部全栈 smoke 未通过，阻塞项是独立的 Nacos naming readiness 异常：
  - Nacos actuator 为 `UP`，但 readiness 返回 HTTP 500 `naming not in readiness`。
  - JRaft 日志显示持久化成员仍是旧容器地址 `172.18.0.3:7848`，当前容器为 `172.18.0.2`，导致 `Unknown leader`；该异常与 sensing 索引修改无关。
- 已保留并重建 Nacos 运行态 raft 数据：
  - 原目录备份为容器内 `/home/nacos/data/protocol.bak-20260813-182737`，未删除配置库和业务数据。
  - 重启后当前节点 `172.18.0.2:7848` 成功成为 leader，readiness 恢复 HTTP 200。
- `TARGET_ARCH=amd64 BUILD_MODE=native ./scripts/dev/start-all.sh --skip-engine-build` 最终通过：
  - gateway/user/core、前端、static hub 和 hub manager 全部通过端口检查。
  - `./scripts/dev/smoke.sh` 对应的完整检查结果为 `Smoke checks passed`。
- 尚未启动加载新动态库的业务 record，因此本轮只能确认构建和部署成功，不能宣称延迟回收问题已收敛；仍需新 record 多轮巡逻验证。

### 运行验证 41：remove 墓碑未命中，目标 208 的上游事件先断流

时间：`2026-08-13 18:55 CST`

record：`sr_233952192434282496`

数据来源：

- 运行日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 184016_sr_233952192434282496_start.log`
- SQLite：`OriginalData/202608131040-sostep_233169447725072385/sr_233952192434282496/debugdata/gaeactor_data.db`
- 延迟统一按 `targetinfomation.update_timestamp_` 的真实写入时间计算，不再比较 payload 内的仿真时间字段。

结果：

- 目标 `233169447719174208` 已观察到 15 次 valid -> invalid：
  - 延迟范围 `2.400-4.801s`，平均 `3.840s`。
  - 日志中至少 14 次明确由 `reason=stale_echosense_timestamp` 触发。
- 目标 `233169447719174210` 已观察到 12 次 valid -> invalid：
  - 延迟范围 `0.799-0.801s`，平均 `0.800s`。
  - `stale_echosense_timestamp` 为 0，均能由 `invalid_connection` 及时驱动。
- `[GAEA-841][sensing_index] suppress_stale_event` 为 0：
  - 本轮没有出现 remove 后旧版本 sensing valid 重新插入活动索引。
  - 第 40 轮的 latest-wins/remove 墓碑不是当前延迟的实际触发点。
- `[GAEA-841][coverage_remove]` 为 0；运行配置 `MODE_USING_939_MODE=false`，可排除误走 `gaeactor_processor_normal` 导致第 38 轮代码未执行。

目标 208 的事件顺序：

1. sensor cluster 最后收到的物理 sensing 仍是 valid，例如 `input_sim=88.2`、`distance=1082.37`。
2. 后续没有新的物理 sensing，也没有上游 remove；sensor cluster 重复读取该最后 valid。
3. 当前仿真时间超过最后输入后，`stale_echosense_timestamp` 先发布 target invalid。
4. invalid 经 OODA 回传到 `AgentDataDriver`，才触发 `generate_echo_event_remove source=cache_context`。
5. 该迟发 remove 继续携带旧输入时间 `88.2`，随后才进入 sensing 活动索引并产生 `invalid_connection`。

结论：

- 当前不是“remove 已到但被索引覆盖/回灌”，而是目标 208 对应的物理 sensing 候选先停止更新，上游没有在候选消失时发 remove。
- 日志中的目标 208 remove 是 stale invalid 之后由 OODA 派生出来的结果，不能作为及时离场事件。
- 下一步应继续追 `233169447719174202` 对应 sensing media 的候选生命周期，从最后 valid 到候选消失的生产侧分支补齐 remove；不能再通过缩短 stale 时间或写死距离来掩盖上游断流。

本轮只追加运行取证记录，没有修改代码、距离、半径、目标 ID 或等待时间逻辑。

### 调试链路 42：立即回收与约 20s 回收对应两种候选生命周期

时间：`2026-08-13 19:35 CST`

record：`sr_233952192434282496`

新增证据：

- 当前配置为 `MODE_USING_RUNNING_PARALLEL_MODE=true`、`MODE_USING_939_MODE=false`：
  - `MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_POS=false`。
  - `MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_SENSOR=false`。
  - 实际候选生产路径是每步调用的 `GaeactorProcessor::refresh_event_type(..., itype=0)`，不是第 38 轮补强的 `trigger_refresh_event_by_sensor()`。
- 因此当前日志中 `[GAEA-841][coverage_remove]` 为 0，不代表索引完整，而是第 38 轮诊断点没有覆盖当前并行全量刷新路径。
- SQLite `sensingconnection` 显示两条稳定不同的生命周期：
  - `233169447719174205 -> 233169447719174210 usage=8` 能持续更新到 `distance=1218.32m`，随后由配置半径对应的越界 update 转 remove，表现为及时回收。
  - `233169447719174202 -> 233169447719174208 usage=8` 的候选经常在 `distance=1084-1116m` 提前停止；后续没有物理 update/remove，只能由下游 `stale_echosense_timestamp` 补 invalid，表现为固定的延迟回收。
- 感知 H3 列表由 `LocationHelper::getPolygonResulutionIndex()` 生成，当前调用 `polygonToCells(..., flags=0)`：
  - H3 4.1 的 `flags=0` 是 cell center containment，只收录中心点落在多边形内的单元。
  - 边界相交但中心点在多边形外的单元不会进入 broad-phase，能解释同一半径在不同地理位置/网格相位下，一条轨迹能走到范围外，另一条在范围内约 `90m` 就断流。
- 覆盖 miss 生命周期还存在时间单位错误：
  - `curTimestamp = sim_timestamp * 1000`，单位是毫秒。
  - `EVENT_UPDATE_INTERVAL_US=250000`、`EVENT_COVERAGE_MISS_GRACE_US=3000000` 却按微秒数值定义。
  - 所谓 `3s` coverage miss grace 实际成为 `3000` 个仿真秒，导致并行全量刷新即使识别 miss，也无法在本轮巡逻内主动 emit remove。

判断：

- “立即或约 20s、没有中间值”不是随机前端 TTL，而是两条离散后端路径：候选覆盖到边界时走显式 remove；边界单元漏覆盖时候选直接断流并走 stale 兜底。
- 修复应完善由感知多边形生成的 H3 候选覆盖，并修正 coverage miss 时间单位；不能增加目标 ID、固定距离或固定感知半径条件。

### 修改记录 41：感知多边形使用 overlapping H3 覆盖并统一 miss 时间单位

时间：`2026-08-13 19:35 CST`

计划文件：

- `CppSharedArtifacts/gaeactor-utils-location/LocationHelper.h`
- `CppSharedArtifacts/gaeactor-utils-location/LocationHelper.cpp`
- `GaeactorEngineDynaModex/dyniel/instagent/InstSensingMedia.cpp`
- `GaeactorEngine/gaeactor-environment/gaeactor_processor.cpp`
- `GaeactorEngine/gaeactor-environment/gaeactor_processor_normal.cpp`
- `GaeactorEngine/gaeactor-environment-ex/gaeactor_processor.cpp`
- `GaeactorEngine/gaeactor-environment-ex/gaeactor_processor_normal.cpp`

修改目标：

- 新增通用的 polygon overlapping H3 API，使用 H3 4.1 `polygonToCellsExperimental` 的 overlapping containment；失败时回退现有 center containment。
- `InstSensingMedia` 的物理感知候选索引改用 overlapping API，使所有与配置感知多边形相交的边界单元进入 broad-phase；范围和形状变化时自动重新生成，不依赖距离常量。
- 将事件生命周期常量与 `sim_timestamp * 1000` 的毫秒单位对齐，恢复既有 `250ms` update interval 和 `3s` coverage miss grace 的真实语义。

构建与部署验证：

- `2026-08-13 19:25 CST` 使用 `TARGET_ARCH=amd64 BUILD_MODE=native BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh` 完成 Release 全量构建和打包：
  - `gaeactor-utils-location`、`gaeactor-environment`、`gaeactor-environment-ex`、`instagent` 和 `gaeactor-hub` 均编译、链接成功。
  - 生成 `gaeactor-build/dist/gaeactor_release_develop_linux_amd64.tar.gz`。
  - 构建输出仅有仓库既有格式化、Qt deprecated 和三方动态库版本告警，没有本轮修改导致的错误。
- 使用 `TARGET_ARCH=amd64 BUILD_MODE=native STATIC_GAEACTOR_STABILITY_SECONDS=5 ./scripts/dev/redeploy-static-engine.sh` 部署新包：
  - static gaeactor 启动稳定，hub `19088`、manager `19089` 正常。
  - gateway/user/core、Mongo、Nacos、MinIO、Neo4j 和 static gaeactor smoke 全部通过。
- 重部署只结束并重启 `static` 组，不会结束已运行的业务 record：
  - `sr_233952192434282496` 的 hub、environment 和 sensor cluster 进程仍保持 `2026-08-13 18:40 CST` 的启动时间。
  - `/proc/<pid>/maps` 中该 record 加载的 `libinstagent.so`、`libgaeactor-environment.so`、`libgaeactor-utils-location.so` 均标记为 `(deleted)`，说明它仍执行重部署前已映射的旧 inode。
  - 因此该 record 后续追加日志仍只能作为修复前基线，不能用于判断本轮代码是否收敛；必须正常停止后启动新 record 才会加载新动态库。

运行验证待执行：

- 启动加载新动态库的新 record，多轮验证目标 `208` 的物理候选不再在 `1084-1116m` 提前断流，并出现正常边界 update/remove 或 `[coverage_remove] emit_remove reason=CoverageMiss`。
- 对比目标 `208/210` 的 valid -> invalid 写入延迟和最终显示回收行为，重点统计最大延迟及是否仍存在约 `20s` 的离散档位。

### 更正：边界覆盖实验冻结的真正原因

时间：`2026-08-13 19:35-22:38 CST`

先后验证过 overlapping、边界 path/ring、精确 path、全 ring、采样边界和实体邻格等通用 H3 覆盖方案。各实验都在约 `sim=19s` 停止推进，因此曾暂时回退边界方案。

重新在原 center-fill 索引上保留完整 step 日志后确认：冻结发生在首次 `CoverageMiss` 达到删除条件时，与边界单元如何生成无关。并行 environment 清理循环持有 `m_exist_events_map` 当前 key 的写 accessor，又调用 `emit_remove_and_erase_event()` 对同一个 key 获取第二个写 accessor，形成确定性的同线程自锁。

修正位置：

- `GaeactorEngine/gaeactor-environment/gaeactor_processor.cpp`
- `GaeactorEngine/gaeactor-environment-ex/gaeactor_processor.cpp`

两个并行实现中的 entity refresh、sensor refresh 和 full refresh 共 6 个分支，在调用统一删除函数前显式 `release()` 当前 accessor。normal 串行实现使用 `unordered_map` iterator 和外层 `QWriteLock`，不存在同键 accessor 重入，不做对应修改。

验证记录：

- `sr_233953991357018113`：异步调度实验越过 `sim=19.1`，证明删除自锁解除；异步调度本身后续阻塞，相关调度实验已回退。
- `sr_233954067867807745`：恢复原同步回调调度，只保留 accessor 修复，仿真持续推进到 `sim>250s`，多次发出 `[coverage_remove] emit_remove`，未再冻结。
- 曾加入的 `Instagent` 按距离强制 REMOVE 已从实际工作树删除；后续结论不依赖目标 ID、固定距离或固定感知半径。

### 修改记录 42：恢复 overlapping 索引并让 CoverageMiss 即时删除

时间：`2026-08-13 22:40 CST`

文件：

- `CppSharedArtifacts/gaeactor-utils-location/LocationHelper.h`
- `CppSharedArtifacts/gaeactor-utils-location/LocationHelper.cpp`
- `GaeactorEngineDynaModex/dyniel/instagent/InstSensingMedia.cpp`
- `GaeactorEngine/gaeactor-environment/gaeactor_processor.cpp`
- `GaeactorEngine/gaeactor-environment/gaeactor_processor_normal.cpp`
- `GaeactorEngine/gaeactor-environment-ex/gaeactor_processor.cpp`
- `GaeactorEngine/gaeactor-environment-ex/gaeactor_processor_normal.cpp`

改动：

- 新增 `getPolygonOverlappingResolutionIndex()` / `getPolygonOverlappingResolutionCells()`，通过 H3 4.1 自带的 `polygonToCellsExperimental(..., CONTAINMENT_OVERLAPPING)` 收录所有与感知多边形相交的边界单元。
- overlapping 失败或返回空集合时回退原 center containment；结果统一排序、去重，避免并行容器遍历顺序导致感知索引每步伪变化。
- 只把 `InstSensingMedia` 的物理候选索引切换到 overlapping；地图、展示和其他 polygon fill 调用保持原语义。
- `USING_TARGET_RESOLUTION` 和动态分辨率两个分支都写入同一个 `_h3indexlist_tmp`，避免编译配置切换后绕过实际缓存更新。
- `CoverageMiss` 一旦由全量索引刷新确认，立即进入统一 REMOVE，不再使用固定 3 秒 grace。`SensorCleared`、`EntityCleared`、`ForceClear` 语义不变。
- 覆盖范围完全由运行时多边形和所选 H3 分辨率生成；修改感知范围或形状时会自动重算，没有火源类型、目标 ID、距离或半径硬编码。

构建部署：

- `TARGET_ARCH=amd64 BUILD_MODE=native BUILD_PACKAGE_TARGETS=Release ./LaViCDeploy/scripts/dev/build-engine.sh` 通过。
- 生成 `gaeactor_release_develop_linux_amd64.tar.gz` 和 `gaeactor_release_develop.tar.gz`。
- `TARGET_ARCH=amd64 BUILD_MODE=native STATIC_GAEACTOR_STABILITY_SECONDS=5 ./scripts/dev/redeploy-static-engine.sh` 通过，完整 smoke 全部正常。

### 运行验证 43：多轮巡逻不再进入 20 秒 stale 路径

时间：`2026-08-13 22:51-22:58 CST`

record：`sr_233954167796707330`

日志：

- `LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 225126_sr_233954167796707330_start.log`

结果：

- 仿真持续推进到 `sim≈341s` 后正常停止；没有在 19 秒删除阈值冻结。
- 目标 `233169447719174208` 至少 6 次 `CoverageMiss`：`100.999`、`112.699`、`214.899`、`317.6`、`329.7`、`341.4`。
- 目标 `233169447719174210` 至少 5 次 `CoverageMiss`：`48.5`、`118.699`、`188.899`、`259.099`、`329.3`。
- 实际进入输出链的目标 REMOVE 都在同一轮完成 `instagent_sensing_graph_input -> channel_publish_sensing -> channel_subscribe_remove_sensing -> sensing_index remove`，随后 target info 发布 `bvalid=0`，没有等待下游 stale invalid。并行分区还会输出不进入最终聚合链的重复 coverage 诊断，不能单独按该行计为显示状态变化。
- SQLite 已落盘的前两轮样本中，最后 valid sensing 到 REMOVE 的最大写入间隔为 `300ms`；后续日志样本为同一步或相邻 `100-200ms` 刷新。
- REMOVE 后到下一次真实入场前，活动索引保持 remove；迟到的同版本消息由 `suppress_stale_event` 拒绝，没有 valid 回灌覆盖墓碑。
- 日志没有 `instagent_force_echosense_radius_remove`，确认本轮验证不依赖距离兜底。
- `sim=312.9` 出现过 1 次 `agent_step-----last_step_unfinished_skip`，下一步继续推进并完成后续多轮 remove，不构成冻结或 20 秒清理档位。

结论：

- 原来的离散现象由“边界候选漏覆盖后走约 20 秒 stale”与“候选完整时走显式 remove”两条路径造成。
- 当前边界候选覆盖完整，索引 miss 本身直接产生 REMOVE；本轮后端日志和 target 状态中未再观察到约 20 秒回收路径。

## 2026-08-13 23:08 CST 第四十四轮：同一想定仍出现立即回收与约 20 秒回收

用户在同一个持续运行的想定中再次确认：同一路径既会立即回收，也会残留约 `20s`。这说明“运行验证 43”只证明了后端 sensing/target 状态及时失效，不能据此断言画面 primitive 已及时删除。

record：`sr_233954302907691008`

日志：

- `LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-13 230837_sr_233954302907691008_start.log`
- SQLite：`LaViCDeploy/.dev/runtime/gaeactor/gaeactor_linux_amd64/gaeactor_linux/OriginalData/202608131508-sostep_233169447725072385/sr_233954302907691008/debugdata/gaeactor_data.db`

### 后端状态与显示状态分层核对

- 目标 `233169447719174208`、`233169447719174210` 的 usage=8 sensing、usage=1 echo sensing 和 targetinfo 均在离场后及时进入 remove/invalid。
- 日志在多轮 `CoverageMiss` 后持续出现 `clear_echo_smd_output`，例如目标 `210` 在 `sim=610.2s`、目标 `208` 在 `sim=546.5s/558.6s/570.3s` 进入回波空面清理。
- 因而本轮约 20 秒残留不再是 H3 边界候选断流，也不是 targetinfo 回灌；问题位于 `AgentDataDriver -> WebSocket -> LaViC3DWEB Worker -> Cesium primitive` 的显示消费链路。

### 当前 record 的旁路 WebSocket 证据

URL：`ws://127.0.0.1:7980/api/v1/lavic-core/connect/sr_233954302907691008`

45 秒实时解码结果：

- 总帧：`9997`
- `0x07` 感知域面：`1106`
- usage=1 非空回波面：`58`
- usage=1 空回波面：`3`
- protobuf 解码错误：`0`

同一回波显示键的关键帧：

- `src=233169447719174210`
- `dst=7267919659890826578`
- 非空面持续更新到 `sim=743.9s`
- `sim=750.6s` 收到 `polygonlist=0` 的空面；同一时刻服务端共发出 3 个相关空面帧

这证明后端确实把即时清理语义送到了 WebSocket，约 20 秒残留来自浏览器消费端未稳定应用空面，而不是服务端固定延迟发送。

### 前端根因

`LaViC3DWEB/src/views/socketRequest.vue` 原调度实现存在两个竞争条件：

1. WebSocket 帧交给 5 个解析 Worker；当 5 个 Worker 都忙时，`getAvailableWorker()` 返回 `null`，`creatHandlePosWorker()` 直接结束，没有队列、重试或告警。普通非空面持续高频发送，偶尔丢失会被下一帧覆盖；remove 空面只在离场时短促发送，丢失后只能等待 `DOMAIN_INACTIVE_TIMEOUT` 兜底，因此形成“收到则立即回收、丢失则固定超时回收”的离散现象。
2. 多 Worker 并行解析没有携带 WebSocket 接收序号。即使空面未丢，较早的非空面也可能晚于空面返回主线程，再次覆盖同一 `domainMapData` 键并重建 primitive。

此外，`purgeDomainCacheByBaseId()` 命中第一个缓存条目后就 `break`，不能保证同一 primitive 基键的历史缓存全部清除。

### 修改

修改文件：

- `LaViC3DWEB/src/assets/js/workers/agentPositionWorker.js`
- `LaViC3DWEB/src/assets/js/workers/handleAgentPosWorker.js`
- `LaViC3DWEB/src/views/socketRequest.vue`

实现：

- 在 WebSocket 收包入口生成单调递增序号，并随数据传递到解析 Worker 和 `polygonPosition` 返回值。
- 增加 FIFO 待处理队列；Worker 全忙时保留帧，空闲后继续分发，不再按负载静默丢弃消息语义。
- Worker 完成一次解析后显式发送 `processingComplete`；不再把 30ms heartbeat 或其他消息误判为 Worker 空闲。
- 对每个感知域显示基键记录最新接收序号，拒绝并行解析后晚到的旧帧，防止旧非空面覆盖新空面。
- 空 `polygonArray` 按序到达后立即清除该基键的全部缓存、脏标记、2D primitive 和 3D sensor primitive；30 秒 inactivity 只保留为断连兜底。
- `purgeDomainCacheByBaseId()` 删除全部匹配项，不再首条命中后退出。

约束：

- 没有目标 ID、火源类型、距离、感知半径或固定巡逻路线硬编码。
- 显示键仍由消息中的 `uildsrc + uilddst + wave usage` 生成；修改感知范围、形状或 H3 分辨率不需要调整前端清理逻辑。
- 本轮不回退 overlapping H3 索引和后端显式 REMOVE，它们继续保证上游能稳定产生 remove；前端修改只保证已有 remove 不丢失、不乱序。

验证：

- `git diff --check` 通过。
- `npm run build` 完成，`dist/index.html` 更新于 `2026-08-13 23:20 CST`。
- 运行中的 Vite 开发服务为 `http://127.0.0.1:5173/`，已加载源码修改；仍需在该版本页面中继续多轮巡逻，确认不再进入 inactivity 超时档位。

## 2026-08-13 23:31 CST 第四十五轮：增加独立火源/UAV 回收验证组

为提高同一想定中的并发样本量，在现有两组巡逻之外增加一组独立验证对象：

- 火源：`fire-source-003`，位置 `lon=119.947, lat=30.73, alt=200m`。
- 巡逻无人机：`uav-observer-03`，起点 `lon=119.9374, lat=30.7412, alt=80m`，目标航点位于第三火源上方 `alt=120m`。
- 起点与火源水平距离约 `1547m`，大于从现有 UAV 模板继承的 `1200m` 探测半径；往返循环会稳定覆盖“范围外 -> 入场 -> 离场”。
- 第三火源不分配 `fire-bomb-03/04` 等既有灭火弹，避免影响前两处火源的灭火 OODA。

结构修改：

- `agentInstances`、`agents`、`agentRunningPatterns[0].patternAgents`、`simulation.runningPatterns[0].patternAgentUpdates` 均由 `15` 项增加到 `17` 项。
- 新对象复用当前火源和 DJI UAV 的模型、动力学、感知域及 OODA 配置，只替换实例唯一标识、显示名称、位置和航点引用。
- 感知范围仍由 UAV 的 `fldmds/smds.radius=1200` 配置驱动，没有在回收代码中添加目标 ID、坐标或距离特判。
- 同步更新 `forest-fire-lavic-scenario.zip` 后，需要重新导入/启动想定；已运行 record 不支持热插入实例。
- 首次调用当前 `inputSimulation` 接口时，后端拒绝旧包在 `agentInstances` 中重复携带的 `fldmds` 字段；当前 `AgentInstance` DTO 不包含 `fldmds`/`agentNote`。
- 已从全部实例对象移除这两个旧版冗余字段；完整感知配置仍保留在 `agents` 模板，并通过实例 `agentKey` 关联，不改变 UAV 感知能力。

### 首轮导入暴露的回波模板缺口

首次成功导入得到：

- simulation：`sostep_233954667541082113`，名称后缀“副本（8）”
- record：`sr_233954677039738881`
- 第三无人机运行 ID：`233954667521290328`
- 第三火源运行 ID：`233954667521290336`

该 record 的感知 REMOVE 链正常：第三组在 `sim=33.4s`、`62.2s` 两次出现
`CoverageMiss -> publish REMOVE -> sensing_index removed=1 -> fire OODA`。但旁路
WebSocket 在连续 `35s` 内收到 `1162` 个 `0x07`，全局没有任何 `usage=1` 帧。

对比 Mongo 中可正常生成回波的旧火源 `AGENTKEY_233169447494123520` 后确认：本次
导入的三处火源 `fldmds=[]`，而 OODA 仍调用 `smd_create("huoyuanhuibo", ...)`，所以
没有可实例化的回波场域。该缺口与索引覆盖无关，是想定源数据没有同步此前已验证的
火源模板。

修正：

- 在三处 `agents` 火源模板中补齐 `huoyuanhuibo`，其 SMD 为 `frqusage=1`、
  `sensorcluster_direct`。
- 将三处生成回波 OODA 同步为已验证版本：探测 ADD/UPDATE 时使用 `smd_create`
  返回的动态 SMD ID 调用 `smd_orient`；REMOVE 时按探测事件 modsig 回收。
- `agentInstances` 仍不携带 `fldmds`，避免重新触发 DTO 导入失败。
- 修改属于想定配置修复，没有向引擎或前端增加距离、坐标、目标 ID 特判。

### 修正版导入与运行验证

修正版导入得到：

- simulation：`sostep_233954741686153217`，名称后缀“副本（9）”
- pattern：`pttn_233954741683793938`
- record：`sr_233954746207744001`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-14 000459_sr_233954746207744001_start.log`
- 第三无人机运行 ID：`233954741679337525`
- 第三火源运行 ID：`233954741679337533`
- 第三组探测 modsig：`629119910728119384`
- 第三组动态回波 SMD：`1778620914649312379`

Mongo 导入结果确认三处火源均保留一个 `huoyuanhuibo` 场域，`frqusage=1`。新 record
运行后，第三组在 `sim=34.4s` 离场，索引删除 `removed=1`；`sim=39.4s` 清空动态回波。
之后同一组在 `sim=43.2s` 再次输出非空回波，并在 `sim=49.7s` 输出空回波；后续
`sim=63.4s` 的 `CoverageMiss` 与 `clear_echo_smd_output` 在同一仿真时刻完成。

45 秒 WebSocket 旁路抓取结果：

- 总帧：`14904`
- `0x07`：`2354`
- protobuf 解码错误：`0`
- 第三组主回波键 `src=233954741679337533,dst=1778620914649312379`：非空 `201`
  帧、空 `6` 帧
- 该键状态序列：`21.4s nonempty -> 39.4s empty -> 43.2s nonempty -> 49.7s empty
  -> 49.9s nonempty -> 63.4s empty`
- 空帧也以第三无人机源 ID `233954741679337525` 对同一回波 SMD 发送，抓取到 `4` 帧；
  前端基键清理可覆盖两种 REMOVE 输出方向。

因此新增第三组已经可以作为独立回波回收样本。当前旁路证据未出现约 `20s` 后才发送
空帧的情况；首个周期存在约 `5s` 的 `stopSensingIn` 窗口，后续周期可在 CoverageMiss
同一仿真时刻清空。最终 Cesium 画面是否稳定应用空帧仍应在修正版页面中多轮观察。

## 2026-08-14 00:33 CST 第四十六轮：第三组改为远距离椭圆闭环巡逻

根据验证要求，第三组不再使用“起点到火源中心”的两点往返线段，改为以
`fire-source-003 (119.947, 30.73)` 为中心的真实椭圆闭环航线：

- 16 个等参数角航点，航点关键字 `dji_observer_ellipse_03`。
- 长半轴约 `2400m`，短半轴约 `900m`，即长轴约 `4800m`、短轴约 `1800m`。
- 西侧长轴端点为起点：`lon=119.9219187, lat=30.73, alt=120m`，距火源约
  `2397m`，比原起点约 `1547m` 进一步拉开约 `850m`。
- 航线上最近点距火源约 `899m`，最远点约 `2397m`；相对 UAV 配置中的
  `radius=1200m`，每圈会形成四次稳定的入场/离场穿越。
- 初始航向调整为 `145deg`，与西侧端点到下一航点的切线方向一致。

实现依据：`iagnt_dynamics_evtol_simple::update_runtime_major_waypoints()` 会把航点逐项
加入 `PolygonHeadings`，且 `EVTOLSimple` 默认使用闭合路径。因此直接提供椭圆离散点，
不需要增加路线控制脚本或距离判断。

同步范围：

- `agentInstances` 中的 `uav-observer-03`
- `agents` 中的 `uav-observer-03` 模板
- `agentRunningPatterns[0].patternAgents` 中的 `uav-observer-03`
- `simulation.runningPatterns[0].patternAgentUpdates` 中的初始航向

本轮只修改想定航点配置，没有修改感知半径、索引实现或回收逻辑，也没有添加目标 ID、
坐标或距离硬编码到运行时代码。

首次运行验证发现，原 UAV 模板的 `V_min=200m/s`、`V_max=270m/s` 与小半轴椭圆不
匹配：位置旁路抓取显示无人机越过西侧航点继续外飘，距中心达到约 `4160m`。按
`omega_max=0.52rad/s` 估算，其转弯尺度大于椭圆端部曲率半径，配置成 16 个航点并不
等于实际能够沿椭圆飞行。

因此进一步将第三架 UAV 的想定动力学参数调整为 `V_min=45m/s`、`V_max=65m/s`、
`d_slow=500m`，并把短半轴由 `700m` 增至 `900m`。其他两架 UAV 的动力学配置不变；
该调整仍位于 `agents[].missionableDynamics[].dynSettings`，没有修改 EVTOL 引擎实现。

### 导入与实际闭环验证

原速度配置的失败样本为：

- simulation：`sostep_233954976990015488`，名称后缀“副本（10）”
- pattern：`pttn_233954976987787282`
- record：`sr_233954982194884608`
- 第三无人机运行 ID：`233954976983068672`

该 record 的 20 秒位置抓取覆盖 `sim=631s~830s`，第三无人机距火源由约 `2283m`
继续增至约 `4160m`，没有进入 `1200m` 感知范围。确认动力学与路线曲率不匹配后已
停止该 record，不能将其用于回收稳定性验证。

低速椭圆修正版导入并运行得到：

- simulation：`sostep_233955011508350977`，名称后缀“副本（11）”
- pattern：`pttn_233955011506647058`
- record：`sr_233955013082918913`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-14 003855_sr_233955013082918913_start.log`
- 第三无人机运行 ID：`233955011501535269`
- 第三火源运行 ID：`233955011501535272`

验证期间曾通过正式 `progressCtrl` 接口请求 `10x`，接口返回 `accepted`，但 WebSocket
仿真时间戳仍按约 `1x` 推进，说明该 record 的引擎倍速并未实际改变；完成抓取后控制值
已恢复为 `1x`。三段位置旁路数据累计覆盖约 165 秒，均无 protobuf 解码错误，合并结果
如下：

- 覆盖 `WS`、`ES`、`EN`、`WN` 四个象限，证明实际轨迹围绕火源闭合运行，而非沿
  单向航迹外飘。
- 实测经度包络约 `119.9263816~119.9702615`，纬度包络约
  `30.7202705~30.7376983`。
- 实测距第三火源约 `853m~2273m`，稳定跨越配置中的 `1200m` 感知边界，且没有再次
  出现失败样本约 `4160m` 的外飘。
- 连续数据明确捕获 `in -> out -> in` 三次跨界；随后一段开始时已由 `1037m` 进入
  `1824m` 的范围外状态，说明第四次 `out` 发生在两次抓取的间隙。之后轨迹经过西侧
  外缘并重新转向西南内侧，闭环继续循环。

当前运行 record 保持 `1x`，可直接在前端继续观察。想定 JSON 与 ZIP 中的三份航点
副本均为同一组 16 点椭圆，第三架 UAV 的低速动力学只配置在该实例模板中，不影响
前两架既有巡逻无人机。

## 2026-08-14 01:08 CST 第四十七轮：三架 UAV 全部改为椭圆闭环巡逻

第四十六轮只改动了第三架 UAV，不符合“三架巡逻无人机都使用椭圆环形航线”的想定
要求。本轮将同一生成规则应用到全部三组：

- `uav-observer-01` 围绕 `fire-source-001 (119.9526, 30.7524)`。
- `uav-observer-02` 围绕 `fire-source-002 (119.9254, 30.7338)`。
- `uav-observer-03` 围绕 `fire-source-003 (119.9470, 30.7300)`。
- 每条路线均为 16 个等参数角航点，长半轴约 `2400m`、短半轴约 `900m`，起点位于
  西侧长轴端点，初始航向为 `145deg`。
- 三条路线的配置点距各自中心均约 `899m~2397m`，相对配置中的 `1200m` 感知半径，
  每圈各形成四次入场/离场穿越。
- 三架 UAV 均使用已在第三组验证过的 `V_min=45m/s`、`V_max=65m/s`、
  `d_slow=500m`，避免前两架继承原 `200~270m/s` 后在椭圆端部外飘。

同步修改每架 UAV 在 `agentInstances`、`agents`、`patternAgents` 中的路线副本，以及
`patternAgentUpdates` 初始航向。结构校验确认每架的三份路线完全一致、均为 16 点，
且三个航点关键字分别为 `dji_observer_ellipse_01/02/03`。

本轮仍仅修改想定配置，没有修改感知半径、索引覆盖、REMOVE 回收实现，也没有在运行
时代码中写入火源坐标、距离或实例 ID 特判。修改后的包需要重新导入并启动；第四十六轮
“副本（11）”只能用于第三架椭圆路线的历史验证，不能作为本轮三架椭圆配置的运行证据。

### 副本（12）导入与三机运行验证

本轮配置导入并启动得到：

- simulation：`sostep_233955259693576193`，名称后缀“副本（12）”
- pattern：`pttn_233955259692396562`
- record：`sr_233955266505650181`
- 日志：`LaViCDeploy/.dev/runtime/serviceData/logs/2026-08-14 011109_sr_233955266505650181_start.log`
- 三架 UAV 运行 ID：`233955259685580849`、`233955259685580850`、
  `233955259685580852`
- 三处火源运行 ID：`233955259685580860`、`233955259685580858`、
  `233955259685580855`

Mongo 导入结果确认三架 UAV 的航点关键字分别为 `dji_observer_ellipse_01/02/03`，每条
均为 16 点。WebSocket 在同一 `sim=41.3s~81.2s` 窗口内同时抓取三机位置，每架各
`400` 个位置样本，protobuf 解码错误为 `0`：

- 三架均从各自火源西南象限运行到东南象限，实际轨迹互为中心平移，不再存在前两架
  沿两点路线往返、第三架单独椭圆的差异。
- 三架距各自火源的窗口最小值均约 `854m`，最大值约 `1686~1690m`。
- 三架分别在 `sim=70.2s/70.3s/70.3s` 完成由 `1200m` 范围内到范围外的穿越。
- 运行日志随后记录三组对应的 `CoverageMiss` 与 `clear_echo_smd_output`，说明三条新
  路线均实际驱动感知入场/离场，而不只是静态航点导入成功。

当前有效运行 record 为“副本（12）”的 `sr_233955266505650181`。尝试停止旧“副本
（11）”时服务端返回“想定未启动”，说明旧 record 已不处于运行态，不会与本轮观察混淆。
