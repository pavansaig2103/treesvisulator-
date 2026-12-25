import { useEffect, useState } from 'react'
import { AlertCircle, ArrowDownToLine, ChartNoAxesCombined, Check, CircleHelp, Download, FileJson, FileSpreadsheet, Info, ShieldCheck } from 'lucide-react'
import { algorithms, comparisonData, validationChecks } from '../data/mockData'
import { engineService } from '../services/engineService'
import { GlassCard, GradientButton, LoadingState, SectionHeading, StatusBadge } from './common'
import { BenchmarkChart, MiniBars } from './charts'
import { readBenchmarkHistory, saveBenchmarkResults } from '../services/benchmarkHistory'

const comparisonWorkloads = [
  ['random', 'Random insertion'],
  ['sorted', 'Sorted insertion'],
  ['reverse-sorted', 'Reverse-sorted insertion'],
  ['duplicates', 'Duplicate-containing workload'],
]
const comparisonSizes = [100, 1000, 10000, 50000, 200000]
const metricOptions = [
  ['height', 'Final height'],
  ['comparisons', 'Key comparisons'],
  ['rotations', 'Rotations'],
  ['insertionTime', 'Insertion time (ns)'],
  ['searchTime', 'Successful search time (ns)'],
  ['deletionTime', 'Successful deletion time (ns)'],
]

