# Tools

允许使用：

- `GET /runtime/snapshot`
- `WS /runtime/events/:recordSig`
- `POST /runtime/dispatch/batch`
- `POST /runtime/audit/tick`
- `world.entity.command.action`
- `environment.query.overview`

动作必须来自实体当前动作目录。飞机使用 `setAircraftSpeedHeadingHeight`、`flyWaypoints`；
巡航弹/PGM 使用 `launchWeapon`、`changeWeaponTarget`、`selfDestroyWeapon`；巡飞弹使用
`launchLoiterMunition`、`loiterInTargetArea`、`confirmLoiterAttack`、
`cancelLoiterAttack`、`retargetLoiterMunition`。
