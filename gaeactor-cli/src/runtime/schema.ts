import { z } from "zod";

import { getCommandDefinition } from "../command/registry.js";

export function getCommandSchemaDescriptor(name: string) {
  const definition = getCommandDefinition(name);
  if (!definition) {
    return undefined;
  }

  return {
    name: definition.name,
    version: "v1",
    adapter: definition.adapterKey,
    legacyMethod: definition.legacyMethod,
    description: definition.description,
    requiredScopes: definition.requiredScopes,
    payloadSchema: z.toJSONSchema(definition.payloadSchema),
  };
}
