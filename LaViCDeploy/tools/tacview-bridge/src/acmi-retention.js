import fs from 'node:fs/promises';
import path from 'node:path';

const DAY_MS = 24 * 60 * 60 * 1000;

function positiveNumber(value, fallback = 0) {
  const number = Number(value);
  return Number.isFinite(number) && number > 0 ? number : fallback;
}
function isManagedRecording(name) {
  return name.endsWith('.acmi') || name.endsWith('.acmi.part');
}

async function listManagedRecordings(outputDir, activeFiles) {
  let entries;
  try {
    entries = await fs.readdir(outputDir, { withFileTypes: true });
  } catch (error) {
    if (error.code === 'ENOENT') return [];
    throw error;
  }

  const recordings = [];
  for (const entry of entries) {
    if (!entry.isFile() || !isManagedRecording(entry.name)) continue;
    const filePath = path.resolve(outputDir, entry.name);
    const stat = await fs.lstat(filePath);
    if (!stat.isFile() || stat.isSymbolicLink()) continue;
    recordings.push({
      path: filePath,
      name: entry.name,
      size: stat.size,
      mtimeMs: stat.mtimeMs,
      active: activeFiles.has(filePath)
    });
  }
  return recordings;
}

/**
 * Remove completed ACMI recordings by age first, then oldest-first until the
 * configured size ceiling is met. Active .part files are always protected.
 */
export async function cleanupAcmiRecordings(options) {
  const outputDir = path.resolve(options.outputDir);
  const retentionDays = positiveNumber(options.retentionDays);
  const maxTotalBytes = positiveNumber(options.maxTotalBytes);
  const nowMs = Number.isFinite(options.nowMs) ? options.nowMs : Date.now();
  const dryRun = Boolean(options.dryRun);
  const activeFiles = new Set(
    [...(options.activeFiles || [])].map((filePath) => path.resolve(filePath))
  );
  const recordings = await listManagedRecordings(outputDir, activeFiles);
  const totalBytesBefore = recordings.reduce((total, file) => total + file.size, 0);
  const selected = new Map();

  if (retentionDays > 0) {
    const cutoffMs = nowMs - retentionDays * DAY_MS;
    for (const file of recordings) {
      if (!file.active && file.mtimeMs < cutoffMs) selected.set(file.path, file);
    }
  }

  let retainedBytes = totalBytesBefore;
  for (const file of selected.values()) retainedBytes -= file.size;

  if (maxTotalBytes > 0 && retainedBytes > maxTotalBytes) {
    const oldestFirst = recordings
      .filter((file) => !file.active && !selected.has(file.path))
      .sort((left, right) => left.mtimeMs - right.mtimeMs || left.name.localeCompare(right.name));
    for (const file of oldestFirst) {
      if (retainedBytes <= maxTotalBytes) break;
      selected.set(file.path, file);
      retainedBytes -= file.size;
    }
  }

  let deletedBytes = 0;
  const deletedFiles = [];
  for (const file of selected.values()) {
    if (!dryRun) {
      try {
        await fs.unlink(file.path);
      } catch (error) {
        if (error.code === 'ENOENT') continue;
        throw error;
      }
    }
    deletedBytes += file.size;
    deletedFiles.push(file.path);
  }

  return {
    dryRun,
    scannedFiles: recordings.length,
    activeFiles: recordings.filter((file) => file.active).length,
    totalBytesBefore,
    deletedBytes,
    deletedFiles,
    totalBytesAfter: totalBytesBefore - deletedBytes
  };
}