export function Comparison({ notify }) {
  const [workload, setWorkload] = useState('random')
  const [size, setSize] = useState(1000)
  const [metric, setMetric] = useState('height')
  const [running, setRunning] = useState(false)
  const [progress, setProgress] = useState(null)
  const [results, setResults] = useState([])
  const measured = results.length === 3 && results.every((result) => result.source === 'engine')
  const chartData = measured
    ? [{
      size: `${Number(size).toLocaleString()} keys`,
      BST: metricValue(results.find((item) => item.algorithm === 'bst'), metric),
      AVL: metricValue(results.find((item) => item.algorithm === 'avl'), metric),
      'Red-Black': metricValue(results.find((item) => item.algorithm === 'red-black'), metric),
    }]
    : comparisonData

  async function runComparison() {
    setRunning(true)
    setResults([])
    try {
      const nextResults = await Promise.all(['bst', 'avl', 'red-black'].map((algorithm) =>
        engineService.runBenchmark({
          algorithm,
          workload,
          size,
          onProgress: (value) => setProgress({ ...value, algorithm }),
        })))
      const engineResults = nextResults.filter((item) => item.source === 'engine')
      if (engineResults.length) {
        setResults(engineResults)
        try {
          saveBenchmarkResults({ results: engineResults, workload, size })
          notify?.('Measured comparison saved from C++ engine output.')
        } catch (error) {
          notify?.(`Comparison completed, but its history could not be saved: ${error.message}`, 'error')
        }
      } else {
        setResults(nextResults)
        notify?.('No measurements were generated in demo mode.', 'error')
      }
    } catch (error) {
      notify?.(error.message || 'Comparison benchmark failed.', 'error')
    } finally {
      setRunning(false)
      setProgress(null)
    }
  }

  return (
    <div className="page-stack">
      <SectionHeading eyebrow="INSIGHTS / 03" title="Compare algorithms" description="Understand the trade-offs between structure and speed." action={<StatusBadge tone={measured ? 'success' : 'warning'} dot>{measured ? 'Measured engine output' : 'Illustrative data'}</StatusBadge>} />
      <GlassCard className="compare-intro"><div className="compare-intro-copy"><span className="eyebrow">THE BIG PICTURE</span><h2>Balance is a trade-off,<br /><em>not a free lunch.</em></h2><p>AVL trees favor stricter balance. Red–Black trees trade a little height for fewer structural adjustments. Plain BSTs depend on the shape of their input.</p></div><div className="compare-callout"><span className="callout-icon"><Info size={17} /></span><b>{measured ? 'Measured workload' : 'About this view'}</b><p>{measured ? `${comparisonWorkloads.find(([value]) => value === workload)?.[1]} · ${Number(size).toLocaleString()} insertion attempts. Timings come from this C++ engine run.` : 'Chart values are illustrative complexity shapes, not measured engine output.'}</p></div></GlassCard>
      <div className="insight-grid">
        <GlassCard className="chart-card comparison-chart"><div className="card-heading"><div><h3>{metricOptions.find(([value]) => value === metric)?.[1]} comparison</h3><p>{measured ? 'Measured values for selected workload' : 'Illustrative profile · run a comparison for measured values'}</p></div><div className="comparison-controls"><select className="compact-select" aria-label="Metric" value={metric} onChange={(event) => setMetric(event.target.value)}>{metricOptions.map(([value, label]) => <option key={value} value={value}>{label}</option>)}</select><select className="compact-select" aria-label="Workload" disabled={running} value={workload} onChange={(event) => { setWorkload(event.target.value); setResults([]) }}>{comparisonWorkloads.map(([value, label]) => <option key={value} value={value}>{label}</option>)}</select><select className="compact-select" aria-label="Dataset size" disabled={running} value={size} onChange={(event) => { setSize(Number(event.target.value)); setResults([]) }}>{comparisonSizes.map((value) => <option key={value} value={value}>{value.toLocaleString()} keys</option>)}</select></div></div><BenchmarkChart data={chartData} type="bar" metric={metric} height={260} /><div className="comparison-run-row"><GradientButton icon={ChartNoAxesCombined} disabled={!engineService.isConnected || running} onClick={runComparison}>{running ? 'Comparing…' : 'Run measured comparison'}</GradientButton>{running && <LoadingState label={progress ? `${progress.algorithm} · ${progress.completed.toLocaleString()} / ${progress.total.toLocaleString()}` : 'Running C++ workloads…'} />}</div><div className="chart-footnote"><Info size={13} />{measured ? 'Actual engine output — results are also available in Reports.' : 'Illustrative values only — demo profiles are not benchmark measurements.'}</div></GlassCard>
        <GlassCard className="chart-card"><div className="card-heading"><div><h3>Trade-off snapshot</h3><p>How each structure balances operations</p></div></div><div className="tradeoff-list">{algorithms.map((item) => <div className="tradeoff-row" key={item.id}><span className="tradeoff-dot" style={{ '--dot': item.color }} /><div><b>{item.short}</b><small>{item.description}</small></div><span className="tradeoff-tag">{item.id === 'bst' ? 'Input-sensitive' : item.id === 'avl' ? 'Search-optimized' : 'Update-friendly'}</span></div>)}</div></GlassCard>
      </div>
      {measured && <GlassCard className="comparison-table-card"><div className="card-heading"><div><h3>Measured operation profile</h3><p>Nanosecond timings and counters from the selected C++ workload</p></div></div><div className="table-scroll"><table className="data-table benchmark-result-table"><thead><tr><th>ALGORITHM</th><th>INSERT (NS)</th><th>SEARCH (NS)</th><th>DELETE (NS)</th><th>COMPARISONS</th><th>ROTATIONS</th><th>HEIGHT</th></tr></thead><tbody>{results.map((item) => <tr key={item.algorithm}><td>{algorithms.find((entry) => entry.id === item.algorithm)?.short || item.algorithm}</td><td>{item.insertionDurationNanoseconds.toLocaleString()}</td><td>{item.successfulSearchDurationNanoseconds.toLocaleString()}</td><td>{item.successfulDeletionDurationNanoseconds.toLocaleString()}</td><td>{item.metrics.keyComparisons.toLocaleString()}</td><td>{item.metrics.rotations.toLocaleString()}</td><td>{item.finalTreeHeight}</td></tr>)}</tbody></table></div></GlassCard>}
      <GlassCard className="comparison-table-card"><div className="card-heading"><div><h3>Algorithm characteristics</h3><p>Qualitative properties, independent of benchmark run</p></div><CircleHelp size={16} /></div><div className="table-scroll"><table className="data-table"><thead><tr><th>ALGORITHM</th><th>WORST-CASE HEIGHT</th><th>SEARCH</th><th>INSERT / DELETE</th><th>REBALANCING</th></tr></thead><tbody><tr><td><span className="table-algorithm"><i style={{ background: '#f6b6a6' }} />Binary Search Tree</span></td><td>O(n)</td><td>O(h)</td><td>O(h)</td><td>None</td></tr><tr><td><span className="table-algorithm"><i style={{ background: '#f58a62' }} />AVL Tree</span></td><td>O(log n)</td><td>O(log n)</td><td>O(log n)</td><td>Rotations</td></tr><tr><td><span className="table-algorithm"><i style={{ background: '#e99aa8' }} />Red–Black Tree</span></td><td>O(log n)</td><td>O(log n)</td><td>O(log n)</td><td>Rotations + recoloring</td></tr></tbody></table></div><div className="table-note">h represents the height of the tree. Complexity bounds are theoretical; actual timings depend on implementation and workload.</div></GlassCard>
    </div>
  )
}

