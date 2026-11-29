# lavic-api-regression

`lavic-api-regression` 是一个独立的 API 回归测试项目，面向 LaViC 风格的网关服务，也可以用于其他结构相近的 Java/Spring 服务。

它的目标不是替代完整的测试平台，而是提供一套足够轻量、可脚本化、可复用的接口回归工具，重点解决下面几类问题：

- 从 Java Controller 或 OpenAPI 文档中快速发现接口
- 生成接口快照，便于做版本间差异比较
- 通过网关批量执行接口回归测试
- 通过配置和 `mockData` 为接口提供可控的测试输入
- 从真实环境回放请求并生成可复用的 `mockData` 模板
- 结合 skill 触发，让 Codex 可以直接调用这些能力

---

## 1. 项目定位

这个项目适合以下场景：

- 你已经有一个部署好的 LaViC 服务，希望快速做一轮接口回归
- 你在修改 Controller、网关路由或 OpenAPI 后，希望确认接口是否发生变化
- 你想把“接口发现 -> 差异比较 -> 回归执行 -> 生成 mockData”串成一个稳定流程
- 你希望让 AI/skill 能直接驱动这套流程，而不是每次手工拼命令

这个项目目前采用 CLI 方式运行，优先强调：

- 简单
- 可脚本化
- 易于接入 CI 或个人工作流

---

## 2. 当前能力

项目目前支持以下能力：

- `discover-java`
  - 从 Java Spring Controller 源码中发现接口
- `discover-openapi`
  - 从 OpenAPI/Swagger JSON 或 YAML 文档中发现接口
- `diff`
  - 对比两份接口快照，输出新增、变更、删除结果
- `run`
  - 通过网关执行接口回归测试
- `record`
  - 真实发起请求，记录请求/响应，并反向生成可复用的 `mockData`

---

## 3. 项目目录说明

当前项目的关键目录如下：

```text
lavic-api-regression/
├─ examples/
│  ├─ lavic-config.yaml
│  └─ mock-data.json
├─ skills/
│  ├─ lavic-api-regression/
│  ├─ lavic-api-discovery/
│  ├─ lavic-api-diff/
│  └─ lavic-api-runner/
├─ src/
│  └─ lavic_api_regression/
│     ├─ auth.py
│     ├─ cli.py
│     ├─ config.py
│     ├─ discovery.py
│     ├─ mock_data.py
│     ├─ runner.py
│     └─ snapshot.py
└─ README.md
```

各部分职责：

- `examples/`
  - 放示例配置和示例 `mockData`
- `skills/`
  - 放可触发的 skill 定义，供 Codex 或同类系统调用
- `src/lavic_api_regression/`
  - 核心代码

---

## 4. 安装方式

建议在项目根目录下执行：

```powershell
pip install -e .
```

这样安装后可以直接使用命令：

```powershell
lavic-api-regression
```

如果后续你修改了源码，`editable` 安装方式也更适合调试。

---

## 5. 配置文件说明

默认配置文件是：

- `examples/lavic-config.yaml`

这个文件主要负责：

- 网关地址
- 登录方式
- 默认请求头
- 服务前缀
- 跳过规则
- 默认参数值
- 默认 `mockData` 文件路径

### 5.1 基本字段

```yaml
base_url: "http://127.0.0.1:7980"
default_timeout_seconds: 20
verify_tls: false
mock_data_file: "./examples/mock-data.json"
```

说明：

- `base_url`
  - 目标网关地址
- `default_timeout_seconds`
  - 单个请求超时时间
- `verify_tls`
  - 是否校验证书
- `mock_data_file`
  - 默认使用的 `mockData` 文件

### 5.2 登录配置

```yaml
auth:
  enabled: true
  login_path: "/api/v1/lavic-user/login"
  method: "POST"
  content_type: "form"
  token_field_path: "data"
  token_header_name: "Authorization"
  token_prefix: "admin-Token="
```

说明：

- `enabled`
  - 是否启用登录
- `login_path`
  - 登录接口路径
- `content_type`
  - 登录请求体格式，当前支持表单为主
- `token_field_path`
  - 从登录响应中提取 token 的路径
- `token_header_name`
  - 后续请求附加 token 的请求头名
- `token_prefix`
  - token 前缀，例如 `Bearer ` 或 `admin-Token=`

### 5.3 环境变量覆盖

以下环境变量可以覆盖配置：

- `LAVIC_BASE_URL`
- `LAVIC_TEST_USERNAME`
- `LAVIC_TEST_PASSWORD`
- `LAVIC_TEST_TENANT`
- `LAVIC_TEST_USER_ID`

建议把账号密码类信息放在环境变量里，不要直接写死到仓库中。

---

## 6. 快速开始

推荐按下面顺序使用。

### 6.1 安装依赖

```powershell
pip install -e .
```

### 6.2 发现接口

