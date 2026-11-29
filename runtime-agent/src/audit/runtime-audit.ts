import { promises as fs } from "node:fs";
import path from "node:path";

export class RuntimeAuditLogger {
  #filePath: string;

  constructor(filePath: string) {
    this.#filePath = filePath;
  }

  async write(entry: Record<string, unknown>): Promise<void> {
    await fs.mkdir(path.dirname(this.#filePath), { recursive: true });
    await fs.appendFile(this.#filePath, `${JSON.stringify(entry)}\n`, "utf8");
  }
}
