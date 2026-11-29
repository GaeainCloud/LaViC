# runtime-agent 与 px4ctbr 融合记录

## 基本信息

- 集成分支：`integration/runtime-agent-px4ctbr`
- 基础分支：`develop`
- Gaeactor 主基线：`origin/px4ctbr` (`a0b77e7`)
- 待合入分支：`origin/runtime-agent` (`277c031`)
- 决策日期：2026-08-19

## 合并目标

以 px4ctbr 的 Gaeactor/OODA/回波闭环和 CTBR 动力学实现为主，融合
runtime-agent 的运行时动作控制、复合数据键、事件版本和删除优先级设计。
除 Gaeactor 核心及其直接验证链路外，冲突默认采用 runtime-agent 的实现。

## 冲突处理原则

### Gaeactor 核心

1. 感知连接以 `(bid, modsig, aid)` 复合键标识，保留 runtime-agent 的版本比较和
   同版本 REMOVE 优先规则。
2. 保留 px4ctbr 的 sensing/target tombstone、延迟事件抑制、H3 覆盖判定、
   直接回波清理和 OODA 诊断链。
3. 回波缓存采用 runtime-agent 的复合事件键，不能退化为仅以 sensing media ID
   为键；px4ctbr 的清理函数必须适配复合缓存并遍历全部相关目标。
4. ECHOSENSE 删除由感知覆盖/OODA 来源负责，普通 RF 瞬时失配不得误删回波。
5. 保留 runtime-agent 的 stale invalid 宽限、IFF 阵营过滤和 REMOVE 事件队列保护。
6. `driverpool` 保留 runtime-agent 的 AgentCommand、动作契约、校验、状态和事件接口，
   融合 px4ctbr 的批次 generation、异常隔离、阻塞任务 quarantine、背压和卡死恢复。
7. `TaskThreadPoolEx` 以 px4ctbr 为主；恢复逻辑必须验证不会在旧 worker 仍写数据时
   提前释放下一仿真步。
8. CTBR 动力学、动作模板和插件注册采用 px4ctbr；runtime-agent 的 refined-aircraft
   动力学契约继续保留。

### 非核心模块

1. 前端、后端、部署和通用脚本冲突默认采用 runtime-agent。
2. 与 Gaeactor 回波协议直接相关的前端 remove matching 工具及测试可保留 px4ctbr，
   但必须验证与 runtime-agent WebSocket 消费逻辑兼容。
3. 无冲突的 px4ctbr 新增动力学、测试和诊断文件原样保留。

## 已识别风险

1. px4ctbr 的 tombstone 与 runtime-agent 复合键模型不同，不能整文件二选一。
2. 多个回波删除来源可能产生重复 REMOVE 或先删后旧 UPDATE 重现。
3. tombstone、版本表和诊断缓存需要有清理边界，避免长时间仿真内存增长。
4. 并发恢复和 worker quarantine 需要通过连续步进及高负载测试验证。
5. 非核心选择 runtime-agent 后，必须单独回归前端回波删除匹配。

## 验证计划

1. 检查所有冲突标记和未合并索引项。
2. 执行 Gaeactor 核心编译；本机原生仿真模式固定为
   `TARGET_ARCH=amd64`、`BUILD_MODE=native`。
3. 执行 runtime-agent 与 gaeactor-cli 单元测试和类型检查。
4. 执行前端回波删除匹配测试。
5. 启动本地全调试环境，运行 LaViC smoke check。
6. 使用场景回归验证多目标回波、IFF 排除、覆盖移除、旧事件抑制、动作下发和
   连续位置更新。
7. 提交前执行 `./LaViCDeploy/scripts/dev/finish-check.sh --scope changed`。

## 过程日志

- 2026-08-19：从最新 `origin/develop` 创建集成分支。
- 2026-08-19：首次尝试先合入 runtime-agent；无冲突但形成 853 个暂存文件，未提交。
- 2026-08-19：根据“Gaeactor 为核心、其他优先 runtime-agent”的要求撤销首次尝试。
- 2026-08-19：集成分支快进到 `origin/px4ctbr`，准备反向合入 runtime-agent。
- 2026-08-19：执行 `git merge --no-commit --no-ff origin/runtime-agent`，共处理 24 个冲突文件；
  非核心冲突采用 runtime-agent，Gaeactor 冲突按上述原则逐项融合。
- 2026-08-19：`ConnectionChannels` 融合复合感知键、事件版本顺序、pending REMOVE
  和 tombstone；修复删除缓存仍以单一 `aid` 查询复合键导致的编译错误。
- 2026-08-19：`ConnectionRedis` 两分支各有一份 OODA REMOVE 实现，初次融合产生重定义；
  最终保留可从 Redis 回读缺失帧内容的 px4ctbr 实现。
- 2026-08-19：`sensorcluster_direct` 融合 stale invalid、显式干扰失效、目标 tombstone
  和 REMOVE 重发；修复航迹外推引用旧 `simparam` 变量的问题，并统一复用本帧
  `gate_simparam`。
- 2026-08-19：`agentdatadriver` 使用 runtime-agent 复合回波事件键，融合 px4ctbr 的
  sensing/target tombstone 和关联输出清理；删除冲突处理中临时保留的禁用旧实现。
- 2026-08-19：`TaskThreadPoolEx` 以 px4ctbr 的 batch generation、worker quarantine
  和卡死恢复为主，补入 runtime-agent 的完成回调状态与 quiescent batch 收敛接口，
  供 `driverpool` 的步进恢复逻辑使用。

## 验证结果

- 架构模式：amd64 主机、本机原生仿真，`TARGET_ARCH=amd64`、`BUILD_MODE=native`。
- Gaeactor Release 全量构建及打包通过，生成
  `gaeactor_release_develop_linux_amd64.tar.gz` 和 `gaeactor_release_develop.tar.gz`。
- 清理临时融合代码后，`gaeactor-hub` 定向重编译与链接通过。
- runtime-agent TypeScript 编译通过；54 个测试文件、402 个测试全部通过。
- gaeactor-cli TypeScript 编译通过；8 个测试文件、18 个测试全部通过。
- 前端回波 REMOVE 匹配定向测试通过；1 个测试文件、7 个测试全部通过。
- 冲突标记、未合并索引和 `git diff --check` 检查通过。

## 尚需运行态回归

本轮完成静态融合、编译、打包和单元测试。提交合并前仍建议在完整环境中执行连续
步进压力回归，重点观察多目标回波删除、旧事件抑制、worker quarantine、动作下发与
前端连续位置消费；这些运行态指标不能由编译和单元测试替代。