如果你有 Java 源码：

```powershell
lavic-api-regression discover-java --source-dir D:\javaSoftware\04.idea\workspace\lavic_service_V2.0 --output .state\endpoints.json
```

如果你只有 OpenAPI 文件：

```powershell
lavic-api-regression discover-openapi --spec .\openapi.yaml --service core --output .state\endpoints.json
```

### 6.3 运行回归测试

```powershell
lavic-api-regression run --config .\examples\lavic-config.yaml --endpoints .state\endpoints.json --report .state\run-report.json --mock-data .\examples\mock-data.json
```

### 6.4 录制真实请求并生成 mockData

```powershell
lavic-api-regression record --config .\examples\lavic-config.yaml --endpoints .state\endpoints.json --record-output .state\record-report.json --mock-output .state\mock-data.generated.json --mock-data .\examples\mock-data.json
```

---

## 7. 命令说明

### 7.1 `discover-java`

作用：

- 扫描 Java Controller
- 提取接口路径、方法、参数信息
- 输出标准化快照

示例：

```powershell
lavic-api-regression discover-java --source-dir <源码目录> --output .state\endpoints.json
```

输出结果：

- `endpoints.json`

适用场景：

- 后端源码在手
- 希望从源码作为真值生成接口清单

### 7.2 `discover-openapi`

作用：

- 从 OpenAPI 文档中提取接口定义

示例：

```powershell
lavic-api-regression discover-openapi --spec .\openapi.yaml --service user --output .state\endpoints.json
```

适用场景：

- 没有源码
- 只有 swagger/openapi 文档

### 7.3 `diff`

作用：

- 对比两份快照
- 输出新增、变更、删除接口

示例：

```powershell
lavic-api-regression diff --old .state\endpoints-old.json --new .state\endpoints.json --output .state\endpoints-diff.json
```

输出结果：

- `endpoints-diff.json`

适用场景：

- 发布前后比对接口变化
- 分支合并后确认 API 是否漂移

### 7.4 `run`

作用：

- 通过网关批量执行回归请求
- 支持登录
- 支持默认值和 `mockData`

示例：

```powershell
lavic-api-regression run --config .\examples\lavic-config.yaml --endpoints .state\endpoints.json --report .state\run-report.json --mock-data .\examples\mock-data.json
```

输出结果：

- `run-report.json`

结果里包含：

- 总请求数
- 成功数
- 失败数
- 跳过数
- 每个接口的执行结果

### 7.5 `record`

作用：

- 按当前配置真实发起请求
- 保存请求/响应记录
- 生成一份新的 `mockData` 模板

示例：

```powershell
lavic-api-regression record --config .\examples\lavic-config.yaml --endpoints .state\endpoints.json --record-output .state\record-report.json --mock-output .state\mock-data.generated.json --mock-data .\examples\mock-data.json
```

输出结果：

- `record-report.json`
- `mock-data.generated.json`

适用场景：

- 你已经有一套可用环境
- 想根据真实结果快速生成后续测试输入模板

---

## 8. mockData 机制说明

这个项目现在已经支持独立 `mockData` 文件，不再只依赖“通用默认值”。

默认示例文件：

- `examples/mock-data.json`

### 8.1 结构

示例：

```json
{
  "global": {
    "headers": {
      "X-Request-Source": "lavic-api-regression"
    },
    "query": {
      "pageNum": 1,
      "pageSize": 10
    }
  },
  "endpoints": {
    "GET /findAllTenant": {
      "query": {
        "pageNum": 1,
        "pageSize": 20,
        "name": "demo"
      }
    }
  }
}
```

### 8.2 规则

`mockData` 分两层：

- `global`
  - 所有接口通用
- `endpoints`
  - 单个接口覆盖

单个接口支持以下匹配键：

- `METHOD /path`
- `/path`
- `methodName`

例如：

- `GET /findAllTenant`
- `/findAllTenant`
- `findAllTenant`

### 8.3 合并顺序

运行时大致按这个顺序合并：

1. 配置文件里的默认值
2. `mockData.global`
3. `mockData.endpoints[命中的接口]`

也就是说：

- 先有默认占位值
- 再有全局覆盖
- 最后由单接口覆盖兜底

### 8.4 适合放什么

适合放在 `mockData` 里的内容：

- 查询参数
- 路径参数
- 特定请求头
- 请求体

不建议直接长期保存的内容：

- 生产 token
- 敏感用户数据
- 未脱敏的真实返回结果

---

## 9. record 模式说明

`record` 模式是当前项目里很重要的一项能力。

它不是被动抓包，也不是中间人代理，而是：

- 由本工具自己按配置发起真实请求
- 记录每个接口发出的请求
- 记录返回状态和响应摘要
- 根据本次实际请求自动生成一份新的 `mockData` 模板

### 9.1 record 的价值

