# -*- coding: utf-8 -*-
"""
动作映射模板
用于 actionSpace[].afterScript 配置（每行一段，配置为字符串数组）

引擎注入变量说明：
- action: 智能体输出的动作向量，通常为归一化后的 [-1, 1] 范围值
- current_state: 当前环境状态，包含所有智能体的状态信息
- agent_id: 当前智能体的唯一标识符

重要注意事项：
1. axnVars 不支持别名，脚本里的变量名必须与前端配置里 axnVars 的键名完全一致
2. 最终计算出的变量值会被引擎读取并应用到环境中
3. 建议对输出值进行合理的范围限制，避免异常值影响仿真
"""

# ---------- 示例 1：从当前状态取基准再叠加增量（axnVars 建议为 yaw, alt, speed）----------
# 1. 获取当前智能体的状态信息，如果不存在则使用空字典
st = current_state.get(agent_id, {})
# 2. 计算偏航角：当前偏航角 + 动作增量（动作值范围 [-1,1]，映射到 [-30,30] 度），并对 360 取模保证范围在 [0,360)
yaw = (st.get("yaw", 0) + action[0] * 30) % 360
# 3. 计算高度：当前高度 + 动作增量（映射到 [-500,500] 米），并限制在 500-7000 米范围内
alt = max(500, min(7000, st.get("altitude", 1000) + action[1] * 500))
# 4. 计算速度：当前速度（优先使用 true air speed，其次使用 speed）+ 动作增量（映射到 [-100,100] 节），并限制在 100-400 节范围内
speed = max(100, min(400, st.get("tas", st.get("speed", 200)) + action[2] * 100))

# ---------- 示例 2：按当前高度调整系数（可选，替换上面三行）----------
# 1. 获取当前智能体的状态信息
# st = current_state.get(agent_id, {})
# 2. 获取当前高度，默认值为 1000 米
# current_alt = st.get("altitude", 1000)
# 3. 根据当前高度调整高度增量系数：低高度时使用较小的调整系数
# if current_alt < 1000:
#     alt = st.get("altitude", 1000) + action[1] * 200
# else:
#     alt = st.get("altitude", 1000) + action[1] * 500
# 4. 计算偏航角（同示例 1）
# yaw = (st.get("yaw", 0) + action[0] * 30) % 360
# 5. 计算速度（同示例 1）
# speed = max(100, min(400, st.get("tas", 200) + action[2] * 100))

# ---------- 示例 3：绝对值映射（axnVars 可为 altitude, heading, speed）----------
# 直接将动作值映射为绝对值，而非基于当前状态的增量
# altitude = max(min(action[0] * 500, 1000), -1000)  # 动作值 [-1,1] 映射到高度 [-1000,1000] 米
# heading = action[1] * 180  # 动作值 [-1,1] 映射到航向角 [-180,180] 度
# speed = max(min(action[2] * 50, 100), -50)  # 动作值 [-1,1] 映射到速度 [-50,100] 节
