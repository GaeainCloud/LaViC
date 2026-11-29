import { describe, expect, it } from "vitest";

import { nextRuntimeTraceId } from "../../src/runtime/runtime-trace-id.js";

describe("runtime trace id", () => {
  it("keeps agent-loop trace ids unique within the same millisecond", () => {
    const nowMs = 1785919692194;
    const ids = Array.from({ length: 32 }, () => nextRuntimeTraceId("agent-loop", nowMs));

    expect(new Set(ids).size).toBe(ids.length);
    for (const id of ids) {
      expect(id).toMatch(/^agent-loop:1785919692194:[0-9a-z]+$/);
    }
  });
});