function metricValue(result, metric) {
  if (!result) return undefined
  const values = {
    height: result.finalTreeHeight,
    comparisons: result.metrics.keyComparisons,
    rotations: result.metrics.rotations,
    insertionTime: result.insertionDurationNanoseconds,
    searchTime: result.successfulSearchDurationNanoseconds,
    deletionTime: result.successfulDeletionDurationNanoseconds,
  }
  return values[metric]
}

export function Validation({ notify }) {
  const [algorithm, setAlgorithm] = useState('bst')
  const [loading, setLoading] = useState(false)
  const [result, setResult] = useState(null)
  const current = algorithms.find((item) => item.id === algorithm)
  const validate = async () => {
    setLoading(true)
    setResult(null)
    try {
      const response = await engineService.validate({ algorithm })
      setResult(response)
      notify(response.source === 'engine'
        ? response.valid ? `${current.name} structural validation passed.` : `${current.name} validation found structural issues.`
        : 'Validation requires the connected C++ engine.',
      response.source === 'engine' && response.valid ? 'success' : 'error')
    } catch (error) {
      notify(error.message || 'Validation request failed.', 'error')
    } finally {
      setLoading(false)
    }
  }
  return (
    <div className="page-stack">
      <SectionHeading eyebrow="INTEGRITY / 04" title="Validation center" description="Check structural invariants directly against the engine." action={<StatusBadge tone={engineService.isConnected ? 'success' : 'warning'} dot>{engineService.isConnected ? 'C++ API enabled' : 'Engine not connected'}</StatusBadge>} />
      <div className="validation-layout">
        <GlassCard className="validation-config"><div className="config-icon validation-icon"><ShieldCheck size={18} /></div><h3>Choose a structure</h3><p>Validation checks are implemented by the C++ engine.</p><div className="validation-algorithms">{algorithms.map((item) => <button key={item.id} className={item.id === algorithm ? 'validation-selected' : ''} onClick={() => { setAlgorithm(item.id); setResult(null) }}><span className="pill-dot" style={{ '--dot': item.color }} /><span><b>{item.name}</b><small>{item.short} invariants</small></span>{item.id === algorithm && <Check size={16} />}</button>)}</div><GradientButton icon={ShieldCheck} onClick={validate} disabled={loading}>{loading ? 'Checking…' : 'Validate structure'}</GradientButton></GlassCard>
        <GlassCard className="validation-results"><div className="results-title"><div><div className="eyebrow">STRUCTURAL INTEGRITY</div><h3>{current.name} checks</h3></div><StatusBadge tone={result?.valid ? 'success' : result?.status === 'invalid' ? 'error' : 'muted'}>{result?.source === 'engine' ? result.valid ? 'All invariants pass' : 'Validation failed' : 'Not evaluated'}</StatusBadge></div><div className="validation-list">{validationChecks[algorithm].map((item, index) => <div className="validation-check" key={item}><span className={result?.source === 'engine' ? result.valid ? 'check-pass' : 'check-review' : 'check-pending'}>{result?.source === 'engine' ? result.valid ? <Check size={12} /> : <AlertCircle size={12} /> : <span />}</span><div><b>{item}</b><small>{algorithm === 'bst' ? 'Confirm node ordering constraints hold across all descendants.' : algorithm === 'avl' ? ['Confirm binary-search ordering at every node.', 'Check left/right subtree height difference.', 'Compare stored node heights to computed heights.'][index] : ['Check the root color invariant.', 'Check red nodes have black children.', 'Compare black-node counts along each path.', 'Confirm binary-search ordering at every node.', 'Verify parent links point to valid nodes.'][index]}</small></div><span className="check-state">{result?.source === 'engine' ? result.valid ? 'PASS' : 'REVIEW DETAILS' : 'PENDING'}</span></div>)}</div><div className={`validation-empty ${result?.source === 'engine' && result.valid ? 'validation-success' : ''}`}><AlertCircle size={17} /><span>{result?.source === 'engine' ? result.valid ? `${result.nodesChecked} nodes checked · height ${result.height}.` : result.errors.join(' · ') : 'Run validation after connecting an engine. No pass/fail state is assumed.'}</span></div></GlassCard>
      </div>
    </div>
  )
}

