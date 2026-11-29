# Tools

允许使用：

- `GET /runtime/snapshot`
- `WS /runtime/events/:recordSig`
- `POST /runtime/dispatch/batch`
- `POST /runtime/audit/tick`
- `environment.query.overview`
- `world.entity.command.action`

舰艇使用 `SailOut`、`NewHeadings`、`Anchor`、`Resume`；反潜 UAV 使用 `Hover` 等当前
动作目录；飞机使用 `setAircraftSpeedHeadingHeight`、`flyWaypoints`；所有挂载武器只用
其实例暴露的 `launchWeapon`、`changeWeaponTarget`、`selfDestroyWeapon`。
