import { useEffect, useMemo, useState } from 'react'
import { ArrowDownWideNarrow, ArrowUpWideNarrow, CircleHelp, Clock3, CornerDownRight, Layers, Plus, RotateCcw, Search, Trash2 } from 'lucide-react'
import { algorithms, demoTree } from '../data/mockData'
import { getTreeExamples, getTreeExample } from '../data/treeExamples'
import { engineService } from '../services/engineService'
import { GlassCard, GradientButton, LoadingState, SectionHeading, StatusBadge } from './common'

const actionItems = [
  { id: 'insert', label: 'Insert', icon: Plus },
  { id: 'search', label: 'Search', icon: Search },
  { id: 'delete', label: 'Delete', icon: Trash2 },
]

function TreeCanvas({ tree, highlighted, algorithm }) {
  const nodes = tree ? tree.nodes : demoTree.nodes
  const edges = tree ? tree.edges : demoTree.edges
  const stageWidth = Math.max(nodes.length, 1) * 40
  const positions = useMemo(() => Object.fromEntries(nodes.map((node) => [node.id, node])), [nodes])
  const redBlack = algorithm === 'red-black'
  return (
    <div className="tree-canvas" role="img" aria-label={`Interactive ${algorithm} tree visualization`}>
      <div className="tree-scroll" aria-label="Scrollable tree structure">
        <div className="tree-stage" style={{ width: `${stageWidth}px` }}>
          <div className="canvas-grid" />
          <svg viewBox="0 0 100 112" preserveAspectRatio="none" className="tree-svg" aria-hidden="true">
            {edges.map(([parent, child]) => {
              const from = positions[parent]
              const to = positions[child]
              return from && to ? <line key={`${parent}-${child}`} x1={from.x} y1={from.y} x2={to.x} y2={to.y} className="tree-edge" /> : null
            })}
          </svg>
          {nodes.map((node) => <div key={node.id} className={`tree-node ${redBlack ? (node.color === 'red' ? 'node-red' : 'node-black') : algorithm === 'avl' ? 'node-avl' : 'node-bst'} ${highlighted === node.id ? 'node-highlight' : ''}`} style={{ left: `${node.x}%`, top: `${node.y / 112 * 100}%` }} title={`${node.id}${redBlack ? ` · ${node.color} node` : ''}`}>{node.id}</div>)}
          {nodes.length === 0 && <div className="tree-empty-label">Empty tree · insert a key to begin</div>}
        </div>
      </div>
      <div className="canvas-legend">{redBlack ? <><span><i className="legend-circle legend-black" />Black node</span><span><i className="legend-circle legend-red" />Red node</span></> : <span><i className={`legend-circle ${algorithm === 'avl' ? 'legend-avl' : 'legend-bst'}`} />{algorithm === 'avl' ? 'AVL node' : 'BST node'}</span>}</div>
      <div className="canvas-scale">{tree?.source === 'engine' ? `C++ ENGINE OUTPUT${tree.truncated ? ` · SHOWING ${nodes.length} OF ${tree.nodeCount}` : ''}` : tree?.source === 'demo' ? 'DEMO TREE · NOT ENGINE OUTPUT' : 'CONNECTING TO C++ ENGINE'}</div>
    </div>
  )
}

