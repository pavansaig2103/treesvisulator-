import { demoTree } from '../data/mockData'
import { getTreeExample } from '../data/treeExamples'

const delay = (ms) => new Promise((resolve) => window.setTimeout(resolve, ms))
const apiBase = import.meta.env.VITE_ENGINE_API_URL?.replace(/\/$/, '')
const statelessApi = import.meta.env.VITE_ENGINE_STATELESS_API === '1'
const treeIds = new Map()
const treeKeys = new Map()
const treeMetrics = new Map()
const maxVisibleNodes = 15
const sessionListeners = new Set()
let currentSession = { source: 'demo', algorithm: null, nodeCount: 0, height: 0, metrics: null }
let operationCount = 0

function publishSession(tree, algorithm) {
  currentSession = { ...tree, algorithm, operationCount }
  sessionListeners.forEach((listener) => listener(currentSession))
}

async function apiRequest(path, options = {}) {
  const response = await fetch(`${apiBase}${path}`, {
    ...options,
    headers: {
      ...(options.body ? { 'Content-Type': 'application/json' } : {}),
      ...options.headers,
    },
  })
  if (!response.ok) {
    const payload = await response.json().catch(() => null)
    throw new Error(payload?.error || `Engine API request failed (${response.status}).`)
  }
  return response
}

async function createEngineTree(algorithm, initialKeys) {
  const response = await apiRequest('/trees', {
    method: 'POST',
    body: JSON.stringify({ algorithm, initialKeys }),
  })
  const tree = await response.json()
  treeIds.set(algorithm, tree.treeId)
  treeKeys.set(algorithm, [...initialKeys])
  treeMetrics.set(algorithm, tree.metrics)
  return tree
}

async function ensureTree(algorithm) {
  let treeId = treeIds.get(algorithm)
  if (!treeId) {
    const tree = await createEngineTree(algorithm, treeKeys.get(algorithm) || [])
    return tree
  }
  return { treeId }
}

function layoutSnapshot(treeState) {
  const snapshot = treeState?.snapshot
  if (!snapshot || !Array.isArray(snapshot.nodes)) {
    throw new Error('Engine returned an invalid tree snapshot.')
  }

  const nodesByKey = new Map(snapshot.nodes.map((node) => [node.key, node]))
  const depths = new Map()
  const visibleKeys = []
  const queue = snapshot.rootKey === null || snapshot.rootKey === undefined
    ? []
    : [{ key: snapshot.rootKey, depth: 0 }]
  while (queue.length && visibleKeys.length < maxVisibleNodes) {
    const { key, depth } = queue.shift()
    if (depths.has(key)) continue
    const node = nodesByKey.get(key)
    if (!node) continue
    depths.set(key, depth)
    visibleKeys.push(key)
    if (node.leftKey !== null && node.leftKey !== undefined) queue.push({ key: node.leftKey, depth: depth + 1 })
    if (node.rightKey !== null && node.rightKey !== undefined) queue.push({ key: node.rightKey, depth: depth + 1 })
  }

  const maxDepth = Math.max(0, ...visibleKeys.map((key) => depths.get(key)))
  const visibleKeySet = new Set(visibleKeys)
  const leaves = visibleKeys
    .filter((key) => {
      const node = nodesByKey.get(key)
      return !visibleKeySet.has(node.leftKey) && !visibleKeySet.has(node.rightKey)
    })
    .sort((left, right) => left - right)
  const leafPositions = new Map(leaves.map((key, index) => [
    key,
    leaves.length === 1 ? 50 : 8 + (index / (leaves.length - 1)) * 84,
  ]))
  const positions = new Map()
  const positionedKeys = new Set()
  const positionSubtree = (key) => {
    if (!visibleKeySet.has(key) || positionedKeys.has(key)) return positions.get(key)?.x ?? null
    const node = nodesByKey.get(key)
    if (!node) return null
    positionedKeys.add(key)

    const leftX = visibleKeySet.has(node.leftKey) ? positionSubtree(node.leftKey) : null
    const rightX = visibleKeySet.has(node.rightKey) ? positionSubtree(node.rightKey) : null
    const x = leftX === null
      ? rightX ?? leafPositions.get(key) ?? 50
      : rightX === null
        ? leftX
        : (leftX + rightX) / 2
    positions.set(key, {
      x,
      y: 12 + (depths.get(key) / Math.max(maxDepth, 1)) * 80,
    })
    return x
  }
  positionSubtree(snapshot.rootKey)
  const nodes = visibleKeys.map((key) => {
    const point = positions.get(key)
    return { id: key, x: point.x, y: point.y, color: nodesByKey.get(key).color }
  })
  const edges = visibleKeys.flatMap((key) => {
    const node = nodesByKey.get(key)
    return [node.leftKey, node.rightKey]
      .filter((childKey) => childKey !== null && childKey !== undefined && positions.has(childKey))
      .map((childKey) => [key, childKey])
  })

  return {
    root: snapshot.rootKey,
    nodes,
    edges,
    nodeCount: snapshot.nodes.length,
    height: treeState.height,
    metrics: treeState.metrics,
    source: 'engine',
    truncated: snapshot.nodes.length > nodes.length,
  }
}

