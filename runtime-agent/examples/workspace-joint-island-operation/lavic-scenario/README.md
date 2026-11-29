# S04 岛岸登陆与纵深协同 LaViC 想定

本包包含 41 个 `Instagent`：15 个蓝方海空地平台、13 个红方岸防/地面实例、10 枚
挂载武器和 3 个区域实例。

核心配置：

- 两艘登陆舰在经度 `121.78` 等待线前保持，变量 `landing_gate_state=closed`。
- 六辆 AAV 作为登陆舰子实例，执行 `deployChildVehicle` 后分离并进入南北两条地面路线。
- CAS、UAV、护航舰共同压制岸防雷达、岸舰导弹、火炮和纵深指挥节点。
- 三个区域实例分别表示滩头、OBJ-ALPHA 和 OBJ-BRAVO。
- `occupationAssessment` OODA 要求至少两个指定蓝方实例在区域内，且无对应红方装甲；
  滩头保持 10 tick，ALPHA/BRAVO 保持 60 tick 后进入 `secured`。
- 三个区域均标记 `no_fire_zone=1`，供 reviewer 在武器释放前执行禁火审查。
- 所有武器保持父子挂载，红方目标毁伤只能由目标侧命中 OODA 推进。

```bash
node runtime-agent/examples/workspace-joint-island-operation/lavic-scenario/generate-scenario.mjs
node runtime-agent/examples/workspace-joint-island-operation/lavic-scenario/validation/validate-scenario.mjs
bash runtime-agent/examples/workspace-joint-island-operation/lavic-scenario/build-package.sh
```

导入文件：`joint-island-operation-lavic-scenario.zip`。
