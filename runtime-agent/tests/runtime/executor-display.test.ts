import { describe, expect, it } from "vitest";

import {
  normalizeExecutorDisplay,
  validateExecutorDisplay,
} from "../../src/runtime/executor-display.js";
import type { FastExecutor, FastExecutorInput, RuntimeActionBinding } from "../../src/runtime/fast-executor.js";

function createExecutor(input: {
  executorId: string;
  binding?: RuntimeActionBinding;
}): FastExecutor {
  return {
    executorId: input.executorId,
    handlesGoalTypes: ["*"],
    handlesTodoTypes: ["*"],
    runtimeBinding: input.binding,
    execute(ctx: FastExecutorInput) {
      return {
        proposals: [],
        reviewDecision: {
          tickId: ctx.tickId,
          approvedActions: [],
          approvedCommands: [],
          rejectedActions: [],
          notes: [],
        },
      };
    },
  };
}

describe("normalizeExecutorDisplay", () => {
  it("uses exact forest-fire labels for aircraft flight controls", () => {
    const display = normalizeExecutorDisplay({
      executor: createExecutor({
        executorId: "runtime-action:airtankery5deqing4198:setAircraftSpeedHeadingHeight",
        binding: {
          instanceId: "airtanker;y5;deqing 4198",
          instanceLabel: "airtanker;y5;deqing 4198",
          actionKey: "setAircraftSpeedHeadingHeight",
          actionKeyword: "setAircraftSpeedHeadingHeight",
          poiCmd: true,
          source: "AgentLoadedInfos.agentData.axns",
        },
      }),
      platform: {
        agentId: "airtanker;y5;deqing 4198",
        label: "airtanker;y5;deqing 4198",
        role: "firefighting_aircraft",
        position: { lon: 119.9379, lat: 30.7409, hgt: 200 },
      },
      domainProfile: "forest-fire",
    });

    expect(display.title).toBe("运-5灭火机 4198");
    expect(display.actionLabel).toBe("调整飞行速度/航向/高度");
    expect(display.capabilityCategory).toBe("飞行控制");
    expect(display.groupLabel).toBe("灭火飞机");
    expect(display.quality).toBe("exact");
    expect(display.missingFields).toEqual([]);
  });

  it("keeps maintenance actions complete but not user-facing", () => {
    const display = normalizeExecutorDisplay({
      executor: createExecutor({
        executorId: "runtime-action:firebomb01:Recycle",
        binding: {
          instanceId: "fire-bomb-01",
          instanceLabel: "fire-bomb-01",
          actionKey: "Recycle",
          actionKeyword: "Recycle",
          poiCmd: true,
        },
      }),
      platform: {
        agentId: "fire-bomb-01",
        label: "fire-bomb-01",
      },
      domainProfile: "forest-fire",
    });

    expect(display.title).toBe("灭火弹 01");
    expect(display.actionLabel).toBe("回收资源");
    expect(display.groupLabel).toBe("维护动作");
    expect(display.isUserFacing).toBe(false);
    expect(display.quality).toBe("exact");
  });

  it("uses exact labels for system executors", () => {
    const display = normalizeExecutorDisplay({
      executor: createExecutor({ executorId: "action-dispatcher" }),
    });

    expect(display.title).toBe("系统命令分发器");
    expect(display.subtitle).toBe("系统分发 · 系统命令分发器");
    expect(display.groupLabel).toBe("系统执行器");
    expect(display.quality).toBe("exact");

    const flightDisplay = normalizeExecutorDisplay({
      executor: createExecutor({ executorId: "flight-profile-executor" }),
    });
    expect(flightDisplay.title).toBe("飞行剖面执行器");
    expect(flightDisplay.groupLabel).toBe("系统执行器");
    expect(flightDisplay.quality).toBe("exact");
    expect(flightDisplay.missingFields).toEqual([]);
  });

  it("returns a complete fallback model for unknown executors", () => {
    const display = validateExecutorDisplay(
      normalizeExecutorDisplay({
        executor: createExecutor({ executorId: "plugin-executor:FooBar" }),
      }),
    );

    expect(display.title).toBe("未知执行器 FooBar");
    expect(display.subtitle).toBe("未分类动作 · plugin executor Foo Bar");
    expect(display.groupLabel).toBe("系统执行器");
    expect(display.statusLabel).toBe("可用");
    expect(display.quality).toBe("fallback");
    expect(display.missingFields).toEqual(
      expect.arrayContaining(["entityName", "actionLabel", "capabilityCategory"]),
    );
  });
});
