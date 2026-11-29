import { createHash } from "node:crypto";
export interface ResourceLock {
  lockId: string;
  resourceId: string;
  resourceType: string;
  heldByCommandId: string;
  heldByTaskGoalId: string;
  targetRefs: string[];
  status: "active" | "released";
  createdAtTick: number;
  expiresAtTick?: number;
  releaseReason?: string;
  releasedAtTick?: number;
}

export interface ResourceLockConflict {
  resourceId: string;
  heldByCommandId: string;
  heldByTaskGoalId: string;
  lockId: string;
}

export type AcquireResourceLocksResult =
  | { ok: true; locks: ResourceLock[] }
  | { ok: false; conflicts: ResourceLockConflict[] };

export class ResourceLockManager {
  #locks = new Map<string, ResourceLock>();

  restore(locks: ResourceLock[]): void { this.#locks = new Map(structuredClone(locks).map((l) => [l.lockId, l])); }
  list(): ResourceLock[] {
    return Array.from(this.#locks.values())
      .sort((left, right) => {
        if (left.createdAtTick !== right.createdAtTick) {
          return left.createdAtTick - right.createdAtTick;
        }
        return left.lockId.localeCompare(right.lockId);
      });
  }

  active(): ResourceLock[] {
    return this.list().filter((lock) => lock.status === "active");
  }

  acquire(input: {
    resourceIds: string[];
    resourceType?: string;
    commandId: string;
    taskGoalId: string;
    targetRefs?: string[];
    tickId: number;
    ttlTicks?: number;
  }): AcquireResourceLocksResult {
    const resourceIds = Array.from(new Set(input.resourceIds.filter((id) => id.length > 0)));
    const conflicts = resourceIds
      .map((resourceId) => this.activeForResource(resourceId))
      .filter((lock): lock is ResourceLock => Boolean(lock))
      .map((lock) => ({
        resourceId: lock.resourceId,
        heldByCommandId: lock.heldByCommandId,
        heldByTaskGoalId: lock.heldByTaskGoalId,
        lockId: lock.lockId,
      }));

    if (conflicts.length > 0) {
      return { ok: false, conflicts };
    }

    const locks = resourceIds.map((resourceId) => {
      const lock: ResourceLock = {
        lockId: `lock_${createHash("sha256").update(JSON.stringify([resourceId, input.commandId])).digest("hex")}`,
        resourceId,
        resourceType: input.resourceType ?? (resourceId.startsWith("target:") ? "target" : "executor"),
        heldByCommandId: input.commandId,
        heldByTaskGoalId: input.taskGoalId,
        targetRefs: [...(input.targetRefs ?? [])],
        status: "active",
        createdAtTick: input.tickId,
        expiresAtTick: input.ttlTicks ? input.tickId + input.ttlTicks : undefined,
      };
      this.#locks.set(lock.lockId, lock);
      return lock;
    });
    return { ok: true, locks };
  }

  releaseByCommand(commandId: string, tickId: number, releaseReason: string): ResourceLock[] {
    const released: ResourceLock[] = [];
    for (const [lockId, lock] of this.#locks) {
      if (lock.heldByCommandId !== commandId || lock.status !== "active") {
        continue;
      }
      const next: ResourceLock = {
        ...lock,
        status: "released",
        releaseReason,
        releasedAtTick: tickId,
      };
      this.#locks.set(lockId, next);
      released.push(next);
    }
    return released;
  }

  releaseExpired(tickId: number, releaseReason = "expired"): ResourceLock[] {
    const released: ResourceLock[] = [];
    for (const lock of this.active()) {
      if (lock.expiresAtTick === undefined || lock.expiresAtTick > tickId) {
        continue;
      }
      released.push(...this.releaseByCommand(lock.heldByCommandId, tickId, releaseReason));
    }
    return released;
  }

  activeForResource(resourceId: string): ResourceLock | undefined {
    return this.active().find((lock) => lock.resourceId === resourceId);
  }

  isLocked(resourceId: string): boolean {
    return Boolean(this.activeForResource(resourceId));
  }
}
