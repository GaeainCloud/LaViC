import { describe, expect, it, vi } from 'vitest';
import { createRuntimeWorkerTaskQueue } from '../runtimeWorkerTaskQueue';

const task = (datatype, sequence, bytes = 1) => ({
  datatype,
  sequence,
  dataBytesP: new Uint8Array(bytes),
});

describe('runtime worker task queue', () => {
  it('keeps only the newest complete position snapshot', () => {
    const queue = createRuntimeWorkerTaskQueue({ positionMaxItems: 8 });
    queue.enqueue(task(0x0d, 1));
    queue.enqueue(task(0x0d, 2));
    queue.enqueue(task(0x0d, 3));

    expect(queue.dequeue().sequence).toBe(3);
    expect(queue.snapshot().dropped.position).toBe(2);
  });

  it('enforces a byte bound even when the item bound is not reached', () => {
    const queue = createRuntimeWorkerTaskQueue({ positionMaxItems: 10, positionMaxBytes: 5 });
    queue.enqueue(task(0x0d, 1, 4));
    queue.enqueue(task(0x0d, 2, 4));

    expect(queue.dequeue().sequence).toBe(2);
    expect(queue.snapshot().dropped.position).toBe(1);
  });

  it('keeps control messages FIFO and gives them bounded service under position load', () => {
    const queue = createRuntimeWorkerTaskQueue();
    queue.enqueue(task(0x07, 100));
    queue.enqueue(task(0x10, 101));
    for (let sequence = 1; sequence <= 20; sequence += 1) {
      queue.enqueue(task(0x0d, sequence));
    }

    expect([
      queue.dequeue().sequence,
      queue.dequeue().sequence,
      queue.dequeue().sequence,
    ]).toEqual([20, 100, 101]);
  });

  it('does not starve sensing polygons when position frames keep arriving', () => {
    const queue = createRuntimeWorkerTaskQueue();
    queue.enqueue(task(0x07, 100));
    for (let sequence = 1; sequence <= 8; sequence += 1) {
      queue.enqueue(task(0x0d, sequence));
    }

    const dequeued = [];
    for (let attempt = 0; attempt < 5; attempt += 1) {
      dequeued.push(queue.dequeue().sequence);
      queue.enqueue(task(0x0d, 20 + attempt));
    }

    expect(dequeued).toEqual([8, 20, 21, 22, 100]);
  });

  it('preserves incremental state FIFO and only coalesces step snapshots', () => {
    const onDrop = vi.fn();
    const queue = createRuntimeWorkerTaskQueue({ onDrop });
    queue.enqueue(task(0x17, 1));
    queue.enqueue(task(0x18, 2));
    queue.enqueue(task(0x20, 3));
    queue.enqueue(task(0x20, 4));

    expect(queue.dequeue().sequence).toBe(1);
    expect(queue.dequeue().sequence).toBe(2);
    expect(queue.dequeue().sequence).toBe(4);
    expect(queue.snapshot().dropped.state).toBe(1);
    expect(onDrop).toHaveBeenCalledWith(expect.objectContaining({ queue: 'state', reason: 'coalesced' }));
  });

  it('applies the same bounds to a retried task and clears all accounting', () => {
    const queue = createRuntimeWorkerTaskQueue({ controlMaxItems: 1 });
    queue.enqueue(task(0x10, 1));
    queue.enqueue(task(0x10, 2));
    expect(queue.snapshot().controlItems).toBe(1);

    queue.clear();
    expect(queue.hasPending()).toBe(false);
    expect(queue.snapshot()).toEqual({
      positionItems: 0,
      positionBytes: 0,
      controlItems: 0,
      controlBytes: 0,
      stateItems: 0,
      stateBytes: 0,
      dropped: { position: 0, control: 0, state: 0 },
    });
  });
});
