import { describe, expect, it } from "vitest";

import {
  classifyRuntimeTargetRole,
  resolveObservedTargetIdentity,
} from "../../src/runtime/target-identity.js";

describe("observed target identity", () => {
  it.each([
    ["BLUE;PATRIOT_RADAR;EMITTER;SAM_LONG_RANGE", "scenario2_blue_an_mpq_65_radar", "fire_control_radar"],
    ["BLUE;PATRIOT_ECS;C2_NODE", "scenario2_blue_an_msq_104_ecs", "engagement_control"],
    ["BLUE;AAA;AIRFIELD_POINT_DEFENSE", "scenario2_blue_m167_vulcan", "short_range_air_defense"],
    ["BLUE;AIRFIELD_OBJECTIVE;STATIC_TARGET;MIRAGE2000", "scenario2_blue_airfield_target", "airfield_fixed_target"],
  ])("classifies %s as %s", (label, agentKeyword, role) => {
    expect(resolveObservedTargetIdentity({ label, agentKeyword, agentNameI18n: "目标" }))
      .toMatchObject({ identityStatus: "resolved", targetRole: role });
  });

  it("does not claim a resolved identity without instance metadata", () => {
    expect(resolveObservedTargetIdentity(undefined)).toEqual({
      identityStatus: "unknown",
      targetRole: "unknown",
      semanticTags: [],
    });
    expect(classifyRuntimeTargetRole({ targetType: "unclassified_vehicle" })).toBe("other");
  });
});