它适合用来：

- 从一个真实可用环境“采样”接口调用
- 快速生成后续可复用的测试数据模板
- 减少手工编写 `mockData` 的成本

### 9.2 record 的输出

`record-report.json` 中通常包含：

- 接口名
- HTTP 方法
- URL
- query 参数
- path 参数
- headers
- body
- 响应状态码
- 响应 JSON 或文本摘要

`mock-data.generated.json` 中通常包含：

- 每个接口此次使用的请求参数
- 对应的响应摘要字段，便于你回头参考和调整

### 9.3 推荐工作流

推荐这样用：

1. 先准备基础配置
2. 先用一份粗略 `mock-data.json` 跑 `record`
3. 让工具生成 `mock-data.generated.json`
4. 人工筛掉敏感信息和无效字段
5. 作为新的标准 `mockData` 使用

---

## 10. skill 说明

项目已经内置了多个 skill：

- `lavic-api-regression`
- `lavic-api-discovery`
- `lavic-api-diff`
- `lavic-api-runner`

对应目录：

- `skills/lavic-api-regression/`
- `skills/lavic-api-discovery/`
- `skills/lavic-api-diff/`
- `skills/lavic-api-runner/`

### 10.1 各 skill 的职责

`lavic-api-discovery`

- 负责接口发现
- 适合触发“扫描源码”或“扫描 openapi”

`lavic-api-diff`

- 负责快照对比
- 适合触发“对比两份 endpoints.json”

`lavic-api-runner`

- 负责执行回归测试
- 适合触发“跑回归”“用 mockData 执行”“record 一轮请求”

`lavic-api-regression`

- 负责整体流程
- 适合用户只说“帮我做接口回归”这种更宽泛场景

### 10.2 典型触发说法

例如：

- 用 `lavic-api-discovery` 扫描这个服务接口
- 用 `lavic-api-diff` 对比这两份接口快照
- 用 `lavic-api-runner` 跑一轮回归
- 用 `lavic-api-runner` 先 record 一轮，再生成 mockData

---

## 11. 典型工作流

### 工作流一：从源码生成接口清单并执行回归

1. 运行 `discover-java`
2. 得到 `.state/endpoints.json`
3. 准备 `lavic-config.yaml`
4. 准备 `mock-data.json`
5. 运行 `run`
6. 查看 `.state/run-report.json`

### 工作流二：对比两个版本的 API

1. 生成旧版本 `endpoints-old.json`
2. 生成新版本 `endpoints.json`
3. 运行 `diff`
4. 查看 `.state/endpoints-diff.json`

### 工作流三：从真实环境反向构造 mockData

1. 准备能访问的真实环境
2. 先写一份粗略配置
3. 运行 `record`
4. 得到 `record-report.json`
5. 得到 `mock-data.generated.json`
6. 手工清洗后作为新的标准测试数据

---

## 12. 常见问题

### 12.1 为什么有些接口被跳过了？

当前项目会跳过部分不适合普通 HTTP 回归的接口，例如：

- WebSocket
- SSE
- 命中了 `skip_keywords` 的路径

你可以在配置文件里调整跳过规则。

### 12.2 为什么登录失败？

通常检查以下几点：

- `base_url` 是否正确
- `login_path` 是否正确
- `content_type` 是否和真实接口一致
- `token_field_path` 是否能从返回中正确取到 token
- 环境变量中的用户名、密码、租户 ID 是否正确

### 12.3 为什么接口参数不对？

因为默认值只是通用占位值。更可靠的做法是：

1. 先写 `mock-data.json`
2. 或者先跑 `record`
3. 再根据 `mock-data.generated.json` 微调

### 12.4 是否可以直接用于别的项目？

可以，但前提是：

- 网关前缀规则可配置
- 登录方式可配置
- 接口输入可以通过 `mockData` 补齐

也就是说，这个工具目前是“偏 LaViC 风格的通用工具”，不是只绑定当前某个仓库。

---

## 13. 后续可继续扩展的方向

如果后续继续增强，这个项目比较值得补的能力有：

- 响应脱敏
- 自动生成更真实的 DTO 请求体
- HTML 报告
- pytest 集成
- CI 集成
- 针对失败接口的自动重试和分类诊断

---

## 14. 推荐使用建议

如果你是日常开发者，推荐最小流程：

1. `discover-java`
2. `run`
3. 看 `run-report.json`

如果你是做环境验证或实施联调，推荐流程：

1. `discover-openapi` 或使用已有快照
2. `record`
3. 清洗 `mock-data.generated.json`
4. 后续固定用 `run`

如果你是准备把这套能力交给 AI/skill 使用：

1. 优先触发 `lavic-api-discovery`
2. 然后按需求触发 `lavic-api-diff` 或 `lavic-api-runner`
3. 更宽泛的场景再走 `lavic-api-regression`
