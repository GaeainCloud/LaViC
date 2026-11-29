import http from "node:http";
import { readFile } from "node:fs/promises";

import { afterEach, describe, expect, it } from "vitest";
import protobuf from "protobufjs";
import { WebSocketServer, type WebSocket } from "ws";

import { LegacyV1ControlPlane } from "../../src/control-plane/legacy-v1.js";
import type { RuntimeEvent } from "../../src/schemas/runtime.js";

describe("LegacyV1ControlPlane", () => {
  const closers: Array<() => Promise<void> | void> = [];

  afterEach(async () => {
    await Promise.allSettled(closers.splice(0).reverse().map((close) => close()));
  });

  it("overlays platform speed and heading with live WS position updates", async () => {
    const positionFrame = await buildPositionFrame({
      agentId: "agent-1",
      lon: 120.5,
      lat: 30.5,
      hgt: 1,
      heading: 112,
      speed: 321,
    });

    let resolveWsMessage: () => void;
    const wsMessage = new Promise<void>((resolve) => {
      resolveWsMessage = resolve;
    });
    const wss = new WebSocketServer({ noServer: true });
    closers.push(
      () =>
        new Promise<void>((resolve) => {
          for (const client of wss.clients) {
            client.terminate();
          }
          wss.close(() => resolve());
        }),
    );

    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.url === "/AgentRuntimeState") {
        response.end(
          JSON.stringify({
            agents: [
              {
                agentId: "agent-1",
                agentLabel: "Red Fighter",
                iffcode: "red",
                speed: 120,
                attitude: { yaw: 45 },
                position: { lon: 1, lat: 2, alt: 3 },
                status: "active",
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/getRunningSpeed") {
        response.end(JSON.stringify({ speed: 1, ctrltype: "" }));
        return;
      }
      if (request.url === "/getGroupStatus") {
        response.end(JSON.stringify({ status: "ready" }));
        return;
      }
      if (request.method === "POST" && request.url === "/EventsPageQuery") {
        response.end(JSON.stringify({ timelines: [] }));
        return;
      }
      response.statusCode = 404;
      response.end(JSON.stringify({ error: "not found" }));
    });

    server.on("upgrade", (request, socket, head) => {
      if (request.url !== "/ws") {
        socket.destroy();
        return;
      }
      wss.handleUpgrade(request, socket, head, (ws) => {
        ws.send(positionFrame, () => resolveWsMessage());
      });
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    closers.push(
      () =>
        new Promise<void>((resolve, reject) => {
          server.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const baseUrl = `http://127.0.0.1:${address.port}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_ws_speed",
      requestTimeoutMs: 1000,
      wsUrl: `ws://127.0.0.1:${address.port}/ws`,
    });
    const subscription = gateway.subscribeEvents({
      recordSig: "sr_ws_speed",
      onEvent: () => undefined,
    });
    closers.push(() => subscription.close());

    await Promise.race([
      wsMessage,
      new Promise((_, reject) => setTimeout(() => reject(new Error("timed out waiting for WS position")), 2000)),
    ]);

    const snapshot = await gateway.getSnapshot({ recordSig: "sr_ws_speed" });
    const platform = snapshot.platforms.find((entry) => entry.agentId === "agent-1");

    expect(platform?.speed).toBe(321);
    expect(platform?.heading).toBe(112);
    expect((platform?.position as { lon?: number } | undefined)?.lon).toBeCloseTo(120.5, 5);
    expect((platform?.position as { lat?: number } | undefined)?.lat).toBeCloseTo(30.5, 5);
  });

  it("keeps empty AbsoluteTimeOutEvent records out of business recentEvents", async () => {
    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.url === "/AgentRuntimeState") {
        response.end(
          JSON.stringify({
            agents: [
              {
                agentId: "agent-1",
                agentLabel: "Fire Observer",
                iffcode: "blue",
                speed: 0,
                attitude: { yaw: 0 },
                position: { lon: 119.95, lat: 30.75, alt: 0 },
                status: "active",
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/getRunningSpeed") {
        response.end(JSON.stringify({ speed: 1, ctrltype: "" }));
        return;
      }
      if (request.url === "/getGroupStatus") {
        response.end(JSON.stringify({ status: "ready" }));
        return;
      }
      if (request.method === "POST" && request.url === "/EventsPageQuery") {
        response.end(
          JSON.stringify({
            timelines: [
              {
                timeEvents: [
                  {
                    baseEventType: "AbsoluteTimeOutEvent",
                    timeEventId: "evt-timeout",
                    timeEventName: "Task Auto",
                    timeEventStart: "1000",
                    timeEventEnd: "2000",
                    timeEventDependencies: [],
                    timeEventPayloads: [],
                    axnsTimeOut: [],
                  },
                  {
                    baseEventType: "fire_source_detected",
                    timeEventId: "evt-fire",
                    timeEventName: "fire-source-001",
                    timeEventStart: "1001",
                    timeEventEnd: "2001",
                    timeEventPayloads: [{ fireSourceId: "fire-source-001" }],
                  },
                ],
              },
            ],
          }),
        );
        return;
      }
      response.statusCode = 404;
      response.end(JSON.stringify({ error: "not found" }));
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    closers.push(
      () =>
        new Promise<void>((resolve, reject) => {
          server.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const baseUrl = `http://127.0.0.1:${addressPort(server)}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_events",
      requestTimeoutMs: 1000,
    });

    const snapshot = await gateway.getSnapshot({ recordSig: "sr_events" });

    expect(snapshot.recentEvents.map((event) => event.type)).toEqual([
      "fire_source_detected",
    ]);
  });

  it("falls back to RuntimeData without patternSig when discovering the WS URL", async () => {
    const positionFrame = await buildPositionFrame({
      agentId: "agent-2",
      lon: 121.5,
      lat: 31.5,
      hgt: 2,
      heading: 88,
      speed: 456,
    });

    let resolveWsMessage: () => void;
    const wsMessage = new Promise<void>((resolve) => {
      resolveWsMessage = resolve;
    });
    const wss = new WebSocketServer({ noServer: true });
    closers.push(
      () =>
        new Promise<void>((resolve) => {
          wss.close(() => resolve());
        }),
    );

    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.url === "/AgentLoadedInfos") {
        response.end(JSON.stringify({ doeConfigSig: "default" }));
        return;
      }
      if (request.url === "/RuntimeData" && request.method === "POST") {
        let body = "";
        request.on("data", (chunk) => {
          body += chunk.toString();
        });
        request.on("end", () => {
          const parsed = body ? (JSON.parse(body) as Record<string, unknown>) : {};
          response.end(JSON.stringify(parsed.patternSig ? {} : { websocketUrl: `ws://127.0.0.1:${addressPort(server)}/ws` }));
        });
        return;
      }
      if (request.url === "/AgentRuntimeState") {
        response.end(
          JSON.stringify({
            agents: [
              {
                agentId: "agent-2",
                agentLabel: "Red Fighter",
                iffcode: "red",
                speed: 120,
                attitude: { yaw: 45 },
                position: { lon: 1, lat: 2, alt: 3 },
                status: "active",
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/getRunningSpeed") {
        response.end(JSON.stringify({ speed: 1, ctrltype: "" }));
        return;
      }
      if (request.url === "/getGroupStatus") {
        response.end(JSON.stringify({ status: "ready" }));
        return;
      }
      if (request.method === "POST" && request.url === "/EventsPageQuery") {
        response.end(JSON.stringify({ timelines: [] }));
        return;
      }
      response.statusCode = 404;
      response.end(JSON.stringify({ error: "not found" }));
    });

    server.on("upgrade", (request, socket, head) => {
      if (request.url !== "/ws") {
        socket.destroy();
        return;
      }
      wss.handleUpgrade(request, socket, head, (ws) => {
        ws.send(positionFrame, () => resolveWsMessage());
      });
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    closers.push(
      () =>
        new Promise<void>((resolve, reject) => {
          server.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const baseUrl = `http://127.0.0.1:${addressPort(server)}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_ws_discovery",
      requestTimeoutMs: 1000,
    });
    const subscription = gateway.subscribeEvents({
      recordSig: "sr_ws_discovery",
      onEvent: () => undefined,
    });
    closers.push(() => subscription.close());

    await Promise.race([
      wsMessage,
      new Promise((_, reject) => setTimeout(() => reject(new Error("timed out waiting for discovered WS position")), 2000)),
    ]);

    const snapshot = await gateway.getSnapshot({ recordSig: "sr_ws_discovery" });
    const platform = snapshot.platforms.find((entry) => entry.agentId === "agent-2");

    expect(platform?.speed).toBe(456);
    expect(platform?.heading).toBe(88);
  });

  it.each([false, true])("uses truth fallback only in legacy mode; strictObservations=%s", async (strictObservations) => {
    const eventFrame = await buildDetectionEventFrame({
      sensorId: "232728568816693254",
      entityId: "232728568816693261",
      eventType: 1,
      sensorLon: 121.1,
      sensorLat: 22.1,
      entityLon: 0.0000321,
      entityLat: 0,
      distance: 50000,
    });

    let resolveWsMessage: () => void;
    const wsMessage = new Promise<void>((resolve) => {
      resolveWsMessage = resolve;
    });
    const runtimeEvents: RuntimeEvent[] = [];
    let resolveRuntimeEvent!: () => void;
    const runtimeEvent = new Promise<void>((resolve) => {
      resolveRuntimeEvent = resolve;
    });

    const wss = new WebSocketServer({ noServer: true });
    closers.push(
      () =>
        new Promise<void>((resolve) => {
          wss.close(() => resolve());
        }),
    );

    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.url === "/AgentRuntimeState") {
        response.end(
          JSON.stringify({
            agents: [
              {
                agentId: "232728568816693254",
                agentLabel: "SWE",
                iffcode: "red",
                speed: 300,
                attitude: { yaw: 110 },
                position: { lon: 121.0, lat: 22.0, alt: 0 },
                status: "active",
              },
              {
                agentId: "232728568816693261",
                agentLabel: "UCF",
                iffcode: "blue",
                speed: 250,
                attitude: { yaw: 30 },
                position: { lon: 120.88, lat: 23.66, alt: 1000 },
                status: "active",
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/getRunningSpeed") {
        response.end(JSON.stringify({ speed: 1, ctrltype: "" }));
        return;
      }
      if (request.url === "/getGroupStatus") {
        response.end(JSON.stringify({ status: "ready" }));
        return;
      }
      if (request.method === "POST" && request.url === "/EventsPageQuery") {
        response.end(JSON.stringify({ timelines: [] }));
        return;
      }
      response.statusCode = 404;
      response.end(JSON.stringify({ error: "not found" }));
    });

    server.on("upgrade", (request, socket, head) => {
      if (request.url !== "/ws") {
        socket.destroy();
        return;
      }
      const shouldSendPreSubscriptionFrame = wss.clients.size === 0;
      wss.handleUpgrade(request, socket, head, (ws) => {
        if (shouldSendPreSubscriptionFrame) {
          ws.send(eventFrame, () => resolveWsMessage());
        }
      });
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    closers.push(
      () =>
        new Promise<void>((resolve, reject) => {
          server.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const baseUrl = `http://127.0.0.1:${addressPort(server)}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_ws_target_location",
      strictObservations,
      requestTimeoutMs: 1000,
      wsUrl: `ws://127.0.0.1:${addressPort(server)}/ws`,
    });
    const subscription = gateway.subscribeEvents({
      recordSig: "sr_ws_target_location",
      onEvent: (event) => {
        runtimeEvents.push(event);
        if (event.type === "target_detected") {
          resolveRuntimeEvent();
        }
      },
    });
    closers.push(() => subscription.close());

    await Promise.race([
      Promise.all([wsMessage, runtimeEvent]),
      new Promise((_, reject) => setTimeout(() => reject(new Error("timed out waiting for WS event")), 2000)),
    ]);

    const snapshot = await gateway.getSnapshot({ recordSig: "sr_ws_target_location" });
    const target = snapshot.targets.find((entry) => entry.targetId === "232728568816693261");

    expect(snapshot.recordSig).toBe("sr_ws_target_location");
    expect(target?.identityStatus).toBeUndefined();
    expect(target?.targetRole).toBeUndefined();
    expect(runtimeEvents[0]?.payload.identityStatus).toBeUndefined();
    if (strictObservations) {
      expect(target).toBeDefined();
      expect(target?.location).toBeUndefined();
      expect(target?.position).toBeUndefined();
      await expect(gateway.getSnapshot({ recordSig: "sr_other_record" })).rejects.toThrow("BATTLE_SCOPE_MISMATCH");
      return;
    }
    expect(target?.location).toEqual({ lon: 120.88, lat: 23.66, hgt: 1000 });
    expect(target?.entityLocation).toEqual({ lon: 120.88, lat: 23.66, hgt: 1000 });
    expect(target?.detectionLocation).toEqual({ lon: 120.88, lat: 23.66, hgt: 1000 });
    expect(target?.sensorLocation).toEqual({ lon: 121.1, lat: 22.1, hgt: 0 });
    expect(runtimeEvents).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          type: "target_detected",
          recordSig: "sr_ws_target_location",
          payload: expect.objectContaining({
            oodaStage: "observe",
            eventTypeName: "ADD",
            targetId: "232728568816693261",
            sensorId: "232728568816693254",
            location: undefined,
          }),
        }),
      ]),
    );
    expect(snapshot.recentEvents).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          type: "target_detected",
          recordSig: "sr_ws_target_location",
          oodaStage: "observe",
          targetId: "232728568816693261",
        }),
      ]),
    );

    const otherSnapshot = await gateway.getSnapshot({ recordSig: "sr_other_record" });
    expect(otherSnapshot.recentEvents).toEqual([]);
    expect(otherSnapshot.targets).toEqual([]);
  });

  it("ignores WS target events received before a record subscription", async () => {
    const eventFrame = await buildDetectionEventFrame({
      sensorId: "sensor-red-01",
      entityId: "target-blue-01",
      eventType: 1,
      sensorLon: 121.1,
      sensorLat: 22.1,
      entityLon: 121.2,
      entityLat: 22.2,
      distance: 50000,
    });

    let resolveWsMessage!: () => void;
    const wsMessage = new Promise<void>((resolve) => {
      resolveWsMessage = resolve;
    });

    const wss = new WebSocketServer({ noServer: true });
    closers.push(
      () =>
        new Promise<void>((resolve) => {
          for (const client of wss.clients) {
            client.terminate();
          }
          wss.close(() => resolve());
        }),
    );

    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.url === "/AgentRuntimeState") {
        response.end(
          JSON.stringify({
            agents: [
              {
                agentId: "sensor-red-01",
                agentLabel: "SWE",
                iffcode: "red",
                speed: 300,
                attitude: { yaw: 110 },
                position: { lon: 121.0, lat: 22.0, alt: 0 },
                status: "active",
              },
              {
                agentId: "target-blue-01",
                agentLabel: "UCF",
                iffcode: "blue",
                speed: 250,
                attitude: { yaw: 30 },
                position: { lon: 120.88, lat: 23.66, alt: 1000 },
                status: "active",
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/getRunningSpeed") {
        response.end(JSON.stringify({ speed: 1, ctrltype: "" }));
        return;
      }
      if (request.url === "/getGroupStatus") {
        response.end(JSON.stringify({ status: "ready" }));
        return;
      }
      if (request.method === "POST" && request.url === "/EventsPageQuery") {
        response.end(JSON.stringify({ timelines: [] }));
        return;
      }
      response.statusCode = 404;
      response.end(JSON.stringify({ error: "not found" }));
    });

    server.on("upgrade", (request, socket, head) => {
      if (request.url !== "/ws") {
        socket.destroy();
        return;
      }
      const shouldSendPreSubscriptionFrame = wss.clients.size === 0;
      wss.handleUpgrade(request, socket, head, (ws) => {
        if (shouldSendPreSubscriptionFrame) {
          ws.send(eventFrame, () => resolveWsMessage());
        }
      });
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    closers.push(
      () =>
        new Promise<void>((resolve, reject) => {
          server.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const baseUrl = `http://127.0.0.1:${addressPort(server)}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "v1-startup",
      requestTimeoutMs: 1000,
      wsUrl: `ws://127.0.0.1:${addressPort(server)}/ws`,
    });
    closers.push(() => gateway.close());

    await Promise.race([
      wsMessage,
      new Promise((_, reject) => setTimeout(() => reject(new Error("timed out waiting for pre-subscription WS event")), 2000)),
    ]);
    await new Promise((resolve) => setTimeout(resolve, 25));

    const subscription = gateway.subscribeEvents({
      recordSig: "sr_clean_start",
      onEvent: () => undefined,
    });
    closers.push(() => subscription.close());

    const snapshot = await gateway.getSnapshot({ recordSig: "sr_clean_start" });

    expect(snapshot.recentEvents).toEqual([]);
    expect(snapshot.targets).toEqual([]);
  });

  it.each([
    { strictObservations: false, frameFormat: "protobuf" },
    { strictObservations: true, frameFormat: "protobuf" },
    { strictObservations: false, frameFormat: "packed-raw" },
  ])("refreshes and identifies detected targets; strict=$strictObservations format=$frameFormat", async ({ strictObservations, frameFormat }) => {
    const firstSensorId = "234267188224286748";
    const secondSensorId = "234267188224286749";
    const targetId = "234267188224286844";
    const buildEventFrame = frameFormat === "packed-raw"
      ? buildPackedDetectionEventFrame
      : buildDetectionEventFrame;
    const firstEventFrame = await buildEventFrame({
      sensorId: firstSensorId,
      entityId: targetId,
      sensorLon: 121.1,
      sensorLat: 22.1,
      entityLon: 121.2,
      entityLat: 22.2,
      distance: 50000,
    });
    const secondEventFrame = await buildEventFrame({
      sensorId: secondSensorId,
      entityId: targetId,
      sensorLon: 121.15,
      sensorLat: 22.15,
      entityLon: 121.3,
      entityLat: 22.35,
      distance: 42000,
    });

    let resolveWsMessages: () => void;
    const wsMessages = new Promise<void>((resolve) => {
      resolveWsMessages = resolve;
    });

    const wss = new WebSocketServer({ noServer: true });
    closers.push(
      () =>
        new Promise<void>((resolve) => {
          wss.close(() => resolve());
        }),
    );

    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.url === "/AgentRuntimeState") {
        response.end(
          JSON.stringify({
            agents: [
              {
                agentId: firstSensorId,
                agentLabel: "SWE",
                iffcode: "red",
                speed: 300,
                attitude: { yaw: 110 },
                position: { lon: 121.0, lat: 22.0, alt: 0 },
                status: "active",
              },
              {
                agentId: secondSensorId,
                agentLabel: "SWE-2",
                iffcode: "red",
                speed: 310,
                attitude: { yaw: 120 },
                position: { lon: 121.05, lat: 22.05, alt: 0 },
                status: "active",
              },
              {
                agentId: targetId,
                agentLabel: "UCF",
                iffcode: "blue",
                speed: 250,
                attitude: { yaw: 30 },
                position: { lon: 120.88, lat: 23.66, alt: 1000 },
                status: "active",
                ewSuppressed: true,
                radarScanState: "sleep",
                suppressionSourceAgentId: firstSensorId,
                effectState: "scan_inactive",
                effectSourceAgentId: firstSensorId,
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/getRunningSpeed") {
        response.end(JSON.stringify({ speed: 1, ctrltype: "" }));
        return;
      }
      if (request.url === "/getGroupStatus") {
        response.end(JSON.stringify({ status: "ready" }));
        return;
      }
      if (request.method === "POST" && request.url === "/EventsPageQuery") {
        response.end(JSON.stringify({ timelines: [] }));
        return;
      }
      response.statusCode = 404;
      response.end(JSON.stringify({ error: "not found" }));
    });

    server.on("upgrade", (request, socket, head) => {
      if (request.url !== "/ws") {
        socket.destroy();
        return;
      }
      wss.handleUpgrade(request, socket, head, (ws) => {
        ws.send(firstEventFrame, () => {
          ws.send(secondEventFrame, () => resolveWsMessages());
        });
      });
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    closers.push(
      () =>
        new Promise<void>((resolve, reject) => {
          server.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const baseUrl = `http://127.0.0.1:${addressPort(server)}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_ws_target_refresh",
      requestTimeoutMs: 1000,
      wsUrl: `ws://127.0.0.1:${addressPort(server)}/ws`,
      strictObservations,
    });
    const subscription = gateway.subscribeEvents({
      recordSig: "sr_ws_target_refresh",
      onEvent: () => undefined,
    });
    closers.push(() => subscription.close());

    await Promise.race([
      wsMessages,
      new Promise((_, reject) => setTimeout(() => reject(new Error("timed out waiting for WS events")), 2000)),
    ]);

    const snapshot = await gateway.getSnapshot({ recordSig: "sr_ws_target_refresh" });
    const target = snapshot.targets.find((entry) => entry.targetId === targetId
      && (!strictObservations || entry.detectedBy === secondSensorId));

    expect(snapshot.targets.filter((entry) => entry.targetId === targetId))
      .toHaveLength(strictObservations ? 2 : 1);
    expect(target?.detectedBy).toBe(secondSensorId);
    expect(target?.location).toEqual({ lon: 121.3, lat: 22.35, hgt: 0 });
    expect(target?.distance).toBe(42000);
    expect(target).toMatchObject({
      identityStatus: "resolved",
      identitySource: "observed_instance_metadata",
      targetRole: "other",
      discoveryStatus: "stable",
      ewSuppressed: true,
      radarScanState: "sleep",
      effectState: "scan_inactive",
      effectSourceAgentId: firstSensorId,
    });
    const updateEvent = snapshot.recentEvents.find((entry) => entry.type === "target_updated");
    expect(updateEvent).toMatchObject({
      identityStatus: "resolved",
      targetRole: "other",
      discoveryStatus: "stable",
    });
  });

  it("turns an engine-reported physical hit into a durable observer-scoped target effect", async () => {
    const sensorId = "234267188224286748";
    const weaponId = "234267188224286775";
    const targetId = "234267188224286757";
    const updateFrame = await buildDetectionEventFrame({
      sensorId,
      entityId: targetId,
      eventType: 3,
      sensorLon: 120.1,
      sensorLat: 24.1,
      entityLon: 120.929125,
      entityLat: 24.820175,
      distance: 101000,
    });
    const removeFrame = await buildDetectionEventFrame({
      sensorId,
      entityId: targetId,
      eventType: 2,
      sensorLon: 120.1,
      sensorLat: 24.1,
      entityLon: 120.929125,
      entityLat: 24.820175,
      distance: 101000,
    });
    let destroyed = false;
    let wsClient: WebSocket | undefined;
    let resolveUpdate: () => void;
    const updateReceived = new Promise<void>((resolve) => { resolveUpdate = resolve; });
    const wss = new WebSocketServer({ noServer: true });
    closers.push(() => new Promise<void>((resolve) => {
      for (const client of wss.clients) client.terminate();
      wss.close(() => resolve());
    }));
    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.url === "/AgentRuntimeState") {
        response.end(JSON.stringify({ agents: [
          {
            agentId: sensorId, agentLabel: "RED;AWACS", iffcode: "red", status: "running",
            speed: 0, attitude: { yaw: 0 }, position: { lon: 120.1, lat: 24.1, alt: 1000 },
          },
          {
            agentId: targetId, agentLabel: "BLUE;PATRIOT_RADAR;EMITTER;SAM_LONG_RANGE",
            agentKeyword: "scenario2_blue_an_mpq_65_radar", iffcode: "blue",
            status: destroyed ? "removed" : "running", speed: 0,
            attitude: { yaw: 255 }, position: { lon: 120.929125, lat: 24.820175, alt: 25 },
            entityRevision: destroyed ? "revision-destroyed" : "revision-running",
            effectState: destroyed ? "destroyed" : null,
            effectReason: destroyed ? "physical_hit" : null,
            effectSourceAgentId: destroyed ? weaponId : null,
          },
        ] }));
        return;
      }
      if (request.url === "/getRunningSpeed") return void response.end(JSON.stringify({ speed: 1 }));
      if (request.url === "/getGroupStatus") return void response.end(JSON.stringify({ status: "ready" }));
      if (request.method === "POST" && request.url === "/EventsPageQuery") {
        return void response.end(JSON.stringify({ timelines: [] }));
      }
      response.statusCode = 404;
      response.end(JSON.stringify({ error: "not found" }));
    });
    server.on("upgrade", (request, socket, head) => {
      if (request.url !== "/ws") return socket.destroy();
      wss.handleUpgrade(request, socket, head, (ws) => {
        wsClient = ws;
        ws.send(updateFrame, () => resolveUpdate());
      });
    });
    await new Promise<void>((resolve) => server.listen(0, "127.0.0.1", resolve));
    closers.push(() => new Promise<void>((resolve, reject) => server.close((error) => error ? reject(error) : resolve())));

    const baseUrl = `http://127.0.0.1:${addressPort(server)}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_terminal_effect",
      requestTimeoutMs: 1000,
      wsUrl: `ws://127.0.0.1:${addressPort(server)}/ws`,
      strictObservations: true,
    });
    const events: RuntimeEvent[] = [];
    const subscription = gateway.subscribeEvents({
      recordSig: "sr_terminal_effect",
      onEvent: (event) => events.push(event),
    });
    closers.push(() => subscription.close());
    await Promise.race([
      updateReceived,
      new Promise((_, reject) => setTimeout(() => reject(new Error("timed out waiting for UPDATE")), 2000)),
    ]);
    await gateway.getSnapshot({ recordSig: "sr_terminal_effect" });
    await new Promise<void>((resolve, reject) => wsClient!.send(removeFrame, (error) => error ? reject(error) : resolve()));
    await new Promise((resolve) => setTimeout(resolve, 25));
    destroyed = true;

    const snapshot = await gateway.getSnapshot({ recordSig: "sr_terminal_effect" });
    const effectEvent = events.find((event) => event.type === "target_destroyed");
    expect(effectEvent?.payload).toMatchObject({
      sourceAgentId: sensorId,
      targetId,
      effectState: "destroyed",
      effectReason: "physical_hit",
      effectSourceAgentId: weaponId,
      status: "removed",
    });
    expect(snapshot.targets).toContainEqual(expect.objectContaining({
      sourceAgentId: sensorId,
      targetId,
      discoveryStatus: "terminal",
      effectState: "destroyed",
      effectSourceAgentId: weaponId,
      location: { lon: 120.929125, lat: 24.820175, hgt: 0 },
    }));
    expect(snapshot.recentEvents).toContainEqual(expect.objectContaining({
      type: "target_destroyed",
      targetId,
      effectState: "destroyed",
    }));

    const recoveredGateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_terminal_effect",
      requestTimeoutMs: 1000,
      strictObservations: true,
    });
    const recovered = await recoveredGateway.getSnapshot({ recordSig: "sr_terminal_effect" });
    expect(recovered.targets).toContainEqual(expect.objectContaining({
      sourceAgentId: weaponId,
      targetId,
      targetRole: "fire_control_radar",
      discoveryStatus: "terminal",
      effectState: "destroyed",
      effectSourceAgentId: weaponId,
      engineStatus: "removed",
    }));
  });

  it("projects mounted ammunition observations onto the root platform lifecycle", async () => {
    const sensorId = "234267188224286748";
    const parentId = "234267188224286802";
    const childIds = [
      "234267188224286779",
      "234267188224286797",
      "234267188224286831",
      "234267188224286834",
    ];
    const frames = await Promise.all(childIds.map((entityId, index) => buildDetectionEventFrame({
      sensorId,
      entityId,
      eventType: 3,
      sensorLon: 120.1,
      sensorLat: 24.1,
      entityLon: 120.942 + index * 0.000001,
      entityLat: 24.804 + index * 0.000001,
      distance: 95000,
    })));
    const removeFrames = await Promise.all(childIds.map((entityId) => buildDetectionEventFrame({
      sensorId,
      entityId,
      eventType: 2,
      sensorLon: 120.1,
      sensorLat: 24.1,
      entityLon: 120.942,
      entityLat: 24.804,
      distance: 95000,
    })));
    let destroyed = false;
    let wsClient: WebSocket | undefined;
    let resolveConnected!: () => void;
    const connected = new Promise<void>((resolve) => { resolveConnected = resolve; });
    const wss = new WebSocketServer({ noServer: true });
    closers.push(() => new Promise<void>((resolve) => {
      for (const client of wss.clients) client.terminate();
      wss.close(() => resolve());
    }));
    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.url === "/AgentLoadedInstances") {
        response.end(JSON.stringify({ patternAgents: [
          {
            agentId: parentId,
            agentKey: "AGENTKEY_JIELING",
            agentLabel: "BLUE;SAM_SHORT_RANGE;JIELING;AIRFIELD_SOUTH;AMMO_4",
            iffcode: "blue",
            asmParentPath: "",
          },
          ...childIds.map((agentId) => ({
            agentId,
            agentKey: "AGENTKEY_TC1",
            agentLabel: "BLUE;SAM_SHORT_RANGE;TC1;READY",
            iffcode: "blue",
            asmParentPath: `${parentId}/${agentId}`,
          })),
        ] }));
        return;
      }
      if (request.url === "/AgentLoadedInfos") return void response.end(JSON.stringify({ loadedagents: [] }));
      if (request.url === "/AgentRuntimeState") {
        response.end(JSON.stringify({ agents: [
          {
            agentId: sensorId, agentLabel: "RED;AWACS", iffcode: "red", status: "running",
            speed: 0, attitude: { yaw: 0 }, position: { lon: 120.1, lat: 24.1, alt: 1000 },
          },
          {
            agentId: parentId, agentLabel: "BLUE;SAM_SHORT_RANGE;JIELING;AIRFIELD_SOUTH;AMMO_4",
            iffcode: "blue", status: destroyed ? "removed" : "running", speed: 0,
            attitude: { yaw: 0 }, position: { lon: 120.942, lat: 24.804, alt: 35 },
            entityRevision: destroyed ? "jieling-destroyed" : "jieling-running",
            effectState: destroyed ? "destroyed" : null,
            effectReason: destroyed ? "physical_hit" : null,
          },
          ...childIds.map((agentId) => ({
            agentId, agentLabel: "BLUE;SAM_SHORT_RANGE;TC1;READY", iffcode: "blue",
            status: "running", speed: 0, attitude: { yaw: 0 },
            position: { lon: 120.942, lat: 24.804, alt: 36 },
          })),
        ] }));
        return;
      }
      if (request.url === "/getRunningSpeed") return void response.end(JSON.stringify({ speed: 1 }));
      if (request.url === "/getGroupStatus") return void response.end(JSON.stringify({ status: "ready" }));
      if (request.method === "POST" && request.url === "/EventsPageQuery") {
        return void response.end(JSON.stringify({ timelines: [] }));
      }
      response.statusCode = 404;
      response.end(JSON.stringify({ error: "not found" }));
    });
    server.on("upgrade", (request, socket, head) => {
      if (request.url !== "/ws") return socket.destroy();
      wss.handleUpgrade(request, socket, head, (ws) => {
        wsClient = ws;
        resolveConnected();
      });
    });
    await new Promise<void>((resolve) => server.listen(0, "127.0.0.1", resolve));
    closers.push(() => new Promise<void>((resolve, reject) => server.close((error) => error ? reject(error) : resolve())));

    const baseUrl = `http://127.0.0.1:${addressPort(server)}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_assembly_target",
      requestTimeoutMs: 1000,
      wsUrl: `ws://127.0.0.1:${addressPort(server)}/ws`,
      strictObservations: true,
    });
    await gateway.getSnapshot({ recordSig: "sr_assembly_target" });
    const subscription = gateway.subscribeEvents({ recordSig: "sr_assembly_target", onEvent: () => undefined });
    closers.push(() => subscription.close());
    await Promise.race([
      connected,
      new Promise((_, reject) => setTimeout(() => reject(new Error("timed out waiting for WS connection")), 2000)),
    ]);
    for (const frame of frames) {
      await new Promise<void>((resolve, reject) => wsClient!.send(frame, (error) => error ? reject(error) : resolve()));
    }
    await new Promise((resolve) => setTimeout(resolve, 25));

    const running = await gateway.getSnapshot({ recordSig: "sr_assembly_target" });
    expect(running.targets.filter((target) => target.targetId === parentId)).toHaveLength(1);
    expect(running.targets.some((target) => childIds.includes(String(target.targetId)))).toBe(false);
    expect(running.targets[0]).toMatchObject({
      targetId: parentId,
      targetRole: "short_range_air_defense",
      discoveryStatus: "stable",
      engineStatus: "running",
    });
    expect((running.targets[0]?.location as { lon: number }).lon).toBeCloseTo(120.942003, 6);
    expect((running.targets[0]?.location as { lat: number }).lat).toBeCloseTo(24.804003, 6);
    expect(running.targets[0]?.targetAliases).toEqual(expect.arrayContaining(childIds));
    expect(running.recentEvents).toEqual(expect.arrayContaining([
      expect.objectContaining({
        type: "target_updated",
        targetId: parentId,
        observedEntityId: expect.stringMatching(/^234267188224286/),
      }),
    ]));

    await new Promise<void>((resolve, reject) => wsClient!.send(removeFrames[0], (error) => error ? reject(error) : resolve()));
    await new Promise((resolve) => setTimeout(resolve, 10));
    const partiallyRemoved = await gateway.getSnapshot({ recordSig: "sr_assembly_target" });
    expect(partiallyRemoved.targets.filter((target) => target.targetId === parentId)).toHaveLength(1);
    expect(partiallyRemoved.recentEvents.some((event) => event.type === "target_removed")).toBe(false);

    for (const frame of removeFrames.slice(1)) {
      await new Promise<void>((resolve, reject) => wsClient!.send(frame, (error) => error ? reject(error) : resolve()));
    }
    await new Promise((resolve) => setTimeout(resolve, 10));
    const fullyRemoved = await gateway.getSnapshot({ recordSig: "sr_assembly_target" });
    expect(fullyRemoved.targets).toEqual([]);
    expect(fullyRemoved.recentEvents).toEqual(expect.arrayContaining([
      expect.objectContaining({ type: "target_removed", targetId: parentId }),
    ]));

    destroyed = true;
    const terminal = await gateway.getSnapshot({ recordSig: "sr_assembly_target" });
    expect(terminal.targets.filter((target) => target.targetId === parentId)).toHaveLength(1);
    expect(terminal.targets[0]).toMatchObject({
      targetId: parentId,
      discoveryStatus: "terminal",
      engineStatus: "removed",
      effectState: "destroyed",
    });
    expect(terminal.recentEvents).toEqual(expect.arrayContaining([
      expect.objectContaining({ type: "target_destroyed", targetId: parentId }),
    ]));
  });

  it("keeps non-fire WS echoes out of forest-fire world events and targets", async () => {
    const nonFireFrame = await buildDetectionEventFrame({
      sensorId: "uav-observer-01",
      entityId: "airtanker-01",
      eventType: 3,
      sensorLon: 119.94,
      sensorLat: 30.74,
      entityLon: 119.95,
      entityLat: 30.75,
      distance: 200,
    });
    const fireFrame = await buildDetectionEventFrame({
      sensorId: "uav-observer-01",
      entityId: "fire-entity-001",
      eventType: 1,
      sensorLon: 119.94,
      sensorLat: 30.74,
      entityLon: 119.9526,
      entityLat: 30.7524,
      distance: 380,
    });

    let resolveWsConnected!: () => void;
    const wsConnected = new Promise<void>((resolve) => {
      resolveWsConnected = resolve;
    });
    let resolveRuntimeEvent!: () => void;
    const runtimeEvent = new Promise<void>((resolve) => {
      resolveRuntimeEvent = resolve;
    });
    const runtimeEvents: RuntimeEvent[] = [];
    let connectedClient: { send(data: Buffer, cb?: (error?: Error) => void): void } | undefined;

    const agents = [
      {
        agentId: "uav-observer-01",
        agentLabel: "uav;dji;deqing;observer",
        entitySignature: "uav-observer-01",
        iffcode: "blue",
        speed: 20,
        attitude: { yaw: 0 },
        position: { lon: 119.94, lat: 30.74, alt: 500 },
        status: "active",
      },
      {
        agentId: "airtanker-01",
        agentLabel: "airtanker;y5;deqing",
        entitySignature: "airtanker-01",
        iffcode: "blue",
        speed: 60,
        attitude: { yaw: 0 },
        position: { lon: 119.95, lat: 30.75, alt: 300 },
        status: "active",
      },
      {
        agentId: "fire-entity-001",
        agentLabel: "fire-source;deqing",
        agentKeyword: "fire_source_001",
        entitySignature: "fire-source-001",
        iffcode: "red",
        speed: 0,
        attitude: { yaw: 0 },
        position: { lon: 119.9526, lat: 30.7524, alt: 200 },
        status: "active",
      },
    ];

    const wss = new WebSocketServer({ noServer: true });
    closers.push(
      () =>
        new Promise<void>((resolve) => {
          for (const client of wss.clients) {
            client.terminate();
          }
          wss.close(() => resolve());
        }),
    );

    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.url === "/AgentLoadedInstances") {
        response.end(JSON.stringify({ patternAgents: agents }));
        return;
      }
      if (request.url === "/AgentLoadedInfos") {
        response.end(JSON.stringify({ doeConfigSig: "sr_forest_fire_example", loadedagents: [] }));
        return;
      }
      if (request.url === "/AgentRuntimeState") {
        response.end(JSON.stringify({ agents }));
        return;
      }
      if (request.url === "/getRunningSpeed") {
        response.end(JSON.stringify({ speed: 1, ctrltype: "" }));
        return;
      }
      if (request.url === "/getGroupStatus") {
        response.end(JSON.stringify({ status: "ready" }));
        return;
      }
      if (request.method === "POST" && request.url === "/EventsPageQuery") {
        response.end(JSON.stringify({ timelines: [] }));
        return;
      }
      response.statusCode = 404;
      response.end(JSON.stringify({ error: "not found" }));
    });

    server.on("upgrade", (request, socket, head) => {
      if (request.url !== "/ws") {
        socket.destroy();
        return;
      }
      wss.handleUpgrade(request, socket, head, (ws) => {
        connectedClient = ws;
        resolveWsConnected();
      });
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    closers.push(
      () =>
        new Promise<void>((resolve, reject) => {
          server.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const baseUrl = `http://127.0.0.1:${addressPort(server)}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_forest_fire_example",
      requestTimeoutMs: 1000,
      wsUrl: `ws://127.0.0.1:${addressPort(server)}/ws`,
    });
    closers.push(() => gateway.close());
    gateway.configureDomainProfile({
      recordSig: "sr_forest_fire_example",
      domainProfile: "forest-fire",
    });
    await gateway.getSnapshot({ recordSig: "sr_forest_fire_example" });

    await Promise.race([
      wsConnected,
      new Promise((_, reject) => setTimeout(() => reject(new Error("timed out waiting for WS connection")), 2000)),
    ]);
    if (!connectedClient) throw new Error("expected WS client");
    await new Promise<void>((resolve, reject) => {
      connectedClient?.send(nonFireFrame, (error?: Error) => {
        if (error) {
          reject(error);
          return;
        }
        connectedClient?.send(fireFrame, (innerError?: Error) => {
          if (innerError) reject(innerError);
          else resolve();
        });
      });
    });
    await new Promise((resolve) => setTimeout(resolve, 25));

    const liveSnapshot = await gateway.getSnapshot({ recordSig: "sr_forest_fire_example" });

    expect(liveSnapshot.targets.map((entry) => entry.targetId)).toEqual(["fire-entity-001"]);
    expect(liveSnapshot.recentEvents.map((event) => event.targetId)).toEqual(["fire-entity-001"]);

    const subscription = gateway.subscribeEvents({
      recordSig: "sr_forest_fire_example",
      onEvent: (event) => {
        runtimeEvents.push(event);
        if (event.payload.targetId === "fire-entity-001") {
          resolveRuntimeEvent();
        }
      },
    });
    closers.push(() => subscription.close());

    await new Promise<void>((resolve, reject) => {
      connectedClient?.send(fireFrame, (error?: Error) => {
        if (error) reject(error);
        else resolve();
      });
    });
    await Promise.race([
      runtimeEvent,
      new Promise((_, reject) => setTimeout(() => reject(new Error("timed out waiting for fire-source WS event")), 2000)),
    ]);

    expect(runtimeEvents).toHaveLength(1);
    expect(runtimeEvents[0]).toMatchObject({
      type: "target_detected",
      recordSig: "sr_forest_fire_example",
      payload: expect.objectContaining({
        targetId: "fire-entity-001",
        fireSourceId: "fire-source-001",
      }),
    });
  });

  it("exposes runtime actions from loaded instance dynamics", async () => {
    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.url === "/AgentLoadedInstances") {
        response.end(
          JSON.stringify({
            patternAgents: [
              {
                agentId: "missile-1",
                agentLabel: "UYK",
                iffcode: "red",
                missionableDynamics: [
                  {
                    axnKeyword: "wTWpSCUl",
                    axnSig: "mission-strike-1",
                    axnName: "Strike target",
                    inputVar: {
                      targetId: "string",
                      Location: "lon,lat,hgt",
                    },
                  },
                ],
              },
              {
                agentId: "fighter-1",
                agentLabel: "SWE",
                iffcode: "red",
                navigatableDynamics: [
                  {
                    axnKeyword: "Heading",
                    axnSig: "nav-heading-1",
                    axnName: "Set heading",
                    inputVar: { heading: "number" },
                  },
                ],
              },
              {
                agentId: "label-only-1",
                agentLabel: "UYK",
                iffcode: "red",
              },
              {
                agentId: "loaded-info-action-1",
                agentLabel: "UYK",
                iffcode: "red",
                missionableDynamics: null,
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/AgentLoadedInfos") {
        response.end(
          JSON.stringify({
            loadedagents: [
              {
                agentId: "loaded-info-action-1",
                patternData: {
                  agentId: "loaded-info-action-1",
                  agentLabel: "UYK",
                  iffcode: "red",
                },
                agentData: {
                  agentKey: "AGENTKEY_loaded_info_action",
                  axns: [
                    {
                      scriptId: "action-loaded-info-strike",
                      axnKeyword: "wTWpSCUl",
                      axnName: "Loaded info strike",
                      vardefs: [{ varKeyword: "Location", varType: "Location" }],
                      actionTypeOODA: "Launch",
                    },
                  ],
                },
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/AgentRuntimeState") {
        response.end(
          JSON.stringify({
            agents: [
              {
                agentId: "missile-1",
                speed: 0,
                attitude: { yaw: 0 },
                position: { lon: 1, lat: 2, alt: 3 },
                status: "active",
              },
              {
                agentId: "fighter-1",
                speed: 120,
                attitude: { yaw: 45 },
                position: { lon: 4, lat: 5, alt: 6 },
                status: "active",
              },
              {
                agentId: "label-only-1",
                speed: 0,
                attitude: { yaw: 0 },
                position: { lon: 7, lat: 8, alt: 9 },
                status: "active",
              },
              {
                agentId: "loaded-info-action-1",
                speed: 0,
                attitude: { yaw: 0 },
                position: { lon: 9, lat: 10, alt: 11 },
                status: "active",
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/getRunningSpeed") {
        response.end(JSON.stringify({ speed: 1, ctrltype: "" }));
        return;
      }
      if (request.url === "/getGroupStatus") {
        response.end(JSON.stringify({ status: "ready" }));
        return;
      }
      if (request.method === "POST" && request.url === "/EventsPageQuery") {
        response.end(JSON.stringify({ timelines: [] }));
        return;
      }
      response.statusCode = 404;
      response.end(JSON.stringify({ error: "not found" }));
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    closers.push(
      () =>
        new Promise<void>((resolve, reject) => {
          server.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const baseUrl = `http://127.0.0.1:${addressPort(server)}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_actions",
      requestTimeoutMs: 1000,
    });
    closers.push(() => gateway.close());

    const snapshot = await gateway.getSnapshot({ recordSig: "sr_actions" });
    const missile = snapshot.platforms.find((entry) => entry.agentId === "missile-1");
    const fighter = snapshot.platforms.find((entry) => entry.agentId === "fighter-1");
    const labelOnly = snapshot.platforms.find((entry) => entry.agentId === "label-only-1");
    const loadedInfoAction = snapshot.platforms.find((entry) => entry.agentId === "loaded-info-action-1");

    expect(missile?.capabilities).toContain("wTWpSCUl");
    expect(missile?.runtimeActions).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          keyword: "wTWpSCUl",
          actionKey: "missionable:mission-strike-1:wTWpSCUl",
          dynamicKind: "missionable",
          source: "missionableDynamics",
          poiCmd: true,
        }),
      ]),
    );
    expect(fighter?.runtimeActions).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          keyword: "Heading",
          actionKey: "navigatable:nav-heading-1:Heading",
          dynamicKind: "navigatable",
          source: "navigatableDynamics",
        }),
      ]),
    );
    expect(labelOnly?.capabilities).toEqual([]);
    expect(labelOnly?.runtimeActions).toEqual([]);
    expect(loadedInfoAction?.runtimeActions).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          keyword: "wTWpSCUl",
          actionKey: "agent-action:action-loaded-info-strike:wTWpSCUl",
          dynamicKind: "agent-action",
          source: "AgentLoadedInfos.agentData.axns",
          poiCmd: false,
          dispatchKind: "agent_command",
          paramsSchema: expect.objectContaining({
            vardefs: [{ varKeyword: "Location", varType: "Location" }],
          }),
        }),
      ]),
    );
  });

  it("maps loaded field-media metadata into platform sensing domains", async () => {
    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.url === "/AgentLoadedInstances") {
        response.end(
          JSON.stringify({
            patternAgents: [
              {
                agentId: "airtanker-01",
                agentKey: "AGENTKEY_airtanker_01",
                agentLabel: "灭火飞机 01",
                iffcode: "red",
                fldmds: [
                  {
                    fldmdName: "肉眼感知",
                    fldmdkey: "field_air_visual_01",
                    passive: true,
                    sensorFusionUnit: "sensorfusionunit_simple_target_id_fusion",
                    smds: [
                      {
                        fldid: "field_air_visual_01",
                        modsig: "visual-air-01",
                        radius: 500,
                        emgwpty: 64,
                        frqusage: 8,
                        sensorCorePlugin: "sensorcluster_direct",
                      },
                    ],
                  },
                ],
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/AgentLoadedInfos") {
        response.end(JSON.stringify({ loadedagents: [] }));
        return;
      }
      if (request.url === "/AgentRuntimeState") {
        response.end(
          JSON.stringify({
            agents: [
              {
                agentId: "airtanker-01",
                speed: 80,
                attitude: { yaw: 15 },
                position: { lon: 119.9, lat: 30.5, alt: 900 },
                status: "active",
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/getRunningSpeed") {
        response.end(JSON.stringify({ speed: 1, ctrltype: "" }));
        return;
      }
      if (request.url === "/getGroupStatus") {
        response.end(JSON.stringify({ status: "ready" }));
        return;
      }
      if (request.method === "POST" && request.url === "/EventsPageQuery") {
        response.end(JSON.stringify({ timelines: [] }));
        return;
      }
      response.statusCode = 404;
      response.end(JSON.stringify({ error: "not found" }));
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    closers.push(
      () =>
        new Promise<void>((resolve, reject) => {
          server.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const baseUrl = `http://127.0.0.1:${addressPort(server)}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_sensing_domains",
      requestTimeoutMs: 1000,
    });
    closers.push(() => gateway.close());

    const snapshot = await gateway.getSnapshot({ recordSig: "sr_sensing_domains" });
    const platform = snapshot.platforms.find((entry) => entry.agentId === "airtanker-01");
    const domains = platform?.sensingDomains as Array<Record<string, unknown>> | undefined;

    expect(platform?.sensingInfoCount).toBe(1);
    expect(platform?.sensingRangeMeters).toBe(500);
    expect(domains?.[0]).toMatchObject({
      id: "visual-air-01",
      fieldKey: "field_air_visual_01",
      modsig: "visual-air-01",
      label: "肉眼感知",
      type: "visual",
      rangeMeters: 500,
      radius: 500,
      emwType: "visible_light",
      emgwpty: 64,
      usage: "detection",
      frqusage: 8,
      sensorCorePlugin: "sensorcluster_direct",
      sensorFusionUnit: "sensorfusionunit_simple_target_id_fusion",
      passive: true,
    });
  });

  it("retries v1 loaded action metadata when the first metadata fetch is unavailable", async () => {
    let loadedInfoRequests = 0;
    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.url === "/AgentLoadedInstances") {
        response.end(JSON.stringify({ patternAgents: [] }));
        return;
      }
      if (request.url === "/AgentLoadedInfos") {
        loadedInfoRequests += 1;
        if (loadedInfoRequests === 1) {
          response.statusCode = 503;
          response.end(JSON.stringify({ error: "starting" }));
          return;
        }
        response.end(
          JSON.stringify({
            loadedagents: [
              {
                agentId: "missile-retry-1",
                patternData: {
                  agentId: "missile-retry-1",
                  agentLabel: "UYK",
                  iffcode: "red",
                },
                agentData: {
                  axns: [
                    {
                      scriptId: "action-retry-strike",
                      axnKeyword: "wTWpSCUl",
                      axnName: "Retry strike",
                    },
                  ],
                },
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/AgentRuntimeState") {
        response.end(
          JSON.stringify({
            agents: [
              {
                agentId: "missile-retry-1",
                speed: 0,
                attitude: { yaw: 0 },
                position: { lon: 1, lat: 2, alt: 3 },
                status: "active",
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/getRunningSpeed") {
        response.end(JSON.stringify({ speed: 1, ctrltype: "" }));
        return;
      }
      if (request.url === "/getGroupStatus") {
        response.end(JSON.stringify({ status: "ready" }));
        return;
      }
      if (request.method === "POST" && request.url === "/EventsPageQuery") {
        response.end(JSON.stringify({ timelines: [] }));
        return;
      }
      response.statusCode = 404;
      response.end(JSON.stringify({ error: "not found" }));
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    closers.push(
      () =>
        new Promise<void>((resolve, reject) => {
          server.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const baseUrl = `http://127.0.0.1:${addressPort(server)}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_actions_retry",
      requestTimeoutMs: 1000,
    });
    closers.push(() => gateway.close());

    const first = await gateway.getSnapshot({ recordSig: "sr_actions_retry" });
    expect(first.platforms[0]?.runtimeActions).toEqual([]);

    const second = await gateway.getSnapshot({ recordSig: "sr_actions_retry" });
    expect(loadedInfoRequests).toBe(2);
    expect(second.platforms[0]?.runtimeActions).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          keyword: "wTWpSCUl",
          actionKey: "agent-action:action-retry-strike:wTWpSCUl",
        }),
      ]),
    );
  });

  it("dispatches parameterized actions through PoiCmd and keeps command ack context", async () => {
    const requests: Array<{ url: string; body: Record<string, unknown> }> = [];
    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.method === "POST" && request.url === "/PoiCmd") {
        let body = "";
        request.on("data", (chunk) => {
          body += chunk.toString();
        });
        request.on("end", () => {
          requests.push({ url: request.url ?? "", body: JSON.parse(body) as Record<string, unknown> });
          response.end(JSON.stringify({ axnStatus: "ok" }));
        });
        return;
      }
      if (request.method === "POST" && request.url === "/AgentAction") {
        let body = "";
        request.on("data", (chunk) => {
          body += chunk.toString();
        });
        request.on("end", () => {
          requests.push({ url: request.url ?? "", body: JSON.parse(body) as Record<string, unknown> });
          response.end(JSON.stringify({ axnStatus: "ok" }));
        });
        return;
      }
      if (request.url === "/AgentLoadedInstances") {
        response.end(JSON.stringify({ patternAgents: [{ agentId: "agent-1" }] }));
        return;
      }
      if (request.url === "/AgentLoadedInfos") {
        response.end(
          JSON.stringify({
            loadedagents: [
              {
                agentId: "agent-1",
                agentData: {
                  axns: [
                    {
                      axnKeyword: "NewHeading",
                      axnSig: "new-heading-location",
                      vardefs: [{ varKeyword: "params", varType: "Location" }],
                    },
                  ],
                },
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/AgentRuntimeState") {
        response.end(
          JSON.stringify({
            agents: [
              {
                agentId: "agent-1",
                agentLabel: "Red Fighter",
                iffcode: "red",
                speed: 120,
                attitude: { yaw: 45 },
                position: { lon: 1, lat: 2, alt: 3 },
                status: "active",
              },
            ],
          }),
        );
        return;
      }
      if (request.url === "/getRunningSpeed") {
        response.end(JSON.stringify({ speed: 1, ctrltype: "" }));
        return;
      }
      if (request.url === "/getGroupStatus") {
        response.end(JSON.stringify({ status: "ready" }));
        return;
      }
      if (request.method === "POST" && request.url === "/EventsPageQuery") {
        response.end(JSON.stringify({ timelines: [] }));
        return;
      }
      response.statusCode = 404;
      response.end(JSON.stringify({ error: "not found" }));
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    closers.push(
      () =>
        new Promise<void>((resolve, reject) => {
          server.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const baseUrl = `http://127.0.0.1:${addressPort(server)}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_dispatch",
      requestTimeoutMs: 1000,
    });

    const dispatch = await gateway.dispatchBatch({
      recordSig: "sr_dispatch",
      tickId: 7,
      commands: [
        {
          commandId: "cmd_heading",
          actor: {
            actorId: "agent",
            actorType: "agent",
            roles: ["pilot"],
            scopes: ["world.write"],
            sourceAdapter: "runtime-agent",
          },
          name: "world.entity.command.action",
          version: "v1",
          execution: { dryRun: false, priority: "high" },
          payload: {
            agent_id: "agent-1",
            action: "Heading",
            params: { heading: 110 },
          },
        },
        {
          commandId: "cmd_height",
          actor: {
            actorId: "agent",
            actorType: "agent",
            roles: ["pilot"],
            scopes: ["world.write"],
            sourceAdapter: "runtime-agent",
          },
          name: "world.entity.command.action",
          version: "v1",
          execution: { dryRun: false, priority: "high" },
          payload: {
            agent_id: "agent-1",
            action: "Height",
            params: { height: 3000 },
          },
        },
        {
          commandId: "cmd_new_heading",
          actor: {
            actorId: "agent",
            actorType: "agent",
            roles: ["pilot"],
            scopes: ["world.write"],
            sourceAdapter: "runtime-agent",
          },
          name: "world.entity.command.action",
          version: "v1",
          execution: { dryRun: false, priority: "high" },
          payload: {
            agent_id: "agent-1",
            action: "NewHeading",
            targetId: "fire-source-002",
            params: {
              targetId: "fire-source-002",
              params: { lon: 119.875, lat: 30.6928, hgt: 200 },
            },
          },
        },
        {
          commandId: "cmd_new_heading_array",
          actor: {
            actorId: "agent",
            actorType: "agent",
            roles: ["pilot"],
            scopes: ["world.write"],
            sourceAdapter: "runtime-agent",
          },
          name: "world.entity.command.action",
          version: "v1",
          execution: { dryRun: false, priority: "high" },
          payload: {
            agent_id: "agent-1",
            action: "NewHeading",
            targetId: "fire-source-003",
            params: {
              params: ["119.901", "30.701", "250", "0", "0"],
            },
          },
        },
        {
          commandId: "cmd_strike",
          actor: {
            actorId: "agent",
            actorType: "agent",
            roles: ["pilot"],
            scopes: ["world.write"],
            sourceAdapter: "runtime-agent",
          },
          name: "world.entity.command.action",
          version: "v1",
          execution: { dryRun: false, priority: "high" },
          payload: {
            agent_id: "agent-1",
            action: "wTWpSCUl",
            params: {
              targetId: "target-1",
              LaunchWpk: "route0",
              Location: ["120.2053778", "23.4921863"],
            },
          },
        },
      ],
    });

    expect(dispatch.results[0]).toMatchObject({
      commandId: "cmd_heading",
      status: "accepted",
      handledBy: "v1-hub-poi",
    });
    expect(requests).toEqual([
      {
        url: "/PoiCmd",
        body: {
          recordSig: "sr_dispatch",
          patternId: "test",
          agentId: "agent-1",
          parameters: [
            {
              axnKeyword: "Heading",
              axnVars: ['{"heading":110}'],
            },
          ],
        },
      },
      {
        url: "/PoiCmd",
        body: {
          recordSig: "sr_dispatch",
          patternId: "test",
          agentId: "agent-1",
          parameters: [
            {
              axnKeyword: "Height",
              axnVars: ['{"height":3000,"alt":3000}'],
            },
          ],
        },
      },
      {
        url: "/PoiCmd",
        body: {
          recordSig: "sr_dispatch",
          patternId: "test",
          agentId: "agent-1",
          parameters: [
            {
              axnKeyword: "NewHeading",
              axnVars: ['{"params":["119.875","30.6928","200","0","0"]}'],
            },
          ],
        },
      },
      {
        url: "/PoiCmd",
        body: {
          recordSig: "sr_dispatch",
          patternId: "test",
          agentId: "agent-1",
          parameters: [
            {
              axnKeyword: "NewHeading",
              axnVars: ['{"params":["119.901","30.701","250","0","0"]}'],
            },
          ],
        },
      },
      {
        url: "/PoiCmd",
        body: {
          recordSig: "sr_dispatch",
          patternId: "test",
          agentId: "agent-1",
          parameters: [
            {
              axnKeyword: "wTWpSCUl",
              axnVars: ['{"targetId":"target-1","LaunchWpk":"route0"}'],
            },
          ],
        },
      },
    ]);

    const snapshot = await gateway.getSnapshot({ recordSig: "sr_dispatch" });
    expect(snapshot.commandAcks[0]).toMatchObject({
      commandId: "cmd_heading",
      commandName: "world.entity.command.action",
      status: "accepted",
      handledBy: "v1-hub-poi",
      action: "Heading",
      agentId: "agent-1",
      params: { heading: 110 },
    });
    expect(snapshot.commandAcks[2]).toMatchObject({
      commandId: "cmd_new_heading",
      status: "accepted",
      action: "NewHeading",
      agentId: "agent-1",
      params: {
        targetId: "fire-source-002",
        params: { lon: 119.875, lat: 30.6928, hgt: 200 },
        waypoints: [{ lon: 119.875, lat: 30.6928, hgt: 200 }],
        waypoint: { lon: 119.875, lat: 30.6928, hgt: 200 },
        lon: 119.875,
        lat: 30.6928,
        hgt: 200,
      },
      targetId: "fire-source-002",
    });
  });

  it("calls GAEA-823 v1 executor catalog and AgentCommand endpoints", async () => {
    const requests: Array<{ method?: string; url?: string; body: Record<string, unknown> }> = [];
    const server = http.createServer((request, response) => {
      if (!request.url) {
        response.statusCode = 404;
        response.end();
        return;
      }

      const sendJson = (payload: unknown, statusCode = 200) => {
        response.statusCode = statusCode;
        response.setHeader("content-type", "application/json");
        response.end(JSON.stringify(payload));
      };

      if (request.method === "GET" && request.url.startsWith("/AgentExecutors?")) {
        sendJson({
          catalogVersion: "gaeactor-v1-823",
          etag: "gaeactor-v1-823",
          view: "flat",
          executors: [
            {
              executorId: "exec.uavctbr.point_flight",
              name: "Point flight",
              agentId: "10001",
              agentType: "UAVCTBR",
              actionKeyword: "uavctbr_point_flight",
              availability: { available: true, reason: null },
              invocationKind: "repeatable",
              riskLevel: "medium",
              contractRef: "contract.uavctbr.point_flight.v1",
            },
          ],
        });
        return;
      }

      if (
        request.method === "GET" &&
        request.url === "/AgentExecutors/exec.uavctbr.point_flight/contract"
      ) {
        sendJson({
          contractId: "contract.uavctbr.point_flight.v1",
          contractVersion: 1,
          executorId: "exec.uavctbr.point_flight",
          name: "Point flight",
          agentId: "10001",
          agentType: "UAVCTBR",
          actionKeyword: "uavctbr_point_flight",
          dispatch: { kind: "direct", directCapable: true, legacyFallback: false },
          invocation: {
            kind: "repeatable",
            idempotency: "replace_latest",
            concurrency: "exclusive_per_agent",
            retryPolicy: {
              agentMayRetry: true,
              retryRequiresNewCommandId: false,
            },
          },
          // Simulate an older engine contract: the trusted schema contains a
          // target reference while entityReferences is missing.
          paramSchema: {
            type: "object",
            properties: {
              targetId: { type: "string" },
              payload: {
                type: "object",
                properties: { secondaryTargetId: { type: "string" } },
              },
            },
          },
          paramMapping: { orderedParams: ["point_lon", "point_lat", "point_hgt"] },
          resourceBinding: { scope: "agent", resourceIds: ["agent:10001"] },
          preconditions: [],
          effects: [],
          successCriteria: {},
          riskLevel: "medium",
          requiresApproval: false,
          source: {},
        });
        return;
      }

      if (
        (request.method === "POST" && request.url === "/AgentCommand/validate") ||
        (request.method === "POST" && request.url === "/AgentCommand")
      ) {
        let body = "";
        request.on("data", (chunk) => {
          body += chunk.toString();
        });
        request.on("end", () => {
          const parsed = JSON.parse(body) as Record<string, unknown>;
          requests.push({ method: request.method, url: request.url, body: parsed });
          if (request.url === "/AgentCommand/validate") {
            sendJson({
              valid: true,
              commandId: parsed.commandId,
              contractId: "contract.uavctbr.point_flight.v1",
              normalizedParams: parsed.params,
              orderedParams: [120.1, 30.2, 80],
              dispatchPlan: {
                adapter: "AgentDirectAdapter",
                engineEndpoint: "/AgentCommand",
              },
              errors: [],
            });
            return;
          }
          sendJson({
            accepted: true,
            commandId: parsed.commandId,
            taskGoalId: null,
            executorId: parsed.executorId,
            contractId: "contract.uavctbr.point_flight.v1",
            state: "dynamics_accepted",
            normalizedParams: parsed.params,
            orderedParams: [120.1, 30.2, 80],
            dispatchPlan: {
              adapter: "AgentDirectAdapter",
              engineEndpoint: "/AgentCommand",
            },
            errors: [],
          });
        });
        return;
      }

      if (request.method === "GET" && request.url === "/AgentCommand/cmd-001") {
        sendJson({
          accepted: true,
          commandId: "cmd-001",
          taskGoalId: null,
          executorId: "exec.uavctbr.point_flight",
          contractId: "contract.uavctbr.point_flight.v1",
          state: "dynamics_accepted",
          errors: [],
        });
        return;
      }

      if (request.method === "GET" && request.url === "/AgentCommand/cmd-001/events") {
        sendJson({
          commandId: "cmd-001",
          events: [
            {
              commandId: "cmd-001",
              taskGoalId: null,
              state: "dynamics_accepted",
              timestamp: "2026-08-14T06:00:00.000Z",
              error: null,
            },
          ],
        });
        return;
      }

      response.statusCode = 404;
      response.end();
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    closers.push(
      () =>
        new Promise<void>((resolve, reject) => {
          server.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const baseUrl = `http://127.0.0.1:${addressPort(server)}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_agent_command",
      requestTimeoutMs: 1000,
    });
    closers.push(() => gateway.close());

    const command = {
      commandId: "cmd-001",
      taskGoalId: "tg-001",
      executorId: "exec.uavctbr.point_flight",
      contractId: "contract.uavctbr.point_flight.v1",
      agentId: "10001",
      params: {
        point_lon: 120.1,
        point_lat: 30.2,
        point_hgt: 80,
      },
      dryRun: false,
    };

    const catalog = await gateway.getExecutorCatalog({ scope: "available", view: "flat" });
    const contract = await gateway.getExecutorContract("exec.uavctbr.point_flight");
    const validation = await gateway.validateAgentCommand(command);
    const submitted = await gateway.submitAgentCommand(command);
    const status = await gateway.getAgentCommandStatus("cmd-001");
    const events = await gateway.getAgentCommandEvents("cmd-001");

    expect(catalog.catalogVersion).toBe("gaeactor-v1-823");
    expect(catalog.executors?.[0]?.contractRef).toBe("contract.uavctbr.point_flight.v1");
    expect(contract.dispatch.kind).toBe("direct");
    expect(contract.entityReferences).toEqual([
      { path: "targetId", kind: "observed_entity" },
      { path: "payload.secondaryTargetId", kind: "observed_entity" },
    ]);
    expect(validation.dispatchPlan?.engineEndpoint).toBe("/AgentCommand");
    expect(submitted.state).toBe("dynamics_accepted");
    expect(status.taskGoalId).toBeNull();
    expect(events[0]?.taskGoalId).toBeNull();
    expect(events[0]?.error).toBeNull();
    expect(requests.map((entry) => entry.url)).toEqual([
      "/AgentCommand/validate",
      "/AgentCommand",
    ]);
  });
});

function addressPort(server: http.Server): number {
  const address = server.address();
  if (!address || typeof address === "string") {
    throw new Error("expected TCP address");
  }
  return address.port;
}

async function buildPositionFrame(input: {
  agentId: string;
  lon: number;
  lat: number;
  hgt: number;
  heading: number;
  speed: number;
}): Promise<Buffer> {
  const protoText = await readFile(new URL("../../proto/AgentPositionInfo.proto", import.meta.url), "utf8");
  const root = protobuf.parse(protoText).root;
  const messageType = root.lookupType("msg.AgentPositionInfo.msg_transentityhexidxpostdata_array");
  const payload = messageType
    .encode(
      messageType.create({
        transentityhexidxpostdata: [
          {
            uildsrc: input.agentId,
            uilddst: "0",
            eDdisplayMode: 0,
            entityinfo: {
              PARAMLongitude: input.lon * 10_000_000,
              PARAMLatitude: input.lat * 10_000_000,
              PARAMAmsl: input.hgt * 1000,
              PARAMYaw: input.heading,
              PARAMSpeed: input.speed * 1000,
            },
          },
        ],
      }),
    )
    .finish();
  const frame = Buffer.alloc(16 + payload.length);
  frame.writeUInt32LE(0xFCFDFEFF, 0);
  frame.writeUInt32LE(0, 4);
  frame.writeUInt32LE(0x0D, 8);
  frame.writeUInt32LE(payload.length, 12);
  Buffer.from(payload).copy(frame, 16);
  return frame;
}

async function buildDetectionEventFrame(input: {
  sensorId: string;
  entityId: string;
  eventType?: number;
  sensorLon: number;
  sensorLat: number;
  entityLon: number;
  entityLat: number;
  distance: number;
}): Promise<Buffer> {
  const protoText = await readFile(new URL("../../proto/AgentPositionInfo.proto", import.meta.url), "utf8");
  const root = protobuf.parse(protoText).root;
  const messageType = root.lookupType("msg.AgentPositionInfo.msg_transeventlistdatasimple_array");
  const payload = messageType
    .encode(
      messageType.create({
        transeventlistdatasimple: [
          {
            eventType: input.eventType ?? 3,
            event: {
              eventType: input.eventType ?? 3,
              eventifo: {
                mSensorid: input.sensorId,
                mEntityid: input.entityId,
                mSensingmediaid: "sensor-1",
                mSensorposinfo: {
                  PARAMLongitude: input.sensorLon * 10_000_000,
                  PARAMLatitude: input.sensorLat * 10_000_000,
                  PARAMAmsl: 0,
                },
                mEntityposinfo: {
                  PARAMLongitude: input.entityLon * 10_000_000,
                  PARAMLatitude: input.entityLat * 10_000_000,
                  PARAMAmsl: 0,
                  PARAMYaw: 0,
                  PARAMSpeed: 0,
                },
                mDistance: input.distance,
              },
            },
          },
        ],
      }),
    )
    .finish();
  const frame = Buffer.alloc(16 + payload.length);
  frame.writeUInt32LE(0xFCFDFEFF, 0);
  frame.writeUInt32LE(0, 4);
  frame.writeUInt32LE(0x10, 8);
  frame.writeUInt32LE(payload.length, 12);
  Buffer.from(payload).copy(frame, 16);
  return frame;
}

function buildPackedDetectionEventFrame(input: {
  sensorId: string;
  entityId: string;
  eventType?: number;
  sensorLon: number;
  sensorLat: number;
  entityLon: number;
  entityLat: number;
  distance: number;
}): Buffer {
  const eventType = input.eventType ?? 3;
  const payload = Buffer.alloc(481);
  payload.writeInt32LE(eventType, 0);
  payload.writeInt32LE(eventType, 4);
  payload.writeBigUInt64LE(BigInt(input.sensorId), 8);
  payload.writeBigUInt64LE(BigInt(input.entityId), 16);
  payload.writeBigUInt64LE(1n, 24);

  const writePosition = (offset: number, lon: number, lat: number) => {
    payload.writeInt32LE(Math.round(lon * 10_000_000), offset + 34);
    payload.writeInt32LE(Math.round(lat * 10_000_000), offset + 38);
    payload.writeDoubleLE(0, offset + 42);
    payload.writeFloatLE(0, offset + 62);
    payload.writeInt32LE(0, offset + 66);
  };
  writePosition(32, input.sensorLon, input.sensorLat);
  writePosition(135, input.entityLon, input.entityLat);
  payload.writeUInt8(8, 282);
  payload.writeDoubleLE(input.distance, 429);

  const frame = Buffer.alloc(16 + payload.length);
  frame.writeUInt32LE(0xFCFDFEFF, 0);
  frame.writeUInt32LE(0, 4);
  frame.writeUInt32LE(0x10, 8);
  frame.writeUInt32LE(payload.length, 12);
  payload.copy(frame, 16);
  return frame;
}
