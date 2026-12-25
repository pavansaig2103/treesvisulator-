import { existsSync, chmodSync } from 'node:fs'
import { spawnSync } from 'node:child_process'
import { resolve } from 'node:path'

function run(command, args, env = process.env) {
  const result = spawnSync(command, args, { stdio: 'inherit', env })
  if (result.error) throw result.error
  if (result.status !== 0) {
    throw new Error(`${command} exited with status ${result.status ?? 'unknown'}.`)
  }
}

const buildDirectory = resolve('core/vercel-build')
run('cmake', ['-S', 'core', '-B', buildDirectory, '-DBUILD_TESTING=OFF', '-DCMAKE_BUILD_TYPE=Release'])
run('cmake', ['--build', buildDirectory, '--config', 'Release'])

const binaryName = process.platform === 'win32' ? 'treebench_engine.exe' : 'treebench_engine'
const enginePath = resolve(buildDirectory, binaryName)
if (!existsSync(enginePath)) {
  throw new Error(`CMake completed without producing ${enginePath}.`)
}
if (process.platform !== 'win32') chmodSync(enginePath, 0o755)

run(process.execPath, ['node_modules/vite/bin/vite.js', 'build'], {
  ...process.env,
  VITE_ENGINE_API_URL: '/api',
  VITE_ENGINE_STATELESS_API: '1',
})
