import type { AgentSpec } from "../schemas/agent-spec.js";
import type { AgentMessage } from "../runtime/message-bus.js";
import type { InMemoryBlackboard } from "../runtime/blackboard.js";

// ---------------------------------------------------------------------------
// Agent lifecycle state machine
// ---------------------------------------------------------------------------

export type AgentState =
  | "UNLOADED"
  | "IDLE"
  | "ACTIVE"
  | "SUSPENDED"
  | "ERROR"
  | "TERMINATED";

export type ActivationTrigger =
  | { type: "on_tick" }
  | { type: "on_message"; message: AgentMessage }
  | { type: "on_blackboard_change"; region: string; key: string }
  | { type: "on_event"; eventType: string }
  | { type: "on_goal_activated"; goalId: string }
  | { type: "on_parent_delegation"; parentAgentId: string; task: Record<string, unknown> };

export interface AgentInstance {
  readonly spec: AgentSpec;
  readonly instanceId: string;
  state: AgentState;
  activatedAtTick?: number;
  lastActiveTick?: number;
  parentAgentId?: string;
}

// ---------------------------------------------------------------------------
// AgentPool
// ---------------------------------------------------------------------------

export interface AgentPool {
  getActive(): AgentInstance[];
  getById(agentId: string): AgentInstance | undefined;
  activate(agentId: string, trigger: ActivationTrigger): void;
  deactivate(agentId: string): void;
  suspend(agentId: string, reason: string): void;
  resetToError(agentId: string, error: Error): void;
  spawnSubAgent(
    parentAgentId: string,
    spec: AgentSpec,
    trigger: ActivationTrigger,
  ): string;
  terminateSubAgent(agentId: string): void;
  all(): AgentInstance[];
}

export class InMemoryAgentPool implements AgentPool {
  #instances = new Map<string, AgentInstance>();
  #blackboard: InMemoryBlackboard | null = null;

  setBlackboard(bb: InMemoryBlackboard): void {
    this.#blackboard = bb;
  }

  /**
   * Load agents from a scenario. Call once at session start.
   * All agents start in IDLE state.
   */
  loadAgents(agents: AgentSpec[]): void {
    for (const spec of agents) {
      this.#instances.set(spec.agentId, {
        spec,
        instanceId: spec.agentId,
        state: "IDLE",
      });
    }
  }

  /** Activate all IDLE agents (for tick-based strategies). */
  activateAll(tickId: number): void {
    for (const inst of this.#instances.values()) {
      if (inst.state === "IDLE") {
        inst.state = "ACTIVE";
        inst.activatedAtTick = tickId;
      }
    }
  }

  getActive(): AgentInstance[] {
    return Array.from(this.#instances.values()).filter(
      (inst) => inst.state === "ACTIVE",
    );
  }

  getById(agentId: string): AgentInstance | undefined {
    return this.#instances.get(agentId);
  }

  activate(agentId: string, trigger: ActivationTrigger): void {
    const inst = this.#instances.get(agentId);
    if (!inst) return;
    if (inst.state === "IDLE" || inst.state === "SUSPENDED") {
      inst.state = "ACTIVE";
    }
  }

  deactivate(agentId: string): void {
    const inst = this.#instances.get(agentId);
    if (!inst) return;
    if (inst.state === "ACTIVE") {
      inst.state = "IDLE";
    }
  }

  suspend(agentId: string, _reason: string): void {
    const inst = this.#instances.get(agentId);
    if (!inst) return;
    if (inst.state === "ACTIVE") {
      inst.state = "SUSPENDED";
    }
  }

  resetToError(agentId: string, _error: Error): void {
    const inst = this.#instances.get(agentId);
    if (!inst) return;
    inst.state = "ERROR";
  }

  spawnSubAgent(
    parentAgentId: string,
    spec: AgentSpec,
    trigger: ActivationTrigger,
  ): string {
    const childId = `${parentAgentId}__sub_${spec.agentId}`;
    const parent = this.#instances.get(parentAgentId);
    this.#instances.set(childId, {
      spec,
      instanceId: childId,
      state: "ACTIVE",
      parentAgentId: parentAgentId,
    });
    return childId;
  }

  terminateSubAgent(agentId: string): void {
    const inst = this.#instances.get(agentId);
    if (!inst || !inst.parentAgentId) return;
    inst.state = "TERMINATED";
  }

  all(): AgentInstance[] {
    return Array.from(this.#instances.values());
  }

  // --- Agent memory (Phase 2 will wire to blackboard; stub for now) ---

  remember(agentId: string, key: string, value: unknown): void {
    if (this.#blackboard) {
      this.#blackboard.write(`memory.${agentId}`, key, value, { agentId });
    }
  }

  recall<T>(agentId: string, key: string): T | undefined {
    if (!this.#blackboard) return undefined;
    return this.#blackboard.read<T>(`memory.${agentId}`, key)?.value;
  }
}
