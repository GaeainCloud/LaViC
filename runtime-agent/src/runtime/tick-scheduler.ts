// ---------------------------------------------------------------------------
// MIR-162 Phase 5 — Scheduler with overdue tracking
// ---------------------------------------------------------------------------

export interface SchedulerStats {
  scheduledCount: number;
  completedCount: number;
  skippedCount: number;
  overdueCount: number;
  lastOverdueMs: number;
  lastTickDurationMs: number;
  lastScheduledAt: number;
  lastStartedAt: number;
  lastFinishedAt: number;
}

export class TickScheduler {
  #tickMs: number;
  #handler: () => Promise<void>;
  #timer: NodeJS.Timeout | undefined;
  #running = false;
  #started = false;
  #stats: SchedulerStats = {
    scheduledCount: 0,
    completedCount: 0,
    skippedCount: 0,
    overdueCount: 0,
    lastOverdueMs: 0,
    lastTickDurationMs: 0,
    lastScheduledAt: 0,
    lastStartedAt: 0,
    lastFinishedAt: 0,
  };

  constructor(tickHz: number, handler: () => Promise<void>) {
    this.#tickMs = this.#tickMsFromHz(tickHz);
    this.#handler = handler;
  }

  get stats(): Readonly<SchedulerStats> {
    return this.#stats;
  }

  get isRunning(): boolean {
    return this.#running;
  }

  start(): void {
    if (this.#started) return;
    this.#started = true;
    this.#scheduleNext();
  }

  stop(): void {
    this.#started = false;
    if (this.#timer) {
      clearTimeout(this.#timer);
      this.#timer = undefined;
    }
  }

  updateTickHz(tickHz: number): void {
    this.#tickMs = this.#tickMsFromHz(tickHz);
    if (!this.#started || this.#running) return;
    if (this.#timer) {
      clearTimeout(this.#timer);
      this.#timer = undefined;
    }
    this.#scheduleNext();
  }

  #scheduleNext(): void {
    if (!this.#started || this.#timer) return;

    this.#stats.lastScheduledAt = Date.now();

    this.#timer = setTimeout(async () => {
      this.#timer = undefined;
      if (!this.#started || this.#running) {
        this.#stats.skippedCount++;
        this.#scheduleNext();
        return;
      }

      const scheduledAt = this.#stats.lastScheduledAt;
      const startedAt = Date.now();
      const overdueMs = startedAt - (scheduledAt + this.#tickMs);
      if (overdueMs > 0) {
        this.#stats.overdueCount++;
        this.#stats.lastOverdueMs = overdueMs;
      }

      this.#stats.lastStartedAt = startedAt;
      this.#stats.scheduledCount++;
      this.#running = true;

      try {
        await this.#handler();
      } finally {
        this.#running = false;
        this.#stats.completedCount++;
        this.#stats.lastFinishedAt = Date.now();
        this.#stats.lastTickDurationMs = this.#stats.lastFinishedAt - startedAt;
        this.#scheduleNext();
      }
    }, this.#tickMs);
  }

  #tickMsFromHz(tickHz: number): number {
    return Math.max(50, Math.round(1000 / tickHz));
  }
}
