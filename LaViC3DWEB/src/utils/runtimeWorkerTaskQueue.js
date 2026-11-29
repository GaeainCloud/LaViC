const DEFAULT_LIMITS = Object.freeze({
  // A position frame is a complete world snapshot. Keeping older snapshots
  // only makes the browser replay stale motion after a short CPU spike.
  positionMaxItems: 1,
  positionMaxBytes: 32 * 1024 * 1024,
  controlMaxItems: 256,
  controlMaxBytes: 64 * 1024 * 1024,
  stateMaxItems: 512,
  stateMaxBytes: 64 * 1024 * 1024,
});

const POSITION_DATA_TYPE = 0x0d;
const CONTROL_DATA_TYPES = new Set([0x07, 0x10]);
const COALESCED_STATE_DATA_TYPES = new Set([0x20]);
// Position remains the highest-throughput class, while control and state get
// bounded service opportunities. A strict position-first dequeue can starve
// 0x07 sensing polygons forever under a continuous position stream.
const DEQUEUE_SCHEDULE = Object.freeze([
  'position', 'position', 'position', 'position',
  'control', 'control',
  'state',
]);

const positiveLimit = (value, fallback) => {
  const numeric = Number(value);
  return Number.isFinite(numeric) && numeric > 0 ? Math.floor(numeric) : fallback;
};

const taskBytes = (task) => {
  const bytes = Number(task?.dataBytesP?.byteLength ?? task?.dataBytesP?.length ?? 0);
  return Number.isFinite(bytes) && bytes > 0 ? bytes : 0;
};

export const createRuntimeWorkerTaskQueue = (options = {}) => {
  const limits = {
    positionMaxItems: positiveLimit(options.positionMaxItems, DEFAULT_LIMITS.positionMaxItems),
    positionMaxBytes: positiveLimit(options.positionMaxBytes, DEFAULT_LIMITS.positionMaxBytes),
    controlMaxItems: positiveLimit(options.controlMaxItems, DEFAULT_LIMITS.controlMaxItems),
    controlMaxBytes: positiveLimit(options.controlMaxBytes, DEFAULT_LIMITS.controlMaxBytes),
    stateMaxItems: positiveLimit(options.stateMaxItems, DEFAULT_LIMITS.stateMaxItems),
    stateMaxBytes: positiveLimit(options.stateMaxBytes, DEFAULT_LIMITS.stateMaxBytes),
  };
  const onDrop = typeof options.onDrop === 'function' ? options.onDrop : () => {};

  let positionTasks = [];
  let controlTasks = [];
  let stateTasks = [];
  let positionBytes = 0;
  let controlBytes = 0;
  let stateBytes = 0;
  let dequeueScheduleIndex = 0;
  const dropped = { position: 0, control: 0, state: 0 };

  const reportDrop = (queue, task, reason) => {
    dropped[queue] += 1;
    onDrop({ queue, task, reason, dropped: { ...dropped } });
  };

  const trimArrayQueue = (queueName, queue, maxItems, maxBytes, getBytes, setBytes) => {
    while (queue.length > maxItems || getBytes() > maxBytes) {
      const discarded = queue.shift();
      setBytes(Math.max(0, getBytes() - taskBytes(discarded)));
      reportDrop(queueName, discarded, 'capacity');
    }
  };

  const enqueuePosition = (task) => {
    while (positionTasks.length > 0) {
      const discarded = positionTasks.shift();
      positionBytes = Math.max(0, positionBytes - taskBytes(discarded));
      reportDrop('position', discarded, 'coalesced');
    }
    positionTasks.push(task);
    positionBytes += taskBytes(task);
    trimArrayQueue(
      'position', positionTasks, limits.positionMaxItems, limits.positionMaxBytes,
      () => positionBytes, (value) => { positionBytes = value; },
    );
    return positionTasks.includes(task);
  };

  const enqueueControl = (task) => {
    controlTasks.push(task);
    controlBytes += taskBytes(task);
    trimArrayQueue(
      'control', controlTasks, limits.controlMaxItems, limits.controlMaxBytes,
      () => controlBytes, (value) => { controlBytes = value; },
    );
    return controlTasks.includes(task);
  };

  const enqueueState = (task) => {
    const datatype = Number(task?.datatype);
    if (COALESCED_STATE_DATA_TYPES.has(datatype)) {
      const previousIndex = stateTasks.findIndex((pendingTask) => Number(pendingTask?.datatype) === datatype);
      if (previousIndex >= 0) {
        const [previous] = stateTasks.splice(previousIndex, 1);
        stateBytes = Math.max(0, stateBytes - taskBytes(previous));
        reportDrop('state', previous, 'coalesced');
      }
    }
    stateTasks.push(task);
    stateBytes += taskBytes(task);
    while (stateTasks.length > limits.stateMaxItems || stateBytes > limits.stateMaxBytes) {
      const discarded = stateTasks.shift();
      stateBytes = Math.max(0, stateBytes - taskBytes(discarded));
      reportDrop('state', discarded, 'capacity');
    }
    return stateTasks.includes(task);
  };

  const enqueue = (task) => {
    if (!task || !Number.isFinite(Number(task.datatype))) return false;
    const datatype = Number(task.datatype);
    if (datatype === POSITION_DATA_TYPE) return enqueuePosition(task);
    if (CONTROL_DATA_TYPES.has(datatype)) return enqueueControl(task);
    return enqueueState(task);
  };

  const dequeueFrom = (queueName) => {
    if (queueName === 'position' && positionTasks.length > 0) {
      const task = positionTasks.shift();
      positionBytes = Math.max(0, positionBytes - taskBytes(task));
      return task;
    }
    if (queueName === 'control' && controlTasks.length > 0) {
      const task = controlTasks.shift();
      controlBytes = Math.max(0, controlBytes - taskBytes(task));
      return task;
    }
    if (queueName === 'state' && stateTasks.length > 0) {
      const task = stateTasks.shift();
      stateBytes = Math.max(0, stateBytes - taskBytes(task));
      return task;
    }
    return undefined;
  };

  const dequeue = () => {
    for (let attempt = 0; attempt < DEQUEUE_SCHEDULE.length; attempt += 1) {
      const queueName = DEQUEUE_SCHEDULE[dequeueScheduleIndex];
      dequeueScheduleIndex = (dequeueScheduleIndex + 1) % DEQUEUE_SCHEDULE.length;
      const task = dequeueFrom(queueName);
      if (task) return task;
    }
    return undefined;
  };

  const clear = () => {
    positionTasks = [];
    controlTasks = [];
    stateTasks = [];
    positionBytes = 0;
    controlBytes = 0;
    stateBytes = 0;
    dequeueScheduleIndex = 0;
    dropped.position = 0;
    dropped.control = 0;
    dropped.state = 0;
  };

  const snapshot = () => ({
    positionItems: positionTasks.length,
    positionBytes,
    controlItems: controlTasks.length,
    controlBytes,
    stateItems: stateTasks.length,
    stateBytes,
    dropped: { ...dropped },
  });

  return {
    enqueue,
    dequeue,
    clear,
    hasPending: () => positionTasks.length > 0 || controlTasks.length > 0 || stateTasks.length > 0,
    snapshot,
  };
};

export {
  DEFAULT_LIMITS as RUNTIME_WORKER_TASK_QUEUE_LIMITS,
  DEQUEUE_SCHEDULE as RUNTIME_WORKER_DEQUEUE_SCHEDULE,
};
