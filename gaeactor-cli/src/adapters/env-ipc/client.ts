import { randomUUID } from "node:crypto";
import net from "node:net";

export type EnvIpcClientOptions = {
  socketPath: string;
  timeoutMs: number;
};

export type EnvIpcResponse = {
  id: string;
  result: Record<string, unknown>;
};

export class EnvIpcClient {
  constructor(private readonly options: EnvIpcClientOptions) {}

  async call(
    method: string,
    params: Record<string, unknown>,
  ): Promise<EnvIpcResponse> {
    const requestId = randomUUID();

    return new Promise<EnvIpcResponse>((resolve, reject) => {
      const socket = net.createConnection({ path: this.options.socketPath });
      let settled = false;
      let buffer = "";

      const finish = (callback: () => void) => {
        if (settled) {
          return;
        }

        settled = true;
        clearTimeout(timer);
        socket.removeAllListeners();
        callback();
        socket.end();
        socket.destroy();
      };

      const timer = setTimeout(() => {
        finish(() => reject(new Error(`Timed out waiting for ${method}`)));
      }, this.options.timeoutMs);

      socket.once("connect", () => {
        socket.write(
          `${JSON.stringify({ id: requestId, method, params })}\n`,
          "utf8",
        );
      });

      socket.on("data", (chunk) => {
        buffer += chunk.toString("utf8");

        while (buffer.includes("\n")) {
          const index = buffer.indexOf("\n");
          const line = buffer.slice(0, index).trim();
          buffer = buffer.slice(index + 1);

          if (!line) {
            continue;
          }

          try {
            const message = JSON.parse(line) as Partial<EnvIpcResponse>;
            if (message.id !== requestId) {
              continue;
            }

            finish(() =>
              resolve({
                id: requestId,
                result:
                  (message.result as Record<string, unknown> | undefined) ?? {},
              }),
            );
            return;
          } catch (error) {
            finish(() => reject(error));
            return;
          }
        }
      });

      socket.once("error", (error) => {
        finish(() => reject(error));
      });

      socket.once("close", () => {
        if (settled) {
          return;
        }

        finish(() => reject(new Error(`Socket closed before ${method} completed`)));
      });
    });
  }

  getTarget(): string {
    return this.options.socketPath;
  }
}
