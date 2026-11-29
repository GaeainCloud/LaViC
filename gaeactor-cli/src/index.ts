import { buildApp } from "./app.js";
import { loadConfig } from "./config/env.js";

const config = loadConfig();
const { app } = buildApp(config);

async function main(): Promise<void> {
  try {
    await app.listen({
      host: config.host,
      port: config.port,
    });
    app.log.info(
      { host: config.host, port: config.port },
      "gaeactor-cli listening",
    );
  } catch (error) {
    app.log.error({ err: error }, "Failed to start gaeactor-cli");
    process.exitCode = 1;
  }
}

void main();
