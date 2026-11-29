# S03 海上编队护航与反潜 LaViC 想定

本包包含 36 个 `Instagent`：13 个水面/水下/航空平台、20 枚挂载武器和 3 个航路门。

核心配置：

- 3 艘商船、2 艘驱逐舰、1 艘护卫舰组成护航编队。
- 2 架反潜无人直升机和 1 架海上巡逻机执行航空反潜。
- 红方部署 2 艘潜艇和 2 艘导弹艇。
- 蓝方 4 枚 ASROC/轻型鱼雷、4 枚舰空导弹；红方 8 枚反舰导弹、4 枚鱼雷。
- 水面舰艇使用 `iagnt_dynamics_ship_simple`，潜艇使用
  `iagnt_dynamics_submarine_simple`，水下航点高度为负值。
- 雷达使用微波属性；声呐使用机械声波属性 `sndwpty=32`。
- 吊放声呐实例包含 `sonar_requires_hover=1`，必须悬停后才将其观测视为有效证据。
- 所有作战平台均配置目标回波和按不同武器 ID 去重的毁伤 OODA。

```bash
node runtime-agent/examples/workspace-maritime-escort-asw/lavic-scenario/generate-scenario.mjs
node runtime-agent/examples/workspace-maritime-escort-asw/lavic-scenario/validation/validate-scenario.mjs
bash runtime-agent/examples/workspace-maritime-escort-asw/lavic-scenario/build-package.sh
```

导入文件：`maritime-escort-asw-lavic-scenario.zip`。
