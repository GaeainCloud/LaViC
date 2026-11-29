/**
 * Fixture Loader — loads and validates benchmark fixture JSON files.
 */

import { readFile } from "node:fs/promises";

// ── Types ───────────────────────────────────────────────────────────────────

export interface FixturePlatform {
  id: string;
  agentId: string;
  label: string;
  role: string;
  group: string;
  status: string;
  capabilities: string[];
  position: { lon: number; lat: number; alt: number };
  speed: number;
  heading: number;
  health: number;
}

export interface FixtureTarget {
  targetId: string;
  targetName: string;
  targetType: string;
  sourceAgentId: string;
  handleAgentIds: string[];
  location: { lon: number; lat: number; hgt: number };
  confidence: number;
}

export interface FixtureResource {
  agentId: string;
  fuel?: number;
  ammunition?: Record<string, number>;
  status: string;
}

export interface FixtureEvent {
  eventId: string;
  type: string;
  [key: string]: unknown;
}

export interface FixtureFrame {
  tickId: number;
  simTime: number;
  phase: string;
  platforms: FixturePlatform[];
  targets: FixtureTarget[];
  events: FixtureEvent[];
  resourceState: FixtureResource[];
  hasTarget: boolean;
}

export interface FixtureManifest {
  name: string;
  description: string;
  tickCount: number;
  workspace: string;
  frames: FixtureFrame[];
}

// ── Loader ──────────────────────────────────────────────────────────────────

export async function loadFixture(path: string): Promise<FixtureManifest> {
  const raw = await readFile(path, "utf-8");
  let data: unknown;
  try {
    data = JSON.parse(raw);
  } catch {
    throw new Error(`Failed to parse fixture JSON: ${path}`);
  }

  const manifest = data as FixtureManifest;

  if (!manifest.name || typeof manifest.name !== "string") {
    throw new Error(`Fixture missing "name": ${path}`);
  }
  if (!Array.isArray(manifest.frames)) {
    throw new Error(`Fixture missing "frames" array: ${path}`);
  }
  if (manifest.tickCount !== manifest.frames.length) {
    throw new Error(
      `Fixture tickCount (${manifest.tickCount}) does not match frames.length (${manifest.frames.length}): ${path}`,
    );
  }

  // Validate basic frame structure
  for (let i = 0; i < manifest.frames.length; i++) {
    const frame = manifest.frames[i];
    if (typeof frame.tickId !== "number") {
      throw new Error(`Frame ${i} missing tickId: ${path}`);
    }
    if (!Array.isArray(frame.platforms)) {
      throw new Error(`Frame ${i} missing platforms array: ${path}`);
    }
    if (!Array.isArray(frame.events)) {
      throw new Error(`Frame ${i} missing events array: ${path}`);
    }
  }

  return manifest;
}

export function getFrame(manifest: FixtureManifest, tickId: number): FixtureFrame {
  const idx = Math.min(tickId - 1, manifest.frames.length - 1);
  return manifest.frames[idx];
}
