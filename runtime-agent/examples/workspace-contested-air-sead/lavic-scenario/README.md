# S01 争夺制空与防空压制 LaViC 想定

本包实现 35 个 `Instagent` 的双向对抗：蓝方 1 个基地、1 架预警机、1 架电子战机、
2 架侦察 UAV、4 架攻击机及 12 枚挂载武器；红方包含 2 架截击机、警戒雷达、两套
防空雷达/发射单元、指挥所及 6 枚挂载武器。

核心验证点：

- 约 26.7 km 预警、25 km 电子干扰（不调整）、红方 20/11.7 km 雷达感知。
- 北/南双通道突防和红方 CAP。
- 双方空空弹、SAM、ARM、PGM 双向命中 OODA。
- 雷达 `radarOff/radarOn` 对感知媒体执行 PAUSE/RESUME。
- 所有飞行平台同样是可毁伤目标，命中由不同武器 ID 去重。

生成、校验和打包：

```bash
node runtime-agent/examples/workspace-contested-air-sead/lavic-scenario/generate-scenario.mjs
node runtime-agent/examples/workspace-contested-air-sead/lavic-scenario/validation/validate-scenario.mjs
bash runtime-agent/examples/workspace-contested-air-sead/lavic-scenario/build-package.sh
```

导入文件为 `contested-air-sead-lavic-scenario.zip`。当前复用仓库内已验证的飞机、UAV、
弹体和地面目标素材；实体的作战语义由实例 ID、变量、动力学、感知和动作目录确定。
