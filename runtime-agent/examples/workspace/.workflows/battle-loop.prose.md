# 1Hz Battle Loop

input recordSig: "sr_231402972089597952"

agent blue_air_1:
  ref: .agents/blue-air-defense-1.md

agent blue_air_2:
  ref: .agents/blue-air-defense-2.md

agent strike_coord:
  ref: .agents/blue-strike-coordinator.md

agent global_reviewer:
  ref: .agents/global-reviewer.md

loop every: 1s
  snapshot = task: control-plane
    action: get_snapshot
    input:
      recordSig: "{recordSig}"

  parallel:
    p1 = session: blue_air_1
      prompt: "基于 snapshot 生成局部 proposal"
      context: { snapshot }

    p2 = session: blue_air_2
      prompt: "基于 snapshot 生成局部 proposal"
      context: { snapshot }

  coordinated = session: strike_coord
    prompt: "基于 snapshot 和 p1/p2 生成 coordinated plan"
    context: { snapshot, p1, p2 }

  reviewed = session: global_reviewer
    prompt: "审查 coordinated，输出 approved/rejected"
    context: { snapshot, coordinated }

  dispatch:
    from: reviewed.approved_actions
