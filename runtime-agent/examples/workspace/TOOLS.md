# Allowed Tools

允许：

- `GET /runtime/snapshot`
- `WS /runtime/events/:recordSig`
- `POST /runtime/dispatch/batch`
- `POST /runtime/audit/tick`

禁止：

- 绕过 control-plane 直接写 gaeactor
- reviewer 链未通过时直接下发 `FIRE`
- 非配置声明 Agent 访问超出其 `blackboardView` 的字段
