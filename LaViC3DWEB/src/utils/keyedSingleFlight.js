export function createKeyedSingleFlight () {
  const pending = new Map()

  const run = (key, task) => {
    const normalizedKey = String(key ?? '')
    if (!normalizedKey) return Promise.reject(new Error('single-flight key is required'))
    if (typeof task !== 'function') return Promise.reject(new TypeError('single-flight task must be a function'))
    if (pending.has(normalizedKey)) return pending.get(normalizedKey)

    let promise
    try {
      promise = Promise.resolve(task())
    } catch (error) {
      promise = Promise.reject(error)
    }
    pending.set(normalizedKey, promise)
    promise.finally(() => {
      if (pending.get(normalizedKey) === promise) pending.delete(normalizedKey)
    }).catch(() => {})
    return promise
  }

  return {
    run,
    has: key => pending.has(String(key ?? '')),
    clear: () => pending.clear(),
    get size () {
      return pending.size
    }
  }
}

export function createLatestRevisionTracker () {
  const revisions = new Map()
  let sequence = 0

  return {
    next (key) {
      const revision = ++sequence
      revisions.set(key, revision)
      return revision
    },
    isLatest: (key, revision) => revisions.get(key) === revision,
    clear () {
      revisions.clear()
      sequence = 0
    }
  }
}
