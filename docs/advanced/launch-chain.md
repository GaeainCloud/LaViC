# LaViC Gaeactor 启动链路文档

## 进程拓扑

```
[C++ 引擎]  gaeactor-hub + gaeactor-hub-manager (端口动态分配)
     │  WebSocket: protobuf 二进制数据 (0x0D位置/0x10事件)
     │  HTTP REST: AgentAction, EventsPageQuery, setHandleAgents
     ▼
[代理 CLI]  gaeactor-cli (端口 3013)
     │  HTTP/WS REST: /runtime/snapshot, /runtime/dispatch/batch, /runtime/events/:recordSig
     ▼
[决策引擎]  runtime-agent (端口 8096/8097)
     │  HTTP: /runtime/command-center, /api/runtime/sessions, /api/runtime/blackboard
     ▼
[Web UI]    浏览器 http://127.0.0.1:8097/runtime/command-center
```

## 端口说明

**C++ 引擎端口在生产环境中动态分配**，不由代码硬编码。引擎启动后通过以下方式获取实际端口:

| 获取方式 | 说明 |
|---|---|
| `CONTROL_PLANE_HUB_URL` 环境变量 | 指定 gaeactor-hub 的完整 HTTP 地址，例如 `http://192.168.1.x:动态端口` |
| `CONTROL_PLANE_HUB_MANAGER_URL` 环境变量 | 指定 gaeactor-hub-manager 的完整 HTTP 地址 |
| `/RuntimeData` HTTP 端点 | hub 启动后调用，返回当前活跃的 WebSocket 端口号 |
| `GaeactorEngineDynaModex` | 引擎动态模式启动脚本自动分配端口并写入环境 |

**固定端口（cli 和 agent 端）:**

| 组件 | 端口 | 说明 |
|---|---|---|
| gaeactor-cli | 3013 | v2 控制平面网关，通过 `$env:PORT` 覆盖 |
| runtime-agent (daemon) | 8096 | 生产模式入口 |
| runtime-agent (demo) | 8097 | 演示模式入口 |

## Windows 快速启动（内置 fixture 模式，无需外部引擎）

```powershell
cd E:\LaViC-Mono\runtime-agent
npm install     # 首次
npm run demo:air-strike
# 浏览器打开 http://127.0.0.1:8097/runtime/command-center
```

## Windows 启动（连接实时 gaeactor-cli + 引擎）

```powershell
# 引擎已由外部启动，获取实际端口后设置环境变量

# 终端1: 启动 gaeactor-cli
cd ..\gaeactor-cli
$env:PORT = "3013"
npm run dev

# 终端2: 启动 runtime-agent
$env:CONTROL_PLANE_MODE = "v1"   # v1 直连引擎; v2 通过 cli 代理
$env:CONTROL_PLANE_HUB_URL = "http://实际IP:引擎Hub端口"
$env:CONTROL_PLANE_HUB_MANAGER_URL = "http://实际IP:引擎Hub-Manager端口"
$env:CONTROL_PLANE_IFFCODE = "red"          # 可选: IFF 阵营过滤
$env:RUNTIME_AGENT_LLM_PROVIDER = "openai-compatible"
$env:RUNTIME_AGENT_LLM_BASE_URL = "https://api.openai.com/v1"
$env:RUNTIME_AGENT_LLM_API_KEY = "sk-xxx"
$env:PORT = "8097"
npm run demo:air-strike
```

## Linux daemon 启动

```bash
cd LaViC-Mono/runtime-agent
npm ci

# 设置引擎端口后启动
export CONTROL_PLANE_MODE=v1
export CONTROL_PLANE_HUB_URL=http://实际IP:动态端口
export CONTROL_PLANE_HUB_MANAGER_URL=http://实际IP:动态端口

npm run daemon:start
npm run daemon:status
npm run daemon:logs
```

## v1 vs v2 控制平面对比

| 维度 | v1 (LegacyV1ControlPlane) | v2 (ControlPlaneClient) |
|---|---|---|
| 连接目标 | C++ 引擎直连 (端口由环境变量指定) | gaeactor-cli (端口 3013) |
| 引擎地址配置 | `CONTROL_PLANE_HUB_URL` + `CONTROL_PLANE_HUB_MANAGER_URL` | 由 gaeactor-cli 内置 |
| 快照获取 | 多个 HTTP 端点聚合 | GET /runtime/snapshot |
| 命令下发 | POST /PoiCmd 或 /AgentAction | POST /runtime/dispatch/batch |
| 实时事件 | WebSocket 二进制 protobuf (0x0D/0x10) | WebSocket JSON /runtime/events/:recordSig |
| 审计 | 无内置审计 | POST /runtime/audit/tick |
| 确定性保证 | `timingGuarantee: "best_effort"` | 取决于 cli 实现 |
| 适用场景 | 开发调试/直连引擎 | 生产环境/通过网关代理 |

## 配置环境变量参考

| 变量 | 默认值 | 说明 |
|---|---|---|
| `CONTROL_PLANE_MODE` | `v1` | `v1` (直连引擎) 或 `v2` (通过 cli) |
| `CONTROL_PLANE_HUB_URL` | - | v1 模式: 引擎 Hub 完整地址，含动态端口 |
| `CONTROL_PLANE_HUB_MANAGER_URL` | - | v1 模式: 引擎 Hub-Manager 完整地址 |
| `CONTROL_PLANE_WS_URL` | - | v1 WebSocket 地址（可选，留空则从 /RuntimeData 发现） |
| `CONTROL_PLANE_BASE_URL` | `http://127.0.0.1:3013` | v2 模式: gaeactor-cli 地址 |
| `CONTROL_PLANE_IFFCODE` | - | IFF 阵营过滤 (v1 模式) |
| `CONTROL_PLANE_REQUEST_TIMEOUT_MS` | 5000 | 请求超时 |
| `CONTROL_PLANE_RECONNECT_DELAY_MS` | 1000 | 重连延迟 |
| `RUNTIME_AGENT_LLM_PROVIDER` | `mock` | LLM 提供者 |
| `RUNTIME_AGENT_LLM_BASE_URL` | `https://api.openai.com/v1` | LLM API 地址 |
| `RUNTIME_AGENT_LLM_API_KEY` | - | API 密钥 |
| `PORT` | 8096 | runtime-agent 端口 |

## WebSocket 数据格式（v1 模式）

### 0x0D — Agent 位置更新
- 消息头: 4字节魔数 `0xFCFDFEFF`
- 载荷: protobuf `msg_transentityhexidxpostdata_array`
- 回退解析: 原始 C 结构体 `GAEACTOR_ENTITY_POSITION`
- WS 端口: 由 `/RuntimeData` 端点动态获取

### 0x10 — 目标检测事件
- 载荷: protobuf `msg_transeventlistdatasimple_array`
- 回退解析: 原始 C 结构体 `GAEACTOR_DETECTION_EVENT`
- IFF 过滤: 按 `CONTROL_PLANE_IFFCODE` 过滤同阵营目标
