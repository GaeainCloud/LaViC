import fs from "node:fs";
import net from "node:net";
import os from "node:os";
import path from "node:path";

import { afterEach, describe, expect, it } from "vitest";

import { buildApp } from "../../src/app.js";

function startFakeEnvService(socketPath: string) {
  try {
    fs.unlinkSync(socketPath);
  } catch {}

  const server = net.createServer((connection) => {
    connection.on("data", (chunk) => {
      const lines = chunk.toString("utf8").trim().split("\n");
      for (const line of lines) {
        const message = JSON.parse(line) as {
          id: string;
          method: string;
        };

        connection.write(
          `${JSON.stringify({
            id: message.id,
            result:
              message.method === "getOverview"
                ? {
                    ok: true,
                    weatherCustomAreaCount: 0,
                    buildingFeatureCount: 0,
                    buildingAreaCount: 0,
                  }
                : { error: "unexpected_method" },
          })}\n`,
        );
      }
    });
  });

  return new Promise<net.Server>((resolve, reject) => {
    server.once("error", reject);
    server.listen(socketPath, () => resolve(server));
  });
}

const cleanup: Array<() => Promise<void> | void> = [];

afterEach(async () => {
  while (cleanup.length > 0) {
    await cleanup.pop()?.();
  }
});

describe("http command loop", () => {
  it("dispatches an overview command through HTTP and IPC", async () => {
    const socketPath = path.join(
      os.tmpdir(),
      `gaeactor-cli-test-${process.pid}-${Date.now()}.sock`,
    );
    const auditFilePath = path.join(
      os.tmpdir(),
      `gaeactor-cli-audit-${process.pid}-${Date.now()}.ndjson`,
    );

    const fakeEnvServer = await startFakeEnvService(socketPath);
    cleanup.push(
      () =>
        new Promise<void>((resolve, reject) => {
          fakeEnvServer.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );
    cleanup.push(() => {
      try {
        fs.unlinkSync(socketPath);
      } catch {}
      try {
        fs.unlinkSync(auditFilePath);
      } catch {}
    });

    const { app } = buildApp({
      host: "127.0.0.1",
      port: 0,
      logLevel: "silent",
      auditFilePath,
      envSocketPath: socketPath,
      envRequestTimeoutMs: 2000,
      hubTimeoutMs: 2000,
      coreTimeoutMs: 2000,
    });
    cleanup.push(() => app.close());

    const response = await app.inject({
      method: "POST",
      url: "/commands",
      payload: {
        command_id: "cmd-e2e-1",
        session_id: "ses-e2e-1",
        actor: {
          actor_id: "tester",
          actor_type: "human",
          roles: ["admin"],
          scopes: ["environment.read"],
          source_adapter: "cli",
        },
        name: "environment.query.overview",
        version: "v1",
        timing: {
          apply_mode: "immediate",
        },
        execution: {
          dry_run: false,
        },
        payload: {},
      },
    });

    expect(response.statusCode).toBe(200);
    const body = response.json();
    expect(body.status).toBe("applied");
    expect(body.data.ok).toBe(true);
  });
});
