const storageKey = 'treebench.benchmarkHistory.v1'
const maxHistoryEntries = 500

function readStoredRuns() {
  const serialized = window.localStorage.getItem(storageKey)
  if (!serialized) return []
  let runs
  try {
    runs = JSON.parse(serialized)
  } catch (error) {
    throw new Error(`Saved benchmark history is unreadable: ${error.message}`)
  }
  if (!Array.isArray(runs)) throw new Error('Saved benchmark history has an invalid format.')
  if (runs.some((run) => !run || typeof run.runId !== 'string' ||
    typeof run.completedAt !== 'string' || !run.metrics || typeof run.algorithm !== 'string')) {
    throw new Error('Saved benchmark history contains an invalid result record.')
  }
  return runs
}

export function readBenchmarkHistory() {
  return readStoredRuns()
}

export function saveBenchmarkResults({ results, workload, size }) {
  const measured = results.filter((result) => result.source === 'engine')
  if (!measured.length) return []

  const runId = globalThis.crypto?.randomUUID?.() ||
    `${Date.now()}-${Math.random().toString(36).slice(2)}`
  const completedAt = new Date().toISOString()
  const entries = measured.map((result) => ({
    ...result,
    runId,
    completedAt,
    workload,
    datasetSize: result.datasetSize ?? Number(size),
    source: 'engine',
  }))
  const nextHistory = [...entries, ...readStoredRuns()].slice(0, maxHistoryEntries)
  window.localStorage.setItem(storageKey, JSON.stringify(nextHistory))
  return entries
}
