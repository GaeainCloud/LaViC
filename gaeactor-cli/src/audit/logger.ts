import fs from "node:fs";
import path from "node:path";
import pino from "pino";

export type AuditLoggers = {
  appLogger: pino.Logger;
  auditLogger: pino.Logger;
};

export function createAuditLoggers(
  logLevel: string,
  auditFilePath: string,
): AuditLoggers {
  fs.mkdirSync(path.dirname(auditFilePath), { recursive: true });

  return {
    appLogger: pino({ level: logLevel }),
    auditLogger: pino(
      {
        level: "info",
        base: undefined,
        timestamp: pino.stdTimeFunctions.isoTime,
      },
      pino.destination({
        dest: auditFilePath,
        mkdir: true,
        sync: false,
      }),
    ),
  };
}
