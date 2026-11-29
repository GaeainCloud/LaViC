# Tools

允许使用：

- `GET /runtime/snapshot`
- `WS /runtime/events/:recordSig`
- `POST /runtime/dispatch/batch`
- `POST /runtime/audit/tick`
- `environment.query.overview`
- `world.entity.command.action`

舰艇使用 `SailOut`、`NewHeadings`、`Anchor`、`Resume`；飞机/UAV 使用当前动作目录；
AAV 使用 `deployChildVehicle`、`shiftVehicleRoute`；武器使用 `launchWeapon`、
`changeWeaponTarget`、`selfDestroyWeapon`。所有参数必须来自 runtime action catalog。
