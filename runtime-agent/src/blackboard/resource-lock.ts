// ---------------------------------------------------------------------------
// MIR-162 Phase 4 — Resource lock management
// ---------------------------------------------------------------------------

import type { BlackboardStore } from "./store.js";

export interface ResourceLock {
  lockId: string;
  resourceId: string;
  resourceType: string;
  heldByAgentId: string;
  targetId?: string;
  tickId: number;
  status: "pending" | "active" | "released";
}

/**
 * Minimal resource lock manager.
 * Prevents the same asset from being allocated to multiple tasks concurrently.
 */
export class ResourceLockManager {
  #store: BlackboardStore;
  #locks = new Map<string, ResourceLock>(); // lockId → lock

  constructor(store: BlackboardStore) {
    this.#store = store;
  }

  /** Try to acquire a lock on a resource for a target. Returns true if acquired. */
  acquire(resourceId: string, targetId: string, agentId: string, tickId: number): boolean {
    // Check if resource is already locked
    for (const lock of this.#locks.values()) {
      if (lock.resourceId === resourceId && lock.status !== "released") {
        return false;
      }
    }
    const lockId = `lock_${resourceId}_${targetId}_${tickId}`;
    const lock: ResourceLock = {
      lockId,
      resourceId,
      resourceType: "asset",
      heldByAgentId: agentId,
      targetId,
      tickId,
      status: "active",
    };
    this.#locks.set(lockId, lock);

    this.#store.appendFact({
      factType: "resource.lock",
      region: "resource",
      key: lockId,
      tickId,
      simTime: 0,
      source: "runtime",
      provenance: { agentId },
      value: { ...lock },
    });
    return true;
  }

  /** Release a resource lock after dispatch result. */
  release(resourceId: string, tickId: number, agentId: string): void {
    for (const lock of this.#locks.values()) {
      if (lock.resourceId === resourceId && lock.status === "active") {
        lock.status = "released";
        this.#store.appendFact({
          factType: "resource.lock",
          region: "resource",
          key: lock.lockId,
          tickId,
          simTime: 0,
          source: "runtime",
          provenance: { agentId },
          value: { ...lock, status: "released" },
        });
        return;
      }
    }
  }

  /** Check if a resource is currently locked */
  isLocked(resourceId: string): boolean {
    for (const lock of this.#locks.values()) {
      if (lock.resourceId === resourceId && lock.status !== "released") return true;
    }
    return false;
  }
}