function downloadFile(filename, contents, type) {
  const blob = new Blob([contents], { type })
  const url = URL.createObjectURL(blob)
  const link = document.createElement('a')
  link.href = url
  link.download = filename
  link.style.display = 'none'
  document.body.appendChild(link)
  link.click()
  link.remove()
  window.setTimeout(() => URL.revokeObjectURL(url), 1000)
}

function groupBenchmarkRuns(runs) {
  const groups = new Map()
  runs.forEach((run) => {
    const group = groups.get(run.runId) || {
      id: run.runId,
      completedAt: run.completedAt,
      workload: run.workload,
      datasetSize: run.datasetSize,
      results: [],
    }
    group.results.push(run)
    groups.set(run.runId, group)
  })
  return [...groups.values()].sort((left, right) => right.completedAt.localeCompare(left.completedAt))
}

function reportMetric(run, metric) {
  if (metric === 'height') return run.finalTreeHeight
  if (metric === 'comparisons') return run.metrics.keyComparisons
  if (metric === 'rotations') return run.metrics.rotations
  return run.totalDurationNanoseconds / 1_000_000
}

function csvCell(value) {
  const text = String(value ?? '')
  return `"${text.replaceAll('"', '""')}"`
}

export function Reports() {
  const [runs, setRuns] = useState([])
  const [historyError, setHistoryError] = useState('')
  const [chartMetric, setChartMetric] = useState('height')
  useEffect(() => {
    try {
      setRuns(readBenchmarkHistory())
    } catch (error) {
      setHistoryError(error.message || 'Could not load saved benchmark history.')
    }
  }, [])
  const groups = groupBenchmarkRuns(runs)
  const datasets = new Set(runs.map((run) => `${run.workload}:${run.datasetSize}`))
  const historyChart = groups.slice(0, 10).reverse().map((group) => {
    const row = { size: `${Number(group.datasetSize).toLocaleString()} · ${group.workload}` }
    group.results.forEach((run) => {
      const label = run.algorithm === 'red-black' ? 'Red-Black' : run.algorithm.toUpperCase()
      row[label] = reportMetric(run, chartMetric)
    })
    return row
  })
  const latest = groups[0]
  const latestFastest = latest?.results.reduce((best, run) =>
    !best || run.totalDurationNanoseconds < best.totalDurationNanoseconds ? run : best, null)
  const latestShortest = latest?.results.reduce((best, run) =>
    !best || run.finalTreeHeight < best.finalTreeHeight ? run : best, null)
  const algorithmName = (algorithm) => algorithms.find((item) => item.id === algorithm)?.short || algorithm
  const exportJson = () => downloadFile(
    'treebench-report.json',
    JSON.stringify({
      source: 'C++ engine',
      exportedAt: new Date().toISOString(),
      runs,
    }, null, 2),
    'application/json',
  )
  const exportCsv = () => {
    const columns = [
      'completedAt', 'workload', 'datasetSize', 'uniqueKeyCount', 'algorithm',
      'totalDurationNanoseconds', 'insertionDurationNanoseconds',
      'successfulSearchDurationNanoseconds', 'unsuccessfulSearchDurationNanoseconds',
      'successfulDeletionDurationNanoseconds', 'failedDeletionDurationNanoseconds',
      'keyComparisons', 'rotations', 'successfulInsertions', 'duplicateInsertionAttempts',
      'successfulSearches', 'unsuccessfulSearches', 'successfulDeletions', 'failedDeletions',
      'finalTreeHeight', 'seed',
    ]
    const rows = runs.map((run) => [
      run.completedAt,
      run.workload,
      run.datasetSize,
      run.uniqueKeyCount,
      run.algorithm,
      run.totalDurationNanoseconds,
      run.insertionDurationNanoseconds,
      run.successfulSearchDurationNanoseconds,
      run.unsuccessfulSearchDurationNanoseconds,
      run.successfulDeletionDurationNanoseconds,
      run.failedDeletionDurationNanoseconds,
      run.metrics.keyComparisons,
      run.metrics.rotations,
      run.metrics.successfulInsertions,
      run.metrics.duplicateInsertionAttempts,
      run.metrics.successfulSearches,
      run.metrics.unsuccessfulSearches,
      run.metrics.successfulDeletions,
      run.metrics.failedDeletions,
      run.finalTreeHeight,
      run.seed,
    ])
    const csv = [columns, ...rows].map((row) => row.map(csvCell).join(',')).join('\r\n')
    downloadFile('treebench-report.csv', `${csv}\r\n`, 'text/csv')
  }
  const historySummary = latest
    ? `${latest.workload} (${Number(latest.datasetSize).toLocaleString()} insertion attempts): ${algorithmName(latestFastest.algorithm)} had the shortest measured total time (${(latestFastest.totalDurationNanoseconds / 1_000_000).toFixed(3)} ms); ${algorithmName(latestShortest.algorithm)} had the lowest final height (${latestShortest.finalTreeHeight}).`
    : 'No comparative findings yet. Run reproducible tests to build a concise summary from actual engine output.'
  return (
    <div className="page-stack">
      <SectionHeading eyebrow="RECORDS / 05" title="Reports & results" description="Review experiment history and export reproducible results." action={<StatusBadge tone={groups.length ? 'success' : 'muted'}>{groups.length} benchmark runs</StatusBadge>} />
      <GlassCard className="reports-hero"><div><span className="eyebrow">YOUR RESEARCH, READY TO SHARE</span><h2>Clear findings.<br /><em>Reproducible runs.</em></h2><p>Reports will include workload details, engine version, and algorithm metrics — all in one exportable record.</p></div><div className="export-actions"><GradientButton icon={FileSpreadsheet} variant="secondary" onClick={exportCsv}>Export CSV</GradientButton><GradientButton icon={FileJson} onClick={exportJson}>Export JSON</GradientButton></div><div className="report-orb" /></GlassCard>
      <div className="reports-metrics"><GlassCard className="report-stat"><span>BENCHMARK RUNS</span><b>{groups.length}</b><small>{runs.length} measured algorithm results</small></GlassCard><GlassCard className="report-stat"><span>LAST RUN</span><b>{latest ? new Date(latest.completedAt).toLocaleDateString() : '—'}</b><small>{latest ? new Date(latest.completedAt).toLocaleTimeString() : 'Awaiting engine output'}</small></GlassCard><GlassCard className="report-stat"><span>DATASETS TESTED</span><b>{datasets.size}</b><small>Unique workload and size pairs</small></GlassCard><GlassCard className="report-stat"><span>ENGINE STANDARD</span><b>C++17</b><small>Local measured output</small></GlassCard></div>
      <GlassCard className="report-history"><div className="card-heading"><div><h3>Benchmark history</h3><p>Saved locally in this browser · engine outputs only</p></div><button className="icon-button" aria-label="Download report" onClick={exportJson}><Download size={16} /></button></div>{historyError ? <div className="history-empty"><AlertCircle size={18} /><p>{historyError}</p></div> : groups.length ? <><div className="card-heading report-chart-heading"><div><h3>Measured performance</h3><p>Compare actual runs by dataset size and workload</p></div><select className="compact-select" value={chartMetric} onChange={(event) => setChartMetric(event.target.value)}><option value="height">Final height</option><option value="time">Total time (ms)</option><option value="comparisons">Key comparisons</option><option value="rotations">Rotations</option></select></div><BenchmarkChart data={historyChart} type="line" height={245} /><div className="table-scroll"><table className="data-table report-history-table"><thead><tr><th>RUN</th><th>WORKLOAD</th><th>DATASET</th><th>ALGORITHM</th><th>TIME</th><th>COMPARISONS</th><th>ROTATIONS</th><th>HEIGHT</th></tr></thead><tbody>{runs.slice(0, 30).map((run) => <tr key={`${run.runId}-${run.algorithm}`}><td>{new Date(run.completedAt).toLocaleString()}</td><td>{run.workload}</td><td>{Number(run.datasetSize).toLocaleString()}</td><td>{algorithmName(run.algorithm)}</td><td>{(run.totalDurationNanoseconds / 1_000_000).toFixed(3)} ms</td><td>{run.metrics.keyComparisons.toLocaleString()}</td><td>{run.metrics.rotations.toLocaleString()}</td><td>{run.finalTreeHeight}</td></tr>)}</tbody></table></div></> : <div className="history-empty"><div className="history-empty-icon"><ArrowDownToLine size={19} /></div><h3>No benchmark history yet</h3><p>Run a benchmark comparison with the C++ engine to create your first report.</p><span className="history-notice"><Info size={13} /> Demo mode does not store or invent benchmark results.</span></div>}</GlassCard>
      <div className="summary-strip"><span className="summary-icon"><Info size={16} /></span><div><b>Latest measured comparison</b><p>{historySummary}</p></div><span className="summary-muted">{latest ? 'ENGINE OUTPUT' : 'NOT ENOUGH DATA'}</span></div>
    </div>
  )
}
