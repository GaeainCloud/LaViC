# Allowed Tools

允许：

- `GET /runtime/snapshot`
- `WS /runtime/events/:recordSig`
- `POST /runtime/dispatch/batch`
- `POST /runtime/audit/tick`

禁止：

- 绕过 control-plane 直接写 gaeactor
- 输出冗长态势复述
- 在未确认目标前重复下发打击命令
