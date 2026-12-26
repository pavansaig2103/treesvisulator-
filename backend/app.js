import express from 'express'
import { randomUUID } from 'node:crypto'
import { EngineWorker } from './engineWorker.js'

const algorithms = new Set(['bst', 'avl', 'red-black'])
const workloads = new Set(['random', 'sorted', 'reverse-sorted', 'duplicates'])
const actions = new Set([
  'insert',
  'search',
  'delete',
  'findMin',
  'findMax',
  'predecessor',
  'successor',
  'range',
  'inorder',
  'level-order',
  'height',
  'metrics',
  'resetMetrics',
  'snapshot',
  'validate',
])
const maxDatasetSize = 200_000
const maxInitialTreeKeys = 1_000

function asyncRoute(handler) {
  return (request, response, next) => {
    Promise.resolve(handler(request, response, next)).catch(next)
  }
}

function requireObjectBody(request) {
  if (!request.body || typeof request.body !== 'object' || Array.isArray(request.body)) {
    const error = new Error('Request body must be a JSON object.')
    error.status = 400
    throw error
  }
  return request.body
}

function requireAlgorithm(value) {
  if (typeof value !== 'string' || !algorithms.has(value)) {
    const error = new Error('Algorithm must be bst, avl, or red-black.')
    error.status = 400
    throw error
  }
  return value
}

function requireInteger(value, label) {
  if (!Number.isSafeInteger(value) || value < -2_147_483_648 || value > 2_147_483_647) {
    const error = new Error(`${label} must be a 32-bit integer.`)
    error.status = 400
    throw error
  }
  return value
}

function readInitialKeys(body) {
  if (!Object.hasOwn(body, 'initialKeys')) return null
  if (!Array.isArray(body.initialKeys) || body.initialKeys.length > maxInitialTreeKeys) {
    const error = new Error(`initialKeys must be an array of at most ${maxInitialTreeKeys} unique 32-bit integers.`)
    error.status = 400
    throw error
  }
  const keys = body.initialKeys.map((key, index) => requireInteger(key, `initialKeys[${index}]`))
  if (new Set(keys).size !== keys.length) {
    const error = new Error('initialKeys must not contain duplicate values.')
    error.status = 400
    throw error
  }
  return keys
}

async function createTree(worker, algorithm, treeId, initialKeys) {
  const created = await worker.request({ command: 'create', treeId, algorithm })
  let tree = created.data
  for (const key of initialKeys) {
    const inserted = await worker.request({ command: 'insert', treeId, key })
    tree = inserted.data.tree
  }
  return tree
}

function treeCommand(action, body) {
  if (action === 'range') {
    return {
      command: 'rangeQuery',
      low: requireInteger(body.from, 'from'),
      high: requireInteger(body.to, 'to'),
    }
  }
  if (action === 'delete') return { command: 'remove', key: requireInteger(body.key, 'key') }
  if (action === 'insert' || action === 'search' || action === 'predecessor' || action === 'successor') {
    return { command: action, key: requireInteger(body.key, 'key') }
  }
  const commands = {
    findMin: 'findMin',
    findMax: 'findMax',
    inorder: 'inorder',
    'level-order': 'levelOrder',
    height: 'height',
    metrics: 'metrics',
    resetMetrics: 'resetMetrics',
    snapshot: 'snapshot',
    validate: 'validate',
  }
  return { command: commands[action] }
}

function writeRecord(response, record) {
  if (!response.destroyed) response.write(`${JSON.stringify(record)}\n`)
}

