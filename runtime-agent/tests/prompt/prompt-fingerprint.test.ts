import { describe, expect, it } from "vitest";

import {
  deterministicStringify,
  promptFingerprint,
} from "../../src/prompt/prompt-fingerprint.js";

describe("prompt fingerprint", () => {
  it("hashes objects deterministically regardless of key insertion order", () => {
    const left = {
      z: 1,
      a: {
        b: true,
        a: ["x", { q: 1, p: 2 }],
      },
    };
    const right = {
      a: {
        a: ["x", { p: 2, q: 1 }],
        b: true,
      },
      z: 1,
    };

    expect(deterministicStringify(left)).toBe(deterministicStringify(right));
    expect(promptFingerprint(left)).toBe(promptFingerprint(right));
  });
});
