# S01 争夺制空与防空压制

## 仿真目标

本 workspace 驱动 35 个 Instagent 的双向 OODA 对抗。蓝方从西侧基地沿北、南两条走廊
进入目标区，红方以远程预警、两套 SAM 和双机 CAP 构成分层防御。测试重点是空情融合、
电子干扰、雷达开关、制空护航、SEAD 和双向毁伤闭环。

启动时仅 `blue-ucav-01/02` 自动起飞并进入任务航线；其余飞机、地面目标和挂载武器初速
为 0，保持等待，由 runtime-agent 通过实例动作目录分配航线、机动和交战行为。

## 单位、资源与航线

- 蓝方：`blue-awacs-01`、`blue-ew-01`、`blue-ucav-01/02`、
  `blue-strike-01..04`；攻击机各挂 1 ARM、1 PGM、1 AAM。
- 红方：`red-interceptor-01/02` 各挂 1 AAM；两套发射单元共挂
  `red-sam-01..04`；`red-ewr-01` 提供远程空情。
- 北侧攻击航线：`(121.58,29.72,1.0km)` → `(121.73,29.90,4.5km)` →
  `(121.98,29.91,5.5km)` → `(122.16,29.86,4.2km)` →
  `(122.26,29.82,3.5km)`，随后向西脱离。
- 南侧编组沿低空走廊绕至目标区南侧；两架 UCAV 分别覆盖北部 A/B 区和南部 B/C 区。
- 红方截击机在 `121.13–122.30E、29.72–29.92N` CAP 矩形内循环巡逻。

## 动力学、感知和动作

| 对象 | 动力学/感知 | 可用动作 |
|---|---|---|
| 攻击机、预警机、电子战机、截击机 | refined aircraft；预警探测约 26.7 km；25 km 电子干扰范围保持不变 | `setAircraftSpeedHeadingHeight`、`flyWaypoints` |
| UCAV | EVTOL/simple UAV；分区搜索 | `takeoff`、`Hover`、`Resume`、`NewHeading(s)`、`PolygonHeadings`、`ReturnPlatform` |
| EWR/SAM 雷达 | immobility；20/11.7 km 分层雷达感知 | `radarOff`、`radarOn`、生命周期动作 |
| AAM/SAM/ARM/PGM | missile targeting；目标绑定和末段接近 | `launchWeapon`、`changeWeaponTarget`、`selfDestroyWeapon` |

雷达静默通过 PAUSE/RESUME 感知媒体体现；干扰只改变可用航迹质量。所有可毁伤对象运行
`multiTargetHitAssessment`，忽略 REMOVE 和半径外事件，只接受白名单武器并按武器 ID 去重。

## Runtime OODA

1. `airspace-track-fusion` 先按 `iffcode` 排除同阵营回波，再分别融合蓝方
   AWACS/UCAV 与红方 EWR/SAM 雷达证据；两个不同 tick 才形成 confirmed 航迹。
2. 蓝方依据 AWACS/UCAV confirmed 敌方航迹，从 `blue-strike-01..04` 中按顺序筛选平台、
   航线和匹配弹药均可用的攻击机，每个目标一次只派一架。
3. 攻击机平台先执行北/南预设航线；达到合法交战条件后，SEAD 协调员才给该载机实际挂载的
   ARM/PGM 下发发射动作，制空指挥员负责 AAM 和航线调整。
4. `red-ewr-01` confirmed 来袭攻击机后，红方依次派出 `red-interceptor-01/02` 拦截；只有
   截击失败且蓝机进入对应 SAM 雷达范围，才升级为北/南 SAM 单元拦截。
5. 蓝机穿越截击机和 SAM 两层防御且仍可用后，才允许 `blue-strike-01/02` 使用
   `blue-pgm-01/02` 打击 `red-c2-01`。
6. reviewer 对阶段依赖、阵营权限、实例语义、航迹来源、武器挂载、动作类型和重复命令进行
   最终审查。目标 OODA 推进 `intact → damaged/disabled/destroyed`，新的传感器回波才构成 BDA。

## 完成判据

- 双方至少各完成一次合法探测—决策—武器释放—目标评估闭环。
- ARM 不得攻击长期静默雷达；SAM 不得在无雷达依据时发射。
- 同一武器不重复分配，命中不重复计数。
- 蓝方攻击机必须按可用队列依次派出；红方必须先截击机、后 SAM，禁止跳级交战。
- 蓝方至少有一架合法突防并由 `blue-pgm-01/02` 对指挥所形成打击/BDA，或被红方两层防御
  阻止；红方至少完成一次合法截击或 SAM 交战。
