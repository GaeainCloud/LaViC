# LaViC Service Map

## 模块与默认产物

| 模块 | Spring 名称 | 默认端口 | 打包产物 | 主配置 |
| --- | --- | --- | --- | --- |
| `lavic_gateway` | `gateway` | `7980` | `lavic_gateway/target/gateway.jar` | `lavic_gateway/src/main/resources/application.yml` |
| `lavic_user` | `user` | `7981` | `lavic_user/target/user.jar` | `lavic_user/src/main/resources/application.yml` |
| `lavic_core` | `core` | `7982` | `lavic_core/target/core.jar` | `lavic_core/src/main/resources/application.yml` |
| `lavic_gis` | `gis` | 未在网关默认启用 | `lavic_gis/target/gis.jar` | `lavic_gis/src/main/resources/application.yml` |
| `lavic_check` | `check` | 未在网关默认启用 | `lavic_check/target/check.jar` | `lavic_check/src/main/resources/application.yml` |

## 环境配置文件优先级

- `prd` -> `application-prd.yml` -> `application.yml`
- `uat` -> `application-uat.yml` -> `application.yml`
- `dev` 或未指定 -> `application.yml`

## 构建建议

按模块构建：

```powershell
mvn -pl <module> -am clean package -DskipTests
```

示例：

```powershell
mvn -pl lavic_core -am clean package -DskipTests
```

## 远端部署前必查

- 远端 Java 版本是否兼容模块编译目标
- 远端 jar 存放目录是否有写权限
- 远端服务是否由 `systemd`、自定义脚本或守护进程管理
- 远端配置文件路径与 profile 是否匹配
