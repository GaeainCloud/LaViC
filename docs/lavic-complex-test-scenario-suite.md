# LaViC 复杂测试想定套件

## 套件范围

| 编号 | 想定 | 实例数 | 核心验证 |
|---|---|---:|---|
| S01 | 争夺制空与防空压制 | 35 | 双向空战、雷达开关、电子干扰、SEAD |
| S02 | 三目标区同步联合打击 | 39 | 资源约束、时间窗、诱饵、机动目标改靶、BDA |
| S03 | 海上编队护航与反潜 | 36 | 水面/水下/航空动力学、雷达与声呐融合 |
| S04 | 岛岸登陆与纵深协同 | 41 | 海空地阶段依赖、子车辆卸载、区域占领 OODA |

四个想定共包含 151 个实例。所有坐标均为虚构测试区域，使用 WGS84 经纬度与米制高度。

## 共通实现边界

- 全部单位、武器、目标和区域均使用 `Instagent`。
- 武器和登陆车辆通过 `asmParentPath` 表达父子挂载。
- 动力学覆盖 refined aircraft、EVTOL、missile targeting、loiter munition、simple ship、
  simple submarine、simple vehicle 和 immobility。
- 感知覆盖可见光/微波探测、电子干扰、目标回波和机械声波声呐。
- 外部 runtime-agent 只能下发实例动作，不能直接写入命中、毁伤、占领或任务完成状态。
- 启动控制采用统一约定：只有清单中的侦察/反潜 UAV 保留自动起飞和初始航线；其余实例
  的运行样式初速均为 `speed0=0`，以 `startup_control=runtime_agent` 和
  `mission_phase=awaiting_runtime_command` 等待 runtime-agent 分配行为。预设航路及其任务
  速度仍完整保留，供后续 `flyWaypoints`、`NewHeadings`、`shiftVehicleRoute` 等动作使用。
- 命中由目标侧 OODA 按武器 ID 去重；区域占领由区域侧 OODA 根据进入、离开和 REMOVE
  事件推进。
- 动态回波场域关键字使用 `domain_*`。不得使用引擎保留的 `field_` 前缀：
  `Agent.smd_create()` 会把该前缀按场域主键而不是关键字解析，关键字与主键不相同时会
  静默创建失败。四个校验器会检查回波 OODA 的场域绑定和该前缀约束。
- 动态回波只响应敌方感知。回波 OODA 使用事件发现者的 `a_iffcode` 与当前被发现实例的
  `self_iffcode` 比较，相等时直接返回；不得仅用实例 ID 排除“自己探测自己”，否则同阵营
  其他单位仍会生成回波。
- `agentInstances` 不复制 `agents[].fldmds`，保持当前后端 DTO 兼容性。

## 交付目录

- `runtime-agent/examples/workspace-contested-air-sead`
- `runtime-agent/examples/workspace-multi-target-tot`
- `runtime-agent/examples/workspace-maritime-escort-asw`
- `runtime-agent/examples/workspace-joint-island-operation`

每个 workspace 根目录包含 `runtime.json`、共享规则/场景/记忆/工具文档、`plans/` 和
`.agents/` 角色定义；其 `lavic-scenario/` 子目录包含生成器、导入 JSON、导入 ZIP、期望
清单、静态校验器和 README。Runtime Agent 读取 workspace 根目录，LaViC 前端只导入
`lavic-scenario/` 内的 ZIP。

| 想定 | Runtime Agent 角色数 | OODA 编排重点 |
|---|---:|---|
| S01 | 5 | 蓝方制空/SEAD、红方 IADS、空情融合、对称审查 |
| S02 | 4 | ISR 确认、唯一武器分配、分区打击、BDA 审查 |
| S03 | 5 | 雷达/声呐融合、护航防空、ASW、红方协同攻击 |
| S04 | 5 | 联合阶段门控、火力、登陆部署、区域占领、禁火审查 |

## 全套校验

```bash
bash runtime-agent/examples/validate-lavic-scenario-suite.sh
```

该命令先检查四个 Runtime Agent workspace 的必需上下文文件、计划和 `runtime.json` Agent
引用，再依次重新生成四个 LaViC 想定、执行结构和语义校验、重建 ZIP，并测试 ZIP 完整性。
Runtime Agent schema 和内容契约由 `tests/runtime/workspace-loader.test.ts` 覆盖。
校验还会逐实例断言：UAV 的初速等于首航点任务速度，所有非 UAV 的初速必须为 0，并且
`startup_control` 与实际启动方式一致。
