# Persistent Scenario Memory

- S04 共 41 个 Instagent：15 个蓝方平台、13 个红方岸防/地面实例、10 枚武器、3 个区域。
- `blue-lst-01` 挂载 `blue-aav-01..03`；`blue-lst-02` 挂载 `blue-aav-04..06`。
- 两艘登陆舰在 121.78E 等待线前保持，初始 `landing_gate_state=closed`。
- 蓝方火力为 2 ARM、4 PGM、2 NSM；红方有 2 枚岸舰导弹。
- `zone-beach` 保持 10 tick；`obj-alpha/bravo` 各保持 60 tick。
- 三个区域均有 `no_fire_zone=1`，占领状态由 `occupationAssessment` OODA 独立推进。
- 武器命中不等于区域占领，区域内友军不足或敌装甲出现会中断保持计数。
