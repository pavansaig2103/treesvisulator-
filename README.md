# TREEBENCH

TREEBENCH is a React/Vite frontend for exploring and comparing self-balancing search trees.

The tree visualizer includes two saved 15-key starter examples for each of BST, AVL, and Red–Black Tree. The examples live in `src/data/treeExamples.js`; the C++ engine builds and validates their live visualizations.

## Run locally

```sh
npm install
npm run dev
```

## Run the C++ API and frontend together

Build the engine, start the API, then run Vite in a separate terminal:

```sh
cmake -S core -B core/build
cmake --build core/build
npm run server
npm run dev
```

Copy `.env.example` to `.env` to set `VITE_ENGINE_API_URL=/api` and route the UI to the API through the Vite dev proxy. The API listens on `127.0.0.1:3001`; set `TREEBENCH_ENGINE_PATH` if the compiled executable is elsewhere. For a separate frontend origin, configure `TREEBENCH_ALLOWED_ORIGINS`.

When `VITE_ENGINE_API_URL` is unset, the frontend intentionally remains in demo mode. Demo snapshots and illustrative comparison profiles live in `src/data/mockData.js`; benchmark and validation results are not presented as measured engine output in that mode.

## C++ core

The C++17 core provides a common `ITree` interface, Binary Search Tree, AVL Tree, Red–Black Tree, structural validation, deterministic workload generation, and measured benchmark execution. The `treebench_engine` executable exposes these through a persistent JSON Lines protocol. Express forwards HTTP operations and benchmark progress to the C++ process; frontend requests are isolated in `src/services/engineService.js`. No database is used: tree state lasts for the engine process lifetime and measured reports are stored locally in the browser.

Configure, build, and run all C++ tests from the repository root:

```sh
cmake -S core -B core/build
cmake --build core/build
ctest --test-dir core/build --output-on-failure
```

CMake fetches GoogleTest and nlohmann/json as needed. Sorted and reverse-sorted 200,000-key tree workloads run in separate CTest stress tests. Run the API integration tests with `npm run test:backend`; run the frontend production build with `npm run build`.

The engine reads one JSON request per line and emits one JSON response per line. Tree state remains available by `treeId` until it is destroyed or the process exits. For example:

```json
{"command":"create","treeId":"lab-1","algorithm":"avl"}
{"command":"insert","treeId":"lab-1","key":8}
{"command":"insert","treeId":"lab-1","key":3}
{"command":"inorder","treeId":"lab-1"}
{"command":"validate","treeId":"lab-1"}
```

Supported commands include tree creation/destruction, insert/search/remove, extrema, predecessor/successor, range queries, traversals, height, metrics/reset, snapshots, validation, and benchmark runs. Benchmark runs emit progress records followed by a measured result. Supported algorithm names are `bst`, `avl`, and `red-black`; workload names are `random`, `sorted`, `reverse-sorted`, and `duplicates`. Benchmark search/deletion counts use a configurable `sampleCount` (default 128) to keep highly skewed large-tree workloads bounded; insertion attempts use the full requested dataset size. Timings exclude workload generation and deletion-tree setup.

## Deploy to Vercel

Import the repository into Vercel and use the included `vercel.json` settings. The `vercel-build` script uses the project-local `cmake-runtime` package, compiles the C++17 engine with tests disabled, and builds the frontend with the same-origin `/api` endpoint enabled. The build environment must provide a C++17 compiler and make or an equivalent CMake generator. The API functions bundle and launch the Linux engine binary; tree mutations and queries use the single-segment `/api/operations` endpoint for Vercel routing compatibility.

Vercel functions are stateless and can restart between requests. In Vercel mode the browser sends its current keys with each tree action, and the API rebuilds and updates the tree in C++ during that request; the live tree resets to its selected starter example after a page reload. Benchmark reports remain in browser `localStorage`. Long benchmarks are subject to the function duration limit on your Vercel plan. For durable sessions or reliably long-running benchmarks, deploy the C++ API as a separate long-lived service and configure the frontend to use its URL.
