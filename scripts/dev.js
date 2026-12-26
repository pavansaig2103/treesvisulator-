import { spawn } from 'node:child_process'
import { fileURLToPath } from 'node:url'

const apiPath = fileURLToPath(new URL('../backend/server.js', import.meta.url))
const vitePath = fileURLToPath(new URL('../node_modules/vite/bin/vite.js', import.meta.url))
const children = []
let stopping = false

function stop(exitCode) {
  if (stopping) return
  stopping = true
  process.exitCode = exitCode
  children.forEach((child) => {
    if (child.exitCode === null && !child.killed) child.kill()
  })
}

function startProcess(label, file, args, env = process.env) {
  const child = spawn(process.execPath, [file, ...args], { stdio: 'inherit', env })
  children.push(child)
  child.on('error', (error) => {
    child.spawnError = error
    console.error(`${label} could not start: ${error.message}`)
    stop(1)
  })
  child.on('exit', (code, signal) => {
    if (stopping) return
    console.error(`${label} exited unexpectedly (code ${code ?? 'unknown'}, signal ${signal ?? 'none'}).`)
    stop(code || 1)
  })
  return child
}

async function waitForEngine(apiProcess) {
  const deadline = Date.now() + 15_000
  let lastConnectionError

  while (Date.now() < deadline) {
    if (stopping) throw new Error('Development services stopped before the engine was ready.')
    if (apiProcess.spawnError) throw apiProcess.spawnError
    if (apiProcess.exitCode !== null) {
      throw new Error(`API server exited before becoming ready (code ${apiProcess.exitCode}).`)
    }

    let response
    try {
      response = await fetch('http://127.0.0.1:3001/api/health')
    } catch (error) {
      lastConnectionError = error
      await new Promise((resolve) => setTimeout(resolve, 250))
      continue
    }

    const result = await response.json()
    if (!response.ok || !result.ok) {
      throw new Error(result.error || `Engine health check failed with HTTP ${response.status}.`)
    }
    return
  }

  throw new Error(`C++ API did not become ready within 15 seconds${lastConnectionError ? `: ${lastConnectionError.message}` : '.'}`)
}

process.once('SIGINT', () => stop(0))
process.once('SIGTERM', () => stop(0))

try {
  const apiProcess = startProcess('API server', apiPath, [])
  await waitForEngine(apiProcess)
  if (stopping) process.exit(1)
  startProcess('Vite', vitePath, process.argv.slice(2), {
    ...process.env,
    VITE_ENGINE_API_URL: '/api',
  })
} catch (error) {
  console.error(`TREEBENCH development startup failed: ${error.message}`)
  stop(1)
}
