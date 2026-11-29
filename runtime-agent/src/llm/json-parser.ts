import JSON5 from "json5";

export function parseStructuredJson(content: string): Record<string, unknown> {
  const trimmed = content.replace(/<think>[\s\S]*?<\/think>/g, "").trim();
  const extractBalancedSegment = (
    source: string,
    startIndex: number,
    openChar: string,
    closeChar: string,
  ): string | null => {
    if (startIndex < 0 || source[startIndex] !== openChar) {
      return null;
    }
    let depth = 0;
    let inString = false;
    let escaped = false;
    for (let index = startIndex; index < source.length; index += 1) {
      const char = source[index];
      if (inString) {
        if (escaped) {
          escaped = false;
          continue;
        }
        if (char === "\\") {
          escaped = true;
          continue;
        }
        if (char === "\"") {
          inString = false;
        }
        continue;
      }
      if (char === "\"") {
        inString = true;
        continue;
      }
      if (char === openChar) {
        depth += 1;
        continue;
      }
      if (char === closeChar) {
        depth -= 1;
        if (depth === 0) {
          return source.slice(startIndex, index + 1);
        }
      }
    }
    return null;
  };

  const extractArrayField = (source: string, fieldName: string): unknown[] | undefined => {
    const pattern = new RegExp(`"${fieldName}"\\s*:\\s*\\[`, "g");
    const match = pattern.exec(source);
    if (!match) {
      return undefined;
    }
    const arrayStart = source.indexOf("[", match.index);
    if (arrayStart < 0) {
      return undefined;
    }
    const arrayText = extractBalancedSegment(source, arrayStart, "[", "]");
    if (!arrayText) {
      return undefined;
    }
    try {
      const parsed = JSON5.parse(arrayText);
      return Array.isArray(parsed) ? parsed : undefined;
    } catch {
      return undefined;
    }
  };

  const mergePreferredArrayFields = (parsed: Record<string, unknown>, source: string) => {
    for (const fieldName of ["commands", "approvedCommands", "actions", "approvedActions"]) {
      const extracted = extractArrayField(source, fieldName);
      if (!extracted || extracted.length === 0) {
        continue;
      }
      if (!Array.isArray(parsed[fieldName]) || (parsed[fieldName] as unknown[]).length === 0) {
        parsed[fieldName] = extracted;
      }
    }
    return parsed;
  };

  const parseCandidate = (candidate: string) => {
    try {
      return mergePreferredArrayFields(
        JSON.parse(candidate) as Record<string, unknown>,
        candidate,
      );
    } catch {
      return mergePreferredArrayFields(
        JSON5.parse(candidate) as Record<string, unknown>,
        candidate,
      );
    }
  };

  const repairCandidate = (candidate: string) =>
    candidate
      .replace(/,\s*([}\]])/g, "$1")
      .replace(
        /([}\]])\s*,\s*\{\s*"(artifacts|consumes|notes|rejectedActions|approvedCommands|approvedActions|commands|actions|payload|params)"\s*:/g,
        '$1,"$2":',
      );

  const extractBalancedObject = (source: string) => {
    const objectStart = source.indexOf("{");
    if (objectStart < 0) {
      return null;
    }
    return extractBalancedSegment(source, objectStart, "{", "}");
  };

  try {
    return parseCandidate(trimmed);
  } catch {
    const repaired = repairCandidate(trimmed);
    if (repaired !== trimmed) {
      try {
        return parseCandidate(repaired);
      } catch {
        // Continue with object extraction fallback.
      }
    }

    for (const source of [trimmed, repaired]) {
      const candidate = extractBalancedObject(source);
      if (!candidate) {
        continue;
      }
      try {
        return parseCandidate(candidate);
      } catch {
        const repairedCandidate = repairCandidate(candidate);
        if (repairedCandidate !== candidate) {
          try {
            return parseCandidate(repairedCandidate);
          } catch {
            const balancedRepairedCandidate =
              extractBalancedObject(repairedCandidate);
            if (
              balancedRepairedCandidate &&
              balancedRepairedCandidate !== repairedCandidate
            ) {
              return parseCandidate(balancedRepairedCandidate);
            }
          }
        }
      }
    }

    throw new Error("llm provider returned non-json content");
  }
}
