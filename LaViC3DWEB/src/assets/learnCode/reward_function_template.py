# -*- coding: utf-8 -*-
# 用于 rewardFunction.script 或 rewardScript（字符串数组，每行一段，前导空格保留）
# 函数名必须为 custom_reward_function，签名 (agents, missiles, env_data, result_code, gamma)，返回 float
# 参数说明：
#   agents  : dict，键为飞机/实体 id，值为该实体的状态字典（longitude, latitude, altitude, speed/tas, yaw 等），不区分我方/敌方
#   missiles: dict，键为导弹 id，值为该导弹的状态字典（位置、速度、是否存活等），同样不区分“我方/敌方”，由你在函数内自行划分
#   env_data: dict，环境信息，如 sim_progress（仿真进度）、error_rate 等，可选包含 primary_agent_id（默认“我方”参考）
#   result_code: int，仿真结果码（0=正常 4=胜利 -1=失败 3=超时 5=异常 等），建议仅作为标识/日志，不直接参与 reward 计算
#   gamma  : float，折扣因子（0~1），可选用于你自己的回报折扣逻辑

def custom_reward_function(agents, missiles, env_data, result_code, gamma):
    if not agents:
        return 0.0
    # 示例：第一个 agent 为“我方”，其余为“敌方”（可改为按 primary_agent_id 或自定义规则来划分）
    ids = list(agents.keys())
    self_state = agents.get(ids[0], {})
    enemy_states = {k: v for k, v in agents.items() if k != ids[0]}
    reward = 0.0
    # 距离奖励：越近越高（约 111km/度，10000m 内归一化）
    if self_state and enemy_states:
        enemy = next(iter(enemy_states.values()))
        dist = ((self_state.get("longitude", 0) - enemy.get("longitude", 0)) ** 2
                + (self_state.get("latitude", 0) - enemy.get("latitude", 0)) ** 2) ** 0.5 * 111000
        reward += max(0, 10000 - dist) / 10000 * 0.5
    # 我方速度奖励（归一化到约 450 m/s）
    if self_state:
        reward += (self_state.get("speed", self_state.get("tas", 0)) / 450.0) * 0.3
    # 此模板中不使用 result_code，只作为标识传入；如需终局奖励/惩罚，可在此处自行按需添加
    # missiles 目前未使用，你可以根据导弹与目标/我方之间的距离、命中情况等，在此处加入与导弹相关的奖励项
    return reward
