import { EventEmitter } from "node:events";

export type RuntimeStreamEvent = {
  eventId: string;
  sessionId: string;
  type: string;
  recordSig: string;
  tickId?: number;
  simTime: number;
  source: {
    subsystem: string;
  };
  payload: Record<string, unknown>;
};

export class RuntimeEventBus {
  private readonly emitter = new EventEmitter();

  publish(event: RuntimeStreamEvent): void {
    this.emitter.emit(this.topic(event.recordSig), event);
  }

  subscribe(
    recordSig: string,
    handler: (event: RuntimeStreamEvent) => void,
  ): () => void {
    const topic = this.topic(recordSig);
    this.emitter.on(topic, handler);
    return () => {
      this.emitter.off(topic, handler);
    };
  }

  private topic(recordSig: string): string {
    return `runtime:${recordSig}`;
  }
}
