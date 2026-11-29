import { describe, expect, it } from "vitest";

import { mergeLiveRuntimeState } from "../../src/runtime/snapshot.js";

describe("runtime snapshot live platform state", () => {
  const loadedPlatform = {
    agentId: "aircraft-1",
    id: "aircraft-1",
    agentName: "AWACS 1",
    iffcode: "blue",
    status: "loaded",
    position: { lon: 121.65, lat: 29.92, hgt: 8500 },
    azimuth: 0,
    speed: 0,
    ncycles: 1,
  };

  it("overlays complete engine runtime state without losing loaded metadata", () => {
    const [platform] = mergeLiveRuntimeState([loadedPlatform], {
      agents: [{
        agentId: "aircraft-1",
        position: { lon: 121.6693, lat: 29.9273, alt: 8510, ref: 1 },
        attitude: { roll: 12, pitch: 3, yaw: 87 },
        speed: 180,
        ncycles: 2,
        status: "running",
      }],
    });

    expect(platform).toMatchObject({
      agentId: "aircraft-1",
      agentName: "AWACS 1",
      iffcode: "blue",
      status: "running",
      stateSource: "engine_runtime",
      position: { lon: 121.6693, lat: 29.9273, hgt: 8510, ref: 1 },
      attitude: { roll: 12, pitch: 3, yaw: 87 },
      azimuth: 87,
      speed: 180,
      ncycles: 2,
    });
  });

  it("marks loaded initial state when the runtime endpoint is unavailable", () => {
    expect(mergeLiveRuntimeState([loadedPlatform], null)[0]).toMatchObject({
      position: { lon: 121.65, lat: 29.92, hgt: 8500 },
      speed: 0,
      status: "loaded",
      stateSource: "loaded_initial",
    });
  });

  it("ignores partial runtime positions instead of mixing live and initial coordinates", () => {
    expect(mergeLiveRuntimeState([loadedPlatform], {
      agents: [{
        agentId: "aircraft-1",
        position: { lon: 122.1, lat: 30.1 },
        speed: 220,
        status: "running",
      }],
    })[0]).toMatchObject({
      position: { lon: 121.65, lat: 29.92, hgt: 8500 },
      speed: 0,
      status: "loaded",
      stateSource: "loaded_initial",
    });
  });
});
