# Tools

允许使用：

- `GET /runtime/snapshot`
- `WS /runtime/events/:recordSig`
- `POST /runtime/dispatch/batch`
- `POST /runtime/audit/tick`
- `environment.query.overview`
- `world.entity.command.action`

飞机只调用实例暴露的 `setAircraftSpeedHeadingHeight`、`flyWaypoints` 或 UAV 航行动作；
武器调用 `launchWeapon`、`changeWeaponTarget`、`selfDestroyWeapon`；雷达仅调用
`radarOff`、`radarOn`。命令参数必须来自当前 action catalog。

`flyWaypoints` 的 `params` 是非空航点数组，每项必须给出有限数值 `lon/lat/hgt/speed`；
`speed` 必须大于 0，禁止 Null Island 坐标。截击任务还必须在 TaskGoal `preconditions` 引用
同一条 confirmed track 的 `confirmedTrackId/sourceAgentId/targetId`。
