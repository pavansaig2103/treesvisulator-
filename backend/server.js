import { createServer } from 'node:http'
import { createApp } from './app.js'
import { EngineWorker } from './engineWorker.js'

const worker = new EngineWorker()
const app = createApp({ worker })
const port = Number(process.env.PORT || 3001)
const server = createServer(app)

server.listen(port, '127.0.0.1', () => {
  console.log(`TREEBENCH API listening on http://127.0.0.1:${port}`)
})

function shutdown() {
  server.close()
  worker.shutdown()
}

process.once('SIGINT', shutdown)
process.once('SIGTERM', shutdown)
