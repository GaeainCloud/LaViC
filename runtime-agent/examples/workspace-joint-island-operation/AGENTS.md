# Runtime Rules

1. 登陆舰在 `landing_gate_state=closed` 时不得越过经度 121.78 的等待线。
2. 岸防雷达和至少一个岸舰导弹阵地被目标侧 OODA 判定失能后，才允许打开登陆门。
3. AAV 必须先由所属登陆舰执行合法 `deployChildVehicle`，再使用自身 `shiftVehicleRoute`。
4. 每辆 AAV 只能从其真实 `asmParentPath` 对应的登陆舰部署，禁止跨舰生成子实例关系。
5. `zone-beach` 需要至少两个指定蓝方实例、无敌装甲并连续保持 10 tick。
6. `obj-alpha`、`obj-bravo` 需要指定蓝方实例、无对应红方装甲并连续保持 60 tick。
7. 区域 `no_fire_zone=1` 时，任何终点落入区域的武器释放或改靶必须拒绝。
8. ARM/PGM/NSM 分配唯一；accepted 武器不可复用，发射和命中不能作为占领证据。
9. 红方毁伤和区域占领状态只能由 LaViC OODA 推进，runtime-agent 不得直接写变量。
10. 阶段回退是合法行为：出现岸舰威胁、红方装甲进入或友军不足时必须关闭门控或重置保持计数。
