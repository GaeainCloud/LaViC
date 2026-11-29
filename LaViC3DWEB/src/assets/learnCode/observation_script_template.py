# -*- coding: utf-8 -*-
"""
观测脚本模板
用于 observationSpace[].script 配置（字符串或字符串数组）

功能说明：
1. 基于 proto.vars 中配置的原始变量，计算出强化学习智能体所需的观测特征
2. 赋值左侧变量名按首次出现顺序作为状态维度
3. 引擎会对计算结果进行归一化后拼入观测向量

使用限制：
- 只能使用 proto.vars 中配置的 varName（如 PARAM_longitude, PARAM_amsl, PARAM_speed, PARAM_yaw）
- 变量名必须以 PARAM_ 前缀开头
- 计算结果会被引擎自动归一化，无需手动归一化到 [-1, 1] 范围
"""

# 参考点（可改为想定基准经纬度）
# REF_LON, REF_LAT = 116.0, 39.0  # 示例参考点：北京附近

# ---------- 示例 1：水平距离 + 速度高度比（需已选 PARAM_longitude, PARAM_latitude, PARAM_speed, PARAM_amsl）----------
# 1. 计算水平距离：
#    - 使用欧几里得距离公式计算当前位置与参考点（116.0, 39.0）的距离
#    - 乘以 111000 将经纬度差转换为米（1度约等于 111000 米）
dist_h = ((PARAM_longitude - 116.0) ** 2 + (PARAM_latitude - 39.0) ** 2) ** 0.5 * 111000  # 米
# 2. 计算速度高度比：
#    - 速度除以高度（使用 max 函数避免除以零）
#    - 乘以 1000 放大数值，使特征更明显
speed_alt_ratio = PARAM_speed / max(PARAM_amsl, 1.0) * 1000

# ---------- 示例 2：能量 + 航向弧度（需已选 PARAM_speed, PARAM_amsl, PARAM_yaw）----------
# 1. 计算能量：
#    - 动能（速度的一半）与势能（高度的 0.01 倍）之和
#    - 用于评估飞行器的能量状态
# energy = PARAM_speed * 0.5 + PARAM_amsl * 0.01
# 2. 计算航向弧度：
#    - 将航向角（度）转换为弧度
#    - 使航向信息在数学上更便于处理（如三角函数计算）
# heading_rad = PARAM_yaw * 3.14159265 / 180.0

# ---------- 示例 3：单维归一化（需已选 PARAM_amsl）----------
# 将高度归一化到 [0, 1] 范围（假设最大高度为 8000 米）
# 注意：引擎会自动对所有特征进行归一化，此示例仅展示手动归一化方法
# alt_norm = PARAM_amsl / 8000.0
