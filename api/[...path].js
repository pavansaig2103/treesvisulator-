import { createApp } from '../backend/app.js'
import { EngineWorker } from '../backend/engineWorker.js'

const app = createApp({ worker: new EngineWorker() })

export default function handler(request, response) {
  return app(request, response)
}
