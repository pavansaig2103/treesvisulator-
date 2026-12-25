import { spawn } from 'node:child_process'
import { randomUUID } from 'node:crypto'
import { createInterface } from 'node:readline'
import { resolve } from 'node:path'
import { fileURLToPath } from 'node:url'

const executableSuffix = process.platform === 'win32' ? '.exe' : ''
const enginePath = process.env.TREEBENCH_ENGINE_PATH || (
  process.env.VERCEL
    ? `../core/vercel-build/treebench_engine${executableSuffix}`
    : `../core/build/treebench_engine${executableSuffix}`
)
const defaultEnginePath = resolve(fileURLToPath(new URL('.', import.meta.url)), enginePath)

export class EngineRequestError extends Error {
  constructor(message) {
    super(message)
    this.name = 'EngineRequestError'
    this.status = message.startsWith('Unknown treeId:') ? 404 : 400
  }
}

export class EngineWorker {
  constructor({ executablePath = process.env.TREEBENCH_ENGINE_PATH || defaultEnginePath, timeoutMs = 600_000 } = {}) {
    this.executablePath = executablePath
    this.timeoutMs = timeoutMs
    this.child = null
    this.pending = new Map()
  }

  get isRunning() {
    return Boolean(this.child && this.child.exitCode === null && !this.child.killed)
  }

  start() {
    if (this.child && this.child.exitCode === null && !this.child.killed) {
      return this.child
    }

    const child = spawn(this.executablePath, [], { stdio: ['pipe', 'pipe', 'pipe'] })
    this.child = child
    const lines = createInterface({ input: child.stdout })
    lines.on('line', (line) => this.handleLine(line, child))
    child.stderr.on('data', (chunk) => {
      process.stderr.write(`[treebench_engine] ${chunk}`)
    })
    child.on('error', (error) => {
      this.failAll(new Error(`Could not start the C++ engine at ${this.executablePath}: ${error.message}`))
      if (this.child === child) this.child = null
    })
    child.on('close', (code, signal) => {
      this.failAll(new Error(`C++ engine exited (code ${code ?? 'unknown'}, signal ${signal ?? 'none'}).`))
      if (this.child === child) this.child = null
    })
    return child
  }

  request(command, { onProgress } = {}) {
    const child = this.start()
    const requestId = randomUUID()
    const request = { ...command, requestId }

    return new Promise((resolve, reject) => {
      const timer = setTimeout(() => {
        this.pending.delete(requestId)
        reject(new Error(`C++ engine request timed out after ${this.timeoutMs} ms.`))
      }, this.timeoutMs)
      timer.unref?.()
      this.pending.set(requestId, { resolve, reject, onProgress, timer })
      child.stdin.write(`${JSON.stringify(request)}\n`, (error) => {
        if (error) this.rejectRequest(requestId, error)
      })
    })
  }

  handleLine(line, child) {
    let message
    try {
      message = JSON.parse(line)
    } catch (error) {
      process.stderr.write(`Invalid JSON from C++ engine: ${error.message}\n`)
      this.failAll(new Error('C++ engine returned malformed JSON.'))
      child.kill()
      return
    }

    const pending = this.pending.get(message.requestId)
    if (!pending) return

    if (message.type === 'progress') {
      try {
        pending.onProgress?.(message)
      } catch (error) {
        process.stderr.write(`Benchmark progress callback failed: ${error.message}\n`)
      }
      return
    }

    if (message.type !== 'response') {
      this.rejectRequest(message.requestId, new Error('C++ engine returned an unknown response type.'))
      return
    }

    clearTimeout(pending.timer)
    this.pending.delete(message.requestId)
    if (!message.ok) {
      pending.reject(new EngineRequestError(message.error || 'C++ engine request failed.'))
      return
    }
    pending.resolve(message)
  }

  rejectRequest(requestId, error) {
    const pending = this.pending.get(requestId)
    if (!pending) return
    clearTimeout(pending.timer)
    this.pending.delete(requestId)
    pending.reject(error)
  }

  failAll(error) {
    for (const [requestId, pending] of this.pending) {
      clearTimeout(pending.timer)
      pending.reject(error)
      this.pending.delete(requestId)
    }
  }

  shutdown() {
    this.child?.stdin.end()
  }
}