export function createApp({ worker = new EngineWorker() } = {}) {
  const app = express()
  app.disable('x-powered-by')
  app.use(express.json({ limit: '32kb' }))
  const allowedOrigins = new Set(
    (process.env.TREEBENCH_ALLOWED_ORIGINS || 'http://localhost:5173,http://127.0.0.1:5173')
      .split(',')
      .map((origin) => origin.trim())
      .filter(Boolean),
  )
  app.use((request, response, next) => {
    const origin = request.get('origin')
    if (origin && allowedOrigins.has(origin)) {
      response.set('Access-Control-Allow-Origin', origin)
      response.set('Vary', 'Origin')
      response.set('Access-Control-Allow-Headers', 'Content-Type')
      response.set('Access-Control-Allow-Methods', 'GET,POST,DELETE,OPTIONS')
    }
    if (request.method === 'OPTIONS') {
      response.sendStatus(204)
      return
    }
    next()
  })

  app.get('/api/health', asyncRoute(async (_request, response) => {
    await worker.request({ command: 'ping' })
    response.json({ ok: true, engineRunning: worker.isRunning })
  }))

  app.post('/api/trees', asyncRoute(async (request, response) => {
    const body = requireObjectBody(request)
    const algorithm = requireAlgorithm(body.algorithm)
    const treeId = randomUUID()
    const initialKeys = readInitialKeys(body) || []
    const tree = await createTree(worker, algorithm, treeId, initialKeys)
    response.status(201).json({ ...tree, treeId, algorithm })
  }))

  app.get('/api/trees/:treeId', asyncRoute(async (request, response) => {
    const result = await worker.request({ command: 'snapshot', treeId: request.params.treeId })
    response.json(result.data.tree)
  }))

  app.delete('/api/trees/:treeId', asyncRoute(async (request, response) => {
    const result = await worker.request({ command: 'destroy', treeId: request.params.treeId })
    response.json(result.data)
  }))

  const handleTreeOperation = asyncRoute(async (request, response) => {
    const body = requireObjectBody(request)
    if (typeof body.action !== 'string' || !actions.has(body.action)) {
      const error = new Error('Unsupported tree action.')
      error.status = 400
      throw error
    }
    const initialKeys = readInitialKeys(body)
    let treeId = request.params.treeId || body.treeId
    if (initialKeys) {
      const algorithm = requireAlgorithm(body.algorithm)
      treeId = randomUUID()
      await createTree(worker, algorithm, treeId, initialKeys)
      await worker.request({ command: 'resetMetrics', treeId })
    } else if (typeof treeId !== 'string' || !treeId.trim()) {
      const error = new Error('treeId is required when initialKeys are not provided.')
      error.status = 400
      throw error
    }
    const command = treeCommand(body.action, body)
    command.treeId = treeId
    let result
    try {
      result = await worker.request(command)
    } finally {
      if (initialKeys) await worker.request({ command: 'destroy', treeId })
    }
    response.json(result.data)
  })
  app.post('/api/trees/:treeId/operations', handleTreeOperation)
  app.post('/api/operations', handleTreeOperation)

  app.post('/api/benchmarks', asyncRoute(async (request, response) => {
    const body = requireObjectBody(request)
    const algorithm = requireAlgorithm(body.algorithm)
    if (!Number.isSafeInteger(body.datasetSize) || body.datasetSize < 0 || body.datasetSize > maxDatasetSize) {
      const error = new Error(`datasetSize must be an integer between 0 and ${maxDatasetSize}.`)
      error.status = 400
      throw error
    }
    if (typeof body.workload !== 'string' || !workloads.has(body.workload)) {
      const error = new Error('Workload must be random, sorted, reverse-sorted, or duplicates.')
      error.status = 400
      throw error
    }
    if (body.seed !== undefined && (!Number.isInteger(body.seed) || body.seed < 0 || body.seed > 4_294_967_295)) {
      const error = new Error('seed must be an unsigned 32-bit integer.')
      error.status = 400
      throw error
    }
    if (body.sampleCount !== undefined && (!Number.isSafeInteger(body.sampleCount) || body.sampleCount < 1 || body.sampleCount > 10_000)) {
      const error = new Error('sampleCount must be an integer between 1 and 10000.')
      error.status = 400
      throw error
    }
    const command = {
      command: 'benchmark',
      algorithm,
      workload: body.workload,
      datasetSize: body.datasetSize,
      seed: body.seed ?? 0,
    }
    if (body.sampleCount !== undefined) command.sampleCount = body.sampleCount

    response.status(200)
    response.set({
      'Content-Type': 'application/x-ndjson; charset=utf-8',
      'Cache-Control': 'no-cache, no-transform',
      'X-Accel-Buffering': 'no',
    })
    response.flushHeaders()
    try {
      const result = await worker.request(command, {
        onProgress: (progress) => writeRecord(response, progress),
      })
      writeRecord(response, { type: 'result', result: result.data })
    } catch (error) {
      writeRecord(response, { type: 'error', error: error.message })
    }
    response.end()
  }))

  app.use((_request, response) => {
    response.status(404).json({ error: 'API route not found.' })
  })

  app.use((error, _request, response, _next) => {
    if (response.headersSent) {
      if (!response.destroyed) {
        writeRecord(response, { type: 'error', error: error.message })
        response.end()
      }
      return
    }
    const status = Number.isInteger(error.status) ? error.status : 500
    response.status(status).json({ error: error.message || 'Internal server error.' })
  })

  return app
}
