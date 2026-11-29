import { randomUUID } from "node:crypto";
import type { Server as HttpServer, IncomingMessage } from "node:http";

import {
  WebSocketServer,
  WebSocket,
  type RawData,
  type WebSocket as WsSocket,
} from "ws";

import type { RuntimeEventBus } from "./event-bus.js";
import type { RuntimeStateStore } from "./store.js";

type RuntimeWsServerOptions = {
  eventBus: RuntimeEventBus;
  stateStore: RuntimeStateStore;
};

export class RuntimeWsServer {
  private readonly wss = new WebSocketServer({ noServer: true });

  constructor(private readonly options: RuntimeWsServerOptions) {}

  attach(server: HttpServer): void {
    server.on("upgrade", (request, socket, head) => {
      const recordSig = this.extractRecordSig(request);
      if (!recordSig) {
        socket.destroy();
        return;
      }

      this.wss.handleUpgrade(request, socket, head, (ws: WsSocket) => {
        const unsubscribe = this.options.eventBus.subscribe(recordSig, (event) => {
          if (ws.readyState === WebSocket.OPEN) {
            ws.send(JSON.stringify(event));
          }
        });

        ws.on("close", unsubscribe);
        ws.on("error", unsubscribe);

        for (const event of this.options.stateStore.getRecentEvents(recordSig)) {
          if (ws.readyState === WebSocket.OPEN) {
            ws.send(JSON.stringify(event));
          }
        }

        if (ws.readyState === WebSocket.OPEN) {
          ws.send(
            JSON.stringify({
              eventId: randomUUID(),
              sessionId: recordSig,
              type: "health_change",
              recordSig,
              simTime: Date.now() / 1000,
              source: {
                subsystem: "gaeactor-cli",
              },
              payload: {
                status: "subscribed",
              },
            }),
          );
        }
      });
    });
  }

  async close(): Promise<void> {
    await new Promise<void>((resolve, reject) => {
      this.wss.close((error?: Error) => {
        if (error) {
          reject(error);
          return;
        }
        resolve();
      });
    });
  }

  private extractRecordSig(request: IncomingMessage): string | undefined {
    const url = request.url ? new URL(request.url, "http://127.0.0.1") : undefined;
    const pathname = url?.pathname ?? "";
    const prefix = "/runtime/events/";
    if (!pathname.startsWith(prefix)) {
      return undefined;
    }

    const recordSig = pathname.slice(prefix.length);
    return recordSig.length > 0 ? decodeURIComponent(recordSig) : undefined;
  }
}