export function TreeLab({ notify }) {
  const [algorithm, setAlgorithm] = useState('red-black')
  const [exampleId, setExampleId] = useState('red-black-classic')
  const [action, setAction] = useState('insert')
  const [key, setKey] = useState('')
  const [tree, setTree] = useState(() => engineService.isConnected
    ? { nodes: [], edges: [], source: 'loading', nodeCount: 0, height: 0 }
    : { ...demoTree, source: 'demo', nodeCount: demoTree.nodes.length, height: 4 })
  const [highlighted, setHighlighted] = useState(null)
  const [busy, setBusy] = useState(false)
  const [query, setQuery] = useState('predecessor')
  const [queryKey, setQueryKey] = useState('42')
  const [rangeStart, setRangeStart] = useState('23')
  const [rangeEnd, setRangeEnd] = useState('68')
  const [log, setLog] = useState([{
    action: 'Session opened',
    detail: engineService.isConnected ? 'Connecting to the C++ engine…' : 'Demo snapshot loaded · no engine connected',
    time: 'now',
    tone: 'muted',
  }])
  const selectedAlgorithm = algorithms.find((item) => item.id === algorithm)
  const examples = getTreeExamples(algorithm)
  const selectedExample = getTreeExample(exampleId)

  useEffect(() => {
    let active = true
    setBusy(true)
    setTree(engineService.isConnected
      ? { nodes: [], edges: [], source: 'loading', nodeCount: 0, height: 0 }
      : { ...demoTree, nodes: [...demoTree.nodes], edges: [...demoTree.edges], source: 'demo', nodeCount: demoTree.nodes.length, height: 4 })
    engineService.getTree({ algorithm, exampleId })
      .then((nextTree) => {
        if (active) {
          setTree(nextTree)
          if (nextTree.source === 'engine' && selectedExample) {
            setLog((current) => [{
              action: `Loaded ${selectedExample.label}`,
              detail: `${selectedExample.keys.length} starter keys built by the C++ ${selectedAlgorithm.name}.`,
              time: new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' }),
              tone: 'muted',
            }, ...current].slice(0, 8))
          } else if (nextTree.source === 'engine') {
            setLog((current) => [{
              action: 'Custom tree ready',
              detail: `An empty ${selectedAlgorithm.name} is ready. Insert keys manually, then search or delete them.`,
              time: new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' }),
              tone: 'muted',
            }, ...current].slice(0, 8))
          }
        }
      })
      .catch((error) => {
        if (active) {
          setTree({ nodes: [], edges: [], source: 'error', nodeCount: 0, height: 0 })
          notify(error.message || 'Could not load the tree.', 'error')
        }
      })
      .finally(() => {
        if (active) setBusy(false)
      })
    return () => { active = false }
  }, [algorithm, exampleId])

  const execute = async (event) => {
    event.preventDefault()
    if (!key.trim() || !Number.isFinite(Number(key))) {
      notify('Enter a numeric key to continue.', 'error')
      return
    }
    setBusy(true)
    try {
      const result = await engineService.operate({ action, key: Number(key), algorithm })
      setTree(result.tree)
      setHighlighted(result.highlighted)
      setLog((current) => [{ action: `${action[0].toUpperCase()}${action.slice(1)} ${key}`, detail: result.message, time: new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' }), tone: action }, ...current].slice(0, 8))
      const failedOperation = (action === 'search' && !result.found) ||
        (action === 'insert' && result.inserted === false) ||
        (action === 'delete' && result.removed === false) ||
        (result.source === 'demo' && (action === 'insert' || action === 'delete'))
      notify(result.message, failedOperation ? 'error' : 'success')
      setKey('')
    } catch (error) {
      notify(error.message || 'Engine request failed.', 'error')
    } finally {
      setBusy(false)
    }
  }

  const quickAction = async (name) => {
    setBusy(true)
    try {
      const queryName = name === 'find minimum' ? 'minimum' : name === 'find maximum' ? 'maximum' : name === 'inorder traversal' ? 'inorder' : 'level-order'
      const result = await engineService.query({ query: queryName, algorithm })
      if (result.tree) setTree(result.tree)
      setLog((current) => [{ action: name, detail: result.message, time: new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' }), tone: 'muted' }, ...current].slice(0, 8))
      notify(result.message, 'success')
    } catch (error) {
      notify(error.message || 'Engine request failed.', 'error')
    } finally {
      setBusy(false)
    }
  }

  const runQuery = async (event) => {
    event.preventDefault()
    if (query === 'range' && (!Number.isFinite(Number(rangeStart)) || !Number.isFinite(Number(rangeEnd)) || Number(rangeStart) > Number(rangeEnd))) {
      notify('Enter a valid range with the lower bound first.', 'error')
      return
    }
    if (query !== 'range' && !Number.isFinite(Number(queryKey))) {
      notify('Enter a numeric key to continue.', 'error')
      return
    }
    setBusy(true)
    try {
      const result = await engineService.query({ query, key: Number(queryKey), from: Number(rangeStart), to: Number(rangeEnd), algorithm })
      if (result.tree) setTree(result.tree)
      setLog((current) => [{ action: `${query} query`, detail: result.message, time: new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' }), tone: 'muted' }, ...current].slice(0, 8))
      notify(result.message, result.message.startsWith('No canned') || result.value === null ? 'error' : 'success')
    } catch (error) {
      notify(error.message || 'Query request failed.', 'error')
    } finally {
      setBusy(false)
    }
  }

  return (
    <div className="page-stack">
      <SectionHeading eyebrow="TREE WORKSPACE / 01" title="Tree visualizer" description="Explore structure and send operations to your selected engine." action={<StatusBadge tone={tree?.source === 'engine' ? 'success' : tree?.source === 'error' ? 'error' : tree?.source === 'loading' ? 'muted' : 'warning'} dot>{tree?.source === 'engine' ? 'C++ engine connected' : tree?.source === 'error' ? 'Engine unavailable' : tree?.source === 'loading' ? 'Connecting…' : 'Demo snapshot'}</StatusBadge>} />
      <div className="visualizer-layout">
        <GlassCard className="visual-main">
          <div className="visual-toolbar">
            <div><div className="panel-title">Tree structure <CircleHelp size={14} /></div><div className="panel-subtitle">Load a starter example or create an empty tree for manual operations.</div></div>
            <label className="tree-algorithm-select"><span>ALGORITHM</span><select value={algorithm} onChange={(event) => { const nextAlgorithm = event.target.value; setAlgorithm(nextAlgorithm); setExampleId(getTreeExamples(nextAlgorithm)[0].id); setHighlighted(null) }}>{algorithms.map((item) => <option key={item.id} value={item.id}>{item.name}</option>)}</select></label>
          </div>
          <div className="example-picker" aria-label={`${selectedAlgorithm.name} starter examples`}>
            {examples.map((example, index) => <button key={example.id} type="button" className={`example-option ${exampleId === example.id ? 'example-option-active' : ''}`} onClick={() => { setExampleId(example.id); setHighlighted(null) }} disabled={busy}>
              <span className="example-option-number">0{index + 1}</span><span className="example-option-copy"><b>{example.label}</b><small>{example.keys.length} values · {example.description}</small></span>
              <span className="example-option-check">{exampleId === example.id ? 'Selected' : 'Load tree'}</span>
            </button>)}
            <button type="button" className={`example-option custom-example-option ${exampleId === null ? 'example-option-active' : ''}`} onClick={() => { setExampleId(null); setHighlighted(null) }} disabled={busy}>
              <span className="example-option-number">+</span><span className="example-option-copy"><b>Create your own</b><small>Start empty, then insert, find, and delete keys manually.</small></span>
              <span className="example-option-check">{exampleId === null ? 'Selected' : 'Start empty'}</span>
            </button>
          </div>
          <div className="tree-stats"><span><i className="stat-dot" />{tree?.nodeCount ?? tree?.nodes.length ?? 0} {tree?.nodeCount === 1 ? 'node' : 'nodes'}</span><span><Layers size={13} />Height {tree?.height ?? 0}</span><span><span className="color-square" style={{ background: selectedAlgorithm.color }} />{selectedAlgorithm.short} selected</span><span className="tree-muted">{tree?.source === 'engine' ? 'Live C++ tree' : tree?.source === 'loading' ? 'Building example…' : 'Illustrative only'}</span></div>
          <TreeCanvas tree={tree} highlighted={highlighted} algorithm={algorithm} />
          <div className="canvas-caption"><span>Each circle is a key in the tree</span><span>Scroll horizontally to inspect the full diagram</span></div>
        </GlassCard>
        <div className="visual-side">
          <GlassCard className="operation-card">
            <div className="panel-title">Run an operation</div><div className="panel-subtitle">Requests are routed through the engine service.</div>
            <div className="action-switch">{actionItems.map((item) => { const Icon = item.icon; return <button key={item.id} className={action === item.id ? 'action-active' : ''} onClick={() => setAction(item.id)}><Icon size={14} />{item.label}</button> })}</div>
            <form onSubmit={execute}><label className="field-label" htmlFor="tree-key">KEY VALUE</label><div className="input-row"><input id="tree-key" type="number" value={key} onChange={(event) => setKey(event.target.value)} placeholder="e.g. 42" /><GradientButton type="submit" icon={Plus} disabled={busy}>{busy ? 'Sending…' : 'Run'}</GradientButton></div></form>
            <div className="inline-info"><CircleHelp size={14} /><span>{tree?.source === 'engine' ? 'Insert, search, and delete run against the selected C++ tree.' : tree?.source === 'demo' ? 'Connect the C++ engine to load editable starter trees.' : 'Waiting for the C++ engine connection.'}</span></div>
            <div className="quick-actions"><span className="field-label">QUICK QUERIES</span><button onClick={() => quickAction('find minimum')}><ArrowDownWideNarrow size={14} />Minimum</button><button onClick={() => quickAction('find maximum')}><ArrowUpWideNarrow size={14} />Maximum</button><button onClick={() => quickAction('inorder traversal')}><CornerDownRight size={14} />Inorder</button><button onClick={() => quickAction('level-order traversal')}><Layers size={14} />Level order</button></div>
            <form className="query-form" onSubmit={runQuery}>
              <label className="field-label" htmlFor="query-kind">PREDECESSOR · SUCCESSOR · RANGE</label>
              <div className="query-controls">
                <select id="query-kind" value={query} onChange={(event) => setQuery(event.target.value)}><option value="predecessor">Predecessor</option><option value="successor">Successor</option><option value="range">Range query</option><option value="inorder">Inorder traversal</option><option value="level-order">Level-order traversal</option></select>
                {query === 'range' ? <><input aria-label="Range start" type="number" value={rangeStart} onChange={(event) => setRangeStart(event.target.value)} /><input aria-label="Range end" type="number" value={rangeEnd} onChange={(event) => setRangeEnd(event.target.value)} /></> : <input aria-label="Query key" type="number" value={queryKey} onChange={(event) => setQueryKey(event.target.value)} disabled={query === 'inorder' || query === 'level-order'} />}
                <button type="submit" aria-label="Run tree query" disabled={busy}><Search size={14} /></button>
              </div>
              <span className="field-hint">{tree?.source === 'engine' ? 'Queries run against the active C++ tree.' : tree?.source === 'demo' ? 'Responses are fixed demo fixtures; arbitrary queries require the engine.' : 'Queries are unavailable until a tree is loaded.'}</span>
            </form>
          </GlassCard>
          <GlassCard className="operation-log">
            <div className="log-header"><div><div className="panel-title">Operation log</div><div className="panel-subtitle">Most recent first</div></div><Clock3 size={15} /></div>
            {busy && <LoadingState label="Waiting for engine…" />}
            <div className="log-list">{log.map((entry, index) => <div className="log-entry" key={`${entry.time}-${index}`}><span className={`log-icon log-${entry.tone}`}><RotateCcw size={13} /></span><div><b>{entry.action}</b><small>{entry.detail}</small><time>{entry.time}</time></div></div>)}</div>
          </GlassCard>
        </div>
      </div>
    </div>
  )
}

export { TreeCanvas }