async function treeCommand(algorithm, action, values = {}) {
  const { treeId } = await ensureTree(algorithm)
  const initialKeys = treeKeys.get(algorithm) || []
  operationCount += 1
  const response = await apiRequest(`/trees/${encodeURIComponent(treeId)}/operations`, {
    method: 'POST',
    body: JSON.stringify({
      action,
      algorithm,
      ...(statelessApi ? { initialKeys } : {}),
      ...values,
    }),
  })
  const result = await response.json()
  if (action === 'insert' && result.inserted) {
    treeKeys.set(algorithm, [...initialKeys, values.key])
  } else if (action === 'delete' && result.removed) {
    treeKeys.set(algorithm, initialKeys.filter((key) => key !== values.key))
  }
  if (statelessApi && result.tree?.metrics) {
    const previousMetrics = treeMetrics.get(algorithm) || {}
    const totals = Object.fromEntries(Object.entries(result.tree.metrics).map(([name, value]) => [
      name,
      value + (previousMetrics[name] || 0),
    ]))
    treeMetrics.set(algorithm, totals)
    result.tree.metrics = totals
  }
  if (result.treeId) treeIds.set(algorithm, result.treeId)
  return result
}

function algorithmLabel(algorithm) {
  return algorithm === 'red-black' ? 'Red-Black Tree' : algorithm === 'avl' ? 'AVL Tree' : 'Binary Search Tree'
}

const workloadIds = {
  'Random insertion': 'random',
  'Sorted insertion': 'sorted',
  'Reverse-sorted insertion': 'reverse-sorted',
  'Duplicate-containing workload': 'duplicates',
  random: 'random',
  sorted: 'sorted',
  'reverse-sorted': 'reverse-sorted',
  duplicates: 'duplicates',
}

async function readBenchmarkStream(response, onProgress) {
  if (!response.body) throw new Error('Engine API did not provide a benchmark result stream.')
  const reader = response.body.getReader()
  const decoder = new TextDecoder()
  let buffer = ''
  let result = null

  const processLine = (line) => {
    if (!line.trim()) return
    const record = JSON.parse(line)
    if (record.type === 'progress') {
      onProgress?.(record)
    } else if (record.type === 'result') {
      result = record.result
    } else if (record.type === 'error') {
      throw new Error(record.error || 'Benchmark failed in the C++ engine.')
    }
  }

  while (true) {
    const { done, value } = await reader.read()
    buffer += decoder.decode(value || new Uint8Array(), { stream: !done })
    const lines = buffer.split(/\r?\n/)
    buffer = lines.pop() || ''
    lines.forEach(processLine)
    if (done) break
  }
  if (buffer.trim()) processLine(buffer)
  if (!result) throw new Error('Engine benchmark stream ended without a result.')
  return result
}

