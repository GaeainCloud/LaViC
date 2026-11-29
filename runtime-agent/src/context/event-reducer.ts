import type { RuntimeSnapshot } from "../schemas/runtime.js";
import { summarizeEvent } from "../llm/summaries.js";
import type { RuntimeContextPolicy } from "./snapshot-reducer.js";
import { normalizeRuntimeContextPolicy } from "./snapshot-reducer.js";

export function reduceRuntimeEvents(input: {
  snapshot: RuntimeSnapshot;
  policy?: RuntimeContextPolicy;
}) {
  const policy = normalizeRuntimeContextPolicy(input.policy);
  return input.snapshot.recentEvents
    .filter((event) => {
      const eventType = String(event.eventType ?? event.type ?? event.kind ?? "");
      return eventType && eventType !== "event_summary" && eventType !== "command_ack";
    })
    .map((event) => summarizeEvent(event))
    .sort((left, right) =>
      String(left.eventId ?? left.eventType ?? "").localeCompare(
        String(right.eventId ?? right.eventType ?? ""),
      ),
    )
    .slice(-policy.maxEvents);
}
