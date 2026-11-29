// ---------------------------------------------------------------------------
// MIR-162 §3 — NDJSON append-only journal
// ---------------------------------------------------------------------------

import { appendFile, readFile, stat, mkdir } from "node:fs/promises";
import path from "node:path";
import type { BlackboardFact } from "./facts.js";

/** NDJSON append-only fact journal. Write failures are surfaced, never silently swallowed. */
export class Journal {
  #filePath: string;
  #ready = false;
  #error: Error | null = null;

  constructor(directory: string, recordSig: string) {
    this.#filePath = path.join(directory, `${recordSig}_blackboard.ndjson`);
  }

  async ensure(): Promise<void> {
    if (this.#ready) return;
    try {
      await mkdir(path.dirname(this.#filePath), { recursive: true });
      // Touch file if it doesn't exist
      await appendFile(this.#filePath, "", "utf-8");
      this.#ready = true;
    } catch (e) {
      this.#error = e as Error;
      throw e;
    }
  }

  async append(fact: BlackboardFact): Promise<void> {
    if (!this.#ready) {
      try { await this.ensure(); } catch { /* error already stored */ }
    }
    try {
      await appendFile(this.#filePath, JSON.stringify(fact) + "\n", "utf-8");
    } catch (e) {
      this.#error = e as Error;
      throw e;
    }
  }

  /** Check if the journal is in an error state */
  get degraded(): boolean {
    return this.#error !== null;
  }

  get lastError(): Error | null {
    return this.#error;
  }

  async *replay(): AsyncIterable<BlackboardFact> {
    if (!this.#ready) {
      try { await this.ensure(); } catch { return; }
    }
    let content: string;
    try {
      const sb = await stat(this.#filePath);
      if (sb.size === 0) return;
      content = await readFile(this.#filePath, "utf-8");
    } catch {
      return;
    }
    for (const line of content.split("\n")) {
      const trimmed = line.trim();
      if (!trimmed) continue;
      try {
        yield JSON.parse(trimmed) as BlackboardFact;
      } catch {
        // Skip corrupted lines
      }
    }
  }
}
