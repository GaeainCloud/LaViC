import { DatabaseSync } from "node:sqlite";
import { chmodSync, mkdirSync, openSync, closeSync } from "node:fs";
import { dirname, resolve } from "node:path";
import { FactionError } from "./faction-registry.js";

/** Atomic battle snapshots include graph revisions, controller epochs and every
 * invocation intent. COMMIT precedes transport. SQLite supplies crash recovery;
 * NDJSON is never used as an execution ledger. Single process owns a store. */
export class RuntimeStateStore {
  #db: DatabaseSync;
  #owner?: DatabaseSync;
  #closed = false;
  constructor(path: string) {
    if (path !== ":memory:") {
      path = resolve(path); mkdirSync(dirname(path), { recursive: true, mode: 0o700 });
      // A separate SQLite connection holds an OS-backed exclusive lock for the
      // process lifetime. Crashes release it; there is no stale-PID deletion race.
      // Create private files before SQLite opens them so WAL/journal permissions
      // inherit 0600 even when the parent directory already exists.
      for (const file of [path, `${path}.owner.sqlite`]) {
        closeSync(openSync(file, "a", 0o600)); chmodSync(file, 0o600);
      }
      this.#owner = new DatabaseSync(`${path}.owner.sqlite`);
      try { this.#owner.exec("PRAGMA busy_timeout=0; PRAGMA journal_mode=DELETE; BEGIN EXCLUSIVE"); }
      catch { this.#owner.close(); throw new FactionError("RUNTIME_STORE_LOCKED", "another process owns this state database"); }
    }
    try {
      this.#db = new DatabaseSync(path);
      this.#db.exec("PRAGMA journal_mode=WAL; PRAGMA synchronous=FULL; PRAGMA busy_timeout=5000; CREATE TABLE IF NOT EXISTS battle_state (id TEXT PRIMARY KEY, version INTEGER NOT NULL, payload TEXT NOT NULL)");
      this.#db.exec("CREATE TABLE IF NOT EXISTS agent_workspace (id TEXT PRIMARY KEY, payload TEXT NOT NULL)");
    } catch (error) { this.#owner?.close(); throw error; }
  }
  save(id: string, payload: unknown): void {
    const json = JSON.stringify(payload);
    this.#db.exec("BEGIN IMMEDIATE");
    try {
      this.#db.prepare("INSERT INTO battle_state VALUES (?, 1, ?) ON CONFLICT(id) DO UPDATE SET payload=excluded.payload, version=battle_state.version+1").run(id, json);
      this.#db.exec("COMMIT");
    } catch (error) { this.#db.exec("ROLLBACK"); throw error; }
  }
  load<T>(id: string): T | undefined {
    const row = this.#db.prepare("SELECT payload FROM battle_state WHERE id=?").get(id);
    return row ? JSON.parse(String(row.payload)) as T : undefined;
  }
  all<T>(): T[] { return this.#db.prepare("SELECT payload FROM battle_state ORDER BY rowid").all().map((row) => JSON.parse(String(row.payload)) as T); }
  saveWorkspace(id: string, payload: unknown): void {
    this.#db.prepare("INSERT INTO agent_workspace VALUES (?, ?) ON CONFLICT(id) DO NOTHING").run(id, JSON.stringify(payload));
  }
  workspaces<T>(): T[] { return this.#db.prepare("SELECT payload FROM agent_workspace ORDER BY rowid").all().map(row => JSON.parse(String(row.payload)) as T); }
  close(): void { if (this.#closed) return; this.#closed = true; this.#db.close(); this.#owner?.close(); }
}
