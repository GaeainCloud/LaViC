export type MessageType = "REQ" | "RSP" | "INF" | "QRY";

export type MessageAddress =
  | { kind: "agent"; agentId: string }
  | { kind: "group"; groupName: string }
  | { kind: "broadcast" };

export interface AgentMessage {
  id: string;
  tickId: number;
  from: string;
  to: MessageAddress;
  type: MessageType;
  topic?: string;
  correlationId?: string;
  payload: Record<string, unknown>;
}

let messageSeq = 0;

export function createMessageId(): string {
  return `msg_${++messageSeq}`;
}

export interface MessageBus {
  send(
    senderId: string,
    to: MessageAddress,
    type: MessageType,
    payload: Record<string, unknown>,
    opts?: { topic?: string; correlationId?: string },
  ): AgentMessage;

  receive(agentId: string, group?: string): AgentMessage[];

  subscribe(agentId: string, topic: string): void;

  unsubscribe(agentId: string, topic: string): void;

  clear(): void;

  /** All messages delivered this tick (for audit/trace) */
  readonly delivered: ReadonlyArray<AgentMessage>;
}

export class InMemoryMessageBus implements MessageBus {
  #messages: AgentMessage[] = [];
  #subscriptions = new Map<string, Set<string>>();
  #tickId = 0;

  get delivered(): ReadonlyArray<AgentMessage> {
    return this.#messages;
  }

  setTickId(tickId: number): void {
    this.#tickId = tickId;
  }

  send(
    senderId: string,
    to: MessageAddress,
    type: MessageType,
    payload: Record<string, unknown>,
    opts?: { topic?: string; correlationId?: string },
  ): AgentMessage {
    const msg: AgentMessage = {
      id: createMessageId(),
      tickId: this.#tickId,
      from: senderId,
      to,
      type,
      topic: opts?.topic,
      correlationId: opts?.correlationId,
      payload,
    };
    this.#messages.push(msg);
    return msg;
  }

  receive(agentId: string, group?: string): AgentMessage[] {
    const results: AgentMessage[] = [];
    for (const msg of this.#messages) {
      if (this.#isAddressedTo(msg.to, agentId, group)) {
        results.push(msg);
      }
    }
    // Also include messages on subscribed topics (broadcast-to-topic)
    const subscribed = this.#subscriptions.get(agentId);
    if (subscribed) {
      for (const msg of this.#messages) {
        if (msg.topic && subscribed.has(msg.topic)) {
          if (results.indexOf(msg) === -1) {
            results.push(msg);
          }
        }
      }
    }
    return results;
  }

  subscribe(agentId: string, topic: string): void {
    let subs = this.#subscriptions.get(agentId);
    if (!subs) {
      subs = new Set();
      this.#subscriptions.set(agentId, subs);
    }
    subs.add(topic);
  }

  unsubscribe(agentId: string, topic: string): void {
    const subs = this.#subscriptions.get(agentId);
    if (subs) {
      subs.delete(topic);
      if (subs.size === 0) {
        this.#subscriptions.delete(agentId);
      }
    }
  }

  clear(): void {
    this.#messages = [];
    // Subscriptions persist across ticks; only clear messages
  }

  // --- private ---

  #isAddressedTo(
    addr: MessageAddress,
    agentId: string,
    group?: string,
  ): boolean {
    if (addr.kind === "broadcast") return true;
    if (addr.kind === "agent" && addr.agentId === agentId) return true;
    if (addr.kind === "group" && addr.groupName === group) return true;
    return false;
  }
}
