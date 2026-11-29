import assert from 'node:assert/strict';
import fs from 'node:fs/promises';
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';
import { cleanupAcmiRecordings } from '../src/acmi-retention.js';

const DAY_MS = 24 * 60 * 60 * 1000;

async function recording(directory, name, size, mtimeMs) {
  const filePath = path.join(directory, name);
  await fs.writeFile(filePath, Buffer.alloc(size));
  const timestamp = new Date(mtimeMs);
  await fs.utimes(filePath, timestamp, timestamp);
  return filePath;
}

test('removes expired completed recordings but protects active part files', async (t) => {
  const directory = await fs.mkdtemp(path.join(os.tmpdir(), 'acmi-retention-'));
  t.after(() => fs.rm(directory, { recursive: true, force: true }));
  const nowMs = Date.UTC(2026, 10, 12);
  const expired = await recording(directory, 'expired.acmi', 10, nowMs - 20 * DAY_MS);
  const active = await recording(directory, 'active.acmi.part', 20, nowMs - 20 * DAY_MS);
  const recent = await recording(directory, 'recent.acmi', 30, nowMs - DAY_MS);

  const result = await cleanupAcmiRecordings({
    outputDir: directory,
    retentionDays: 14,
    maxTotalBytes: 0,
    activeFiles: [active],
    nowMs
  });

  assert.deepEqual(result.deletedFiles, [expired]);
  await assert.rejects(fs.access(expired));
  await fs.access(active);
  await fs.access(recent);
});
test('enforces the size ceiling oldest-first after age retention', async (t) => {
  const directory = await fs.mkdtemp(path.join(os.tmpdir(), 'acmi-size-'));
  t.after(() => fs.rm(directory, { recursive: true, force: true }));
  const nowMs = Date.UTC(2026, 10, 12);
  const oldest = await recording(directory, 'oldest.acmi', 40, nowMs - 3 * DAY_MS);
  const middle = await recording(directory, 'middle.acmi', 40, nowMs - 2 * DAY_MS);
  const newest = await recording(directory, 'newest.acmi', 40, nowMs - DAY_MS);

  const result = await cleanupAcmiRecordings({
    outputDir: directory,
    retentionDays: 14,
    maxTotalBytes: 80,
    nowMs
  });

  assert.deepEqual(result.deletedFiles, [oldest]);
  await assert.rejects(fs.access(oldest));
  await fs.access(middle);
  await fs.access(newest);
});

test('dry-run reports candidates without deleting them', async (t) => {
  const directory = await fs.mkdtemp(path.join(os.tmpdir(), 'acmi-dry-run-'));
  t.after(() => fs.rm(directory, { recursive: true, force: true }));
  const nowMs = Date.UTC(2026, 10, 12);
  const expired = await recording(directory, 'expired.acmi', 10, nowMs - 20 * DAY_MS);

  const result = await cleanupAcmiRecordings({
    outputDir: directory,
    retentionDays: 14,
    dryRun: true,
    nowMs
  });

  assert.equal(result.deletedBytes, 10);
  await fs.access(expired);
});