export const engineService = {
  get isConnected() {
    return Boolean(apiBase)
  },

  getSession() {
    return currentSession
  },

  subscribeSession(listener) {
    sessionListeners.add(listener)
    return () => sessionListeners.delete(listener)
  },

  async getHealth() {
    if (!apiBase) return { status: 'demo', ok: false }
    const response = await apiRequest('/health')
    return response.json()
  },

  async getTree({ algorithm = 'red-black', exampleId } = {}) {
    if (!apiBase) {
      await delay(180)
      const tree = { ...demoTree, nodes: [...demoTree.nodes], edges: [...demoTree.edges], source: 'demo', nodeCount: demoTree.nodes.length, height: 4 }
      publishSession(tree, algorithm)
      return tree
    }

    const example = exampleId ? getTreeExample(exampleId) : null
    if (exampleId && (!example || example.algorithm !== algorithm)) {
      throw new Error('The selected starter tree does not match the active algorithm.')
    }
    const created = await createEngineTree(algorithm, example?.keys || [])
    const tree = layoutSnapshot(created)
    publishSession(tree, algorithm)
    return tree
  },

  async operate({ action, key, algorithm }) {
    if (!apiBase) {
      await delay(240)
      const nodeExists = demoTree.nodes.some((node) => node.id === Number(key))
      const message = action === 'search'
        ? (nodeExists ? `Found ${key} in the demo tree.` : `${key} was not found in the demo tree.`)
        : action === 'insert'
          ? `Insert ${key} received. The fixed demo snapshot is unchanged; connect the C++ engine to apply it.`
          : action === 'delete'
            ? `Delete ${key} received. The fixed demo snapshot is unchanged; connect the C++ engine to apply it.`
            : `${action} request sent to the demo engine.`
      return {
        message,
        found: action === 'search' ? nodeExists : undefined,
        highlighted: action === 'search' && nodeExists ? Number(key) : null,
        tree: { ...demoTree, nodes: [...demoTree.nodes], edges: [...demoTree.edges], source: 'demo' },
        algorithm,
      }
    }

    const result = await treeCommand(algorithm, action, { key })
    const found = result.found
    const message = action === 'search'
      ? (found ? `Found ${key} in the ${algorithmLabel(algorithm)}.` : `${key} was not found in the ${algorithmLabel(algorithm)}.`)
      : action === 'insert'
        ? (result.inserted ? `Inserted ${key} into the ${algorithmLabel(algorithm)}.` : `${key} already exists; duplicate keys are rejected.`)
        : (result.removed ? `Deleted ${key} from the ${algorithmLabel(algorithm)}.` : `${key} is not in the ${algorithmLabel(algorithm)}.`)
    const tree = layoutSnapshot(result.tree)
    publishSession(tree, algorithm)
    return {
      message,
      inserted: result.inserted,
      removed: result.removed,
      found,
      highlighted: action === 'search' && found ? Number(key) : null,
      tree,
      metrics: result.tree.metrics,
      algorithm,
      source: 'engine',
    }
  },

  async query({ query, key, from, to, algorithm }) {
    if (!apiBase) {
      await delay(220)
      const samples = {
        predecessor: Number(key) === 42 ? '36' : null,
        successor: Number(key) === 42 ? '51' : null,
        range: Number(from) === 23 && Number(to) === 68 ? '[23, 28, 31, 36, 42, 51, 56, 61, 68]' : null,
        inorder: '[7, 11, 18, 23, 28, 31, 36, 42, 51, 56, 61, 68, 75, 81, 89]',
        'level-order': '[42, 23, 68, 11, 31, 56, 81, 7, 18, 28, 36, 51, 61, 75, 89]',
        minimum: '7',
        maximum: '89',
      }
      const value = samples[query]
      const answer = value
        ? `${query} sample: ${value}`
        : 'No canned answer for these inputs. Connect the C++ engine to compute this query.'
      return { message: answer, query, algorithm, source: 'demo' }
    }

    const actionByQuery = {
      minimum: 'findMin',
      maximum: 'findMax',
      predecessor: 'predecessor',
      successor: 'successor',
      range: 'range',
      inorder: 'inorder',
      'level-order': 'level-order',
    }
    const action = actionByQuery[query]
    if (!action) throw new Error(`Unsupported tree query: ${query}.`)
    const values = query === 'range'
      ? { from, to }
      : ['predecessor', 'successor'].includes(query) ? { key } : {}
    const result = await treeCommand(algorithm, action, values)
    const value = Object.hasOwn(result, 'key')
      ? result.key
      : Object.hasOwn(result, 'keys') ? result.keys : result.height
    const message = value === null || value === undefined
      ? `No ${query === 'minimum' ? 'minimum' : query === 'maximum' ? 'maximum' : query} exists in the empty tree.`
      : `${query} result: ${Array.isArray(value) ? JSON.stringify(value) : value}`
    if (result.tree) publishSession(layoutSnapshot(result.tree), algorithm)
    return {
      message,
      query,
      value,
      tree: result.tree ? layoutSnapshot(result.tree) : undefined,
      algorithm,
      source: 'engine',
    }
  },

  async runBenchmark({ algorithm, workload, size, onProgress }) {
    if (!apiBase) {
      await delay(Math.min(2200, 500 + Number(size) / 100))
      return {
        source: 'demo',
        algorithm,
        workload,
        size: Number(size),
        status: 'not-connected',
        message: 'Benchmark execution requires the C++ engine API. No measurements were generated.',
      }
    }

    const response = await apiRequest('/benchmarks', {
      method: 'POST',
      body: JSON.stringify({
        algorithm,
        workload: workloadIds[workload] || workload,
        datasetSize: Number(size),
      }),
    })
    const result = await readBenchmarkStream(response, onProgress)
    const durations = result.durationsNanoseconds || {}
    return {
      ...result,
      source: 'engine',
      size: result.datasetSize,
      totalDurationNanoseconds: durations.total,
      insertionDurationNanoseconds: durations.insertions,
      successfulSearchDurationNanoseconds: durations.successfulSearches,
      unsuccessfulSearchDurationNanoseconds: durations.unsuccessfulSearches,
      successfulDeletionDurationNanoseconds: durations.successfulDeletions,
      failedDeletionDurationNanoseconds: durations.failedDeletions,
    }
  },

  async validate({ algorithm }) {
    if (!apiBase) {
      await delay(250)
      return { algorithm, source: 'demo', status: 'not-connected', checks: [] }
    }

    const { treeId } = await ensureTree(algorithm)
    const response = await apiRequest(`/trees/${encodeURIComponent(treeId)}/operations`, {
      method: 'POST',
      body: JSON.stringify({
        action: 'validate',
        algorithm,
        ...(statelessApi ? { initialKeys: treeKeys.get(algorithm) || [] } : {}),
      }),
    })
    const result = (await response.json()).validation
    return { ...result, source: 'engine', status: result.valid ? 'valid' : 'invalid' }
  },
}
