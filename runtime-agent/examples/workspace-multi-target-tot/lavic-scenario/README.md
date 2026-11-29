# S02 三目标区同步联合打击 LaViC 想定

本目录包含可重复生成、校验并导入 LaViC 的 S02 想定。

## 交付物

- `multi-target-tot-lavic-scenario.json`：LaViC `ExportSimulation[]` 导入数据。
- `multi-target-tot-lavic-scenario.zip`：前端导入包。
- `generate-scenario.mjs`：从仓库内已验证的森林防火模板生成本想定。
- `validation/expected-manifest.json`：实例、父子关系、目标命中需求和航线基线。
- `validation/validate-scenario.mjs`：确定性静态校验。

## 想定规模

| 类别 | 数量 |
|---|---:|
| 蓝方/中立平台 | 10 |
| 蓝方武器 | 18 |
| 红方目标与诱饵 | 11 |
| 合计 | 39 |

蓝方包含 2 架轰炸机、4 架攻击机、2 架 ISR UAV、1 架加油机和 1 个基地；武器包括
8 枚巡航弹、8 枚精确制导弹和 2 枚巡飞弹。红方分为 A 区雷达、B 区机场、C 区指挥与
机动发射车目标，并布置两个不计入任务完成度的诱饵。

## 生成和校验

在仓库根目录执行：

```bash
node runtime-agent/examples/workspace-multi-target-tot/lavic-scenario/generate-scenario.mjs
node runtime-agent/examples/workspace-multi-target-tot/lavic-scenario/validation/validate-scenario.mjs
bash runtime-agent/examples/workspace-multi-target-tot/lavic-scenario/build-package.sh
```

生成器依赖仓库内的森林防火导出包、VehicleSimple 和 LoiterMunition 模板。生成后的 JSON
是独立导入物，不要求目标 LaViC 环境读取这些源文件。

## 导入边界

- 武器通过 `asmParentPath=<carrier>/<weapon>` 作为载机子实例。
- 目标感知域只保存在 `agents[].fldmds`，不复制到 `agentInstances`。
- 目标状态仅由 `multiTargetHitAssessment` OODA 推进。
- 诱饵命中后进入 `decoy_hit`，`objective_contribution=0`。
- TEL 使用 `iagnt_dynamics_vehicle_simple` 沿闭合道路机动。
- 巡飞弹使用 `iagnt_dynamics_loiter_munition`，支持盘旋、确认攻击、取消和改靶。
- 固定目标使用 `iagnt_dynamics_immobility`。

ZIP 文件名应保持为 `multi-target-tot-lavic-scenario.zip`，避免后端按 ZIP 名解析相对素材时
出现路径不一致。
