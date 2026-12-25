import assert from 'node:assert/strict'
import { after, before, describe, it } from 'node:test'
import { createServer } from 'node:http'
import { createApp } from '../app.js'
import { EngineWorker } from '../engineWorker.js'

describe('TREEBENCH engine API', () => {
  let worker
  let server
  let baseUrl

  before(async () => {
    worker = new EngineWorker()
    server = createServer(createApp({ worker }))
    await new Promise((resolve, reject) => {
      server.once('error', reject)
      server.listen(0, '127.0.0.1', resolve)
    })
    baseUrl = `http://127.0.0.1:${server.address().port}`
  })

  after(async () => {
    await new Promise((resolve) => server.close(resolve))
    worker.shutdown()
  })

  it('reports readiness only after the C++ engine answers ping', async () => {
    const response = await fetch(`${baseUrl}/api/health`)
    assert.equal(response.status, 200)
    assert.deepEqual(await response.json(), { ok: true, engineRunning: true })
  })

  it('creates, mutates, snapshots, validates, and deletes a real C++ tree', async () => {
    const createdResponse = await fetch(`${baseUrl}/api/trees`, {
      method: 'POST',
      headers: { 'content-type': 'application/json' },
      body: JSON.stringify({ algorithm: 'avl' }),
    })
    assert.equal(createdResponse.status, 201)
    const created = await createdResponse.json()
    assert.equal(created.algorithm, 'avl')
    assert.equal(created.snapshot.nodes.length, 0)

    for (const key of [8, 3, 11]) {
      const response = await fetch(`${baseUrl}/api/trees/${created.treeId}/operations`, {
        method: 'POST',
        headers: { 'content-type': 'application/json' },
        body: JSON.stringify({ action: 'insert', key }),
      })
      assert.equal(response.status, 200)
      assert.equal((await response.json()).inserted, true)
    }

    const validationResponse = await fetch(`${baseUrl}/api/trees/${created.treeId}/operations`, {
      method: 'POST',
      headers: { 'content-type': 'application/json' },
      body: JSON.stringify({ action: 'validate' }),
    })
    const validation = await validationResponse.json()
    assert.equal(validation.validation.valid, true)

    const snapshotResponse = await fetch(`${baseUrl}/api/trees/${created.treeId}`)
    const snapshot = await snapshotResponse.json()
    assert.deepEqual(snapshot.snapshot.nodes.map((node) => node.key).sort((a, b) => a - b), [3, 8, 11])

    const deletedResponse = await fetch(`${baseUrl}/api/trees/${created.treeId}`, { method: 'DELETE' })
    assert.equal(deletedResponse.status, 200)
    const missingResponse = await fetch(`${baseUrl}/api/trees/${created.treeId}`)
    assert.equal(missingResponse.status, 404)
  })

  it('streams engine progress and measured benchmark results', async () => {
    const response = await fetch(`${baseUrl}/api/benchmarks`, {
      method: 'POST',
      headers: { 'content-type': 'application/json' },
      body: JSON.stringify({
        algorithm: 'red-black',
        workload: 'duplicates',
        datasetSize: 40,
        seed: 14,
        sampleCount: 3,
      }),
    })
    assert.equal(response.status, 200)
    assert.match(response.headers.get('content-type'), /application\/x-ndjson/)
    const records = (await response.text()).trim().split(/\r?\n/).map((line) => JSON.parse(line))
    assert.ok(records.some((record) => record.type === 'progress'))
    const result = records.find((record) => record.type === 'result')?.result
    assert.ok(result)
    assert.equal(result.uniqueKeyCount, 20)
    assert.equal(result.metrics.duplicateInsertionAttempts, 20)
    assert.equal(result.metrics.successfulSearches, 3)
  })

  it('rejects invalid API inputs before they reach the engine', async () => {
    const response = await fetch(`${baseUrl}/api/benchmarks`, {
      method: 'POST',
      headers: { 'content-type': 'application/json' },
      body: JSON.stringify({ algorithm: 'bst', workload: 'sorted', datasetSize: 200_001 }),
    })
    assert.equal(response.status, 400)
    assert.match((await response.json()).error, /datasetSize/)
  })
})
