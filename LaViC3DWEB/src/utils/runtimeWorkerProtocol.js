export const RUNTIME_WORKER_TASK_COMPLETE = 'taskComplete'

export function isRuntimeWorkerTaskComplete (message) {
  return message?.type === RUNTIME_WORKER_TASK_COMPLETE
}
