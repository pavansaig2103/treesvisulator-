import { useState } from 'react'
import { ArrowRight, ChartNoAxesCombined, CircleHelp, FlaskConical, Play, SlidersHorizontal } from 'lucide-react'
import { algorithms } from '../data/mockData'
import { engineService } from '../services/engineService'
import { GlassCard, GradientButton, LoadingState, SectionHeading, StatusBadge } from './common'
import { BenchmarkChart } from './charts'
import { saveBenchmarkResults } from '../services/benchmarkHistory'

const workloads = ['Random insertion', 'Sorted insertion', 'Reverse-sorted insertion', 'Duplicate-containing workload']
const sizes = [100, 1000, 10000, 50000, 200000]

function formatDuration(nanoseconds = 0) {
  const milliseconds = Number(nanoseconds) / 1_000_000
  return milliseconds < 1 ? `${(milliseconds * 1000).toFixed(1)} us` : `${milliseconds.toFixed(2)} ms`
}

export function BenchmarkLab({ notify }) {
  const [selected, setSelected] = useState(['bst', 'avl', 'red-black'])
  const [workload, setWorkload] = useState(workloads[0])
  const [size, setSize] = useState(1000)
  const [running, setRunning] = useState(false)
  const [result, setResult] = useState(null)
  const [progress, setProgress] = useState(null)
  const run = async () => {
    setRunning(true)
    setResult(null)
    setProgress(null)
    try {
      const outputs = await Promise.all(selected.map((algorithm) => engineService.runBenchmark({
        algorithm,
        workload,
        size,
        onProgress: (value) => setProgress({ ...value, algorithm }),
      })))
      setResult(outputs)
      if (outputs.some((output) => output.source === 'engine')) {
        try {
          saveBenchmarkResults({ results: outputs, workload, size })
          notify('Measured benchmark results received from the C++ engine and saved to Reports.')
        } catch (error) {
          notify(`Benchmark completed, but its history could not be saved: ${error.message}`, 'error')
        }
      } else {
        notify('No measurements were generated in demo mode.', 'error')
      }
    } catch (error) {
      notify(error.message || 'Benchmark request failed.', 'error')
    } finally {
      setRunning(false)
      setProgress(null)
    }
  }
  const measured = result?.filter((item) => item.source === 'engine') || []
  const heightChart = measured.length ? [{
    size: 'Final height',
    BST: measured.find((item) => item.algorithm === 'bst')?.finalTreeHeight,
    AVL: measured.find((item) => item.algorithm === 'avl')?.finalTreeHeight,
    'Red-Black': measured.find((item) => item.algorithm === 'red-black')?.finalTreeHeight,
  }] : []
  const bestBy = (valueFor) => measured.length
    ? [...measured].sort((left, right) => valueFor(left) - valueFor(right))[0]
    : null
  const bestTime = bestBy((item) => item.totalDurationNanoseconds)
  const bestComparisons = bestBy((item) => item.metrics.keyComparisons)
  const bestRotations = bestBy((item) => item.metrics.rotations)
  const bestHeight = bestBy((item) => item.finalTreeHeight)
  const hasMeasurements = measured.length > 0
  return (
    <div className="page-stack">
      <SectionHeading eyebrow="EXPERIMENTS / 02" title="Benchmark lab" description="Design controlled workloads and compare engine output." action={<StatusBadge tone={engineService.isConnected ? 'success' : 'warning'} dot>{engineService.isConnected ? 'C++ API enabled' : 'Engine not connected'}</StatusBadge>} />
      <div className="benchmark-layout">
        <GlassCard className="benchmark-config">
          <div className="config-heading"><span className="config-icon"><SlidersHorizontal size={17} /></span><div><h3>Experiment setup</h3><p>Configure your test parameters</p></div></div>
          <div className="config-section"><div className="config-label">ALGORITHMS <CircleHelp size={13} /></div><div className="algorithm-pills">{algorithms.map((item) => <button key={item.id} disabled={running} className={`algorithm-pill ${selected.includes(item.id) ? 'pill-selected' : ''}`} onClick={() => setSelected((current) => current.includes(item.id) ? current.filter((id) => id !== item.id) : [...current, item.id])}><span className="pill-dot" style={{ '--dot': item.color }} />{item.short}<span className="pill-check">{selected.includes(item.id) ? '✓' : '+'}</span></button>)}</div></div>
          <label className="config-section"><span className="config-label">WORKLOAD</span><select className="form-select" value={workload} disabled={running} onChange={(event) => setWorkload(event.target.value)}>{workloads.map((item) => <option key={item}>{item}</option>)}</select><span className="field-hint">Workload distribution directly influences tree shape.</span></label>
          <div className="config-section"><div className="config-label">DATASET SIZE</div><div className="size-options">{sizes.map((item) => <button disabled={running} className={size === item ? 'size-active' : ''} key={item} onClick={() => setSize(item)}>{item >= 1000 ? `${item / 1000}${item >= 100000 ? 'k' : 'k'}` : item}</button>)}</div><div className="field-hint">Up to 200,000 operations. Large runs may take longer.</div></div>
          <div className="config-summary"><div><span>ESTIMATED DATASET</span><b>{Number(size).toLocaleString()} keys</b></div><div><span>ALGORITHMS</span><b>{selected.length} selected</b></div></div>
          <GradientButton className="run-benchmark" icon={Play} disabled={running || selected.length === 0} onClick={run}>{running ? 'Running experiment…' : 'Run benchmark'}</GradientButton>
          {running && <LoadingState label={progress ? `${progress.algorithm} insertions · ${progress.completed.toLocaleString()} / ${progress.total.toLocaleString()}` : 'Waiting for engine response…'} />}
          {!engineService.isConnected && <div className="demo-warning"><span>!</span><p>Results require the C++ engine. Demo mode will not generate or imply real performance data.</p></div>}
        </GlassCard>
        <div className="benchmark-results">
          <GlassCard className="results-chart-card">
            <div className="results-title"><div><div className="eyebrow">EXPERIMENT OUTPUT</div><h3>Performance overview</h3></div><StatusBadge tone={hasMeasurements ? 'success' : 'muted'}>{hasMeasurements ? 'Measured by C++ engine' : 'Awaiting run'}</StatusBadge></div>
            {hasMeasurements
              ? <div className="measured-chart"><BenchmarkChart data={heightChart} type="bar" height={245} /><div className="table-scroll"><table className="data-table benchmark-result-table"><thead><tr><th>ALGORITHM</th><th>TIME</th><th>COMPARISONS</th><th>ROTATIONS</th><th>HEIGHT</th><th>SEARCH S / U</th><th>DELETE S / F</th></tr></thead><tbody>{measured.map((item) => <tr key={item.algorithm}><td>{algorithms.find((entry) => entry.id === item.algorithm)?.short || item.algorithm}</td><td>{formatDuration(item.totalDurationNanoseconds)}</td><td>{item.metrics.keyComparisons.toLocaleString()}</td><td>{item.metrics.rotations.toLocaleString()}</td><td>{item.finalTreeHeight}</td><td>{item.metrics.successfulSearches} / {item.metrics.unsuccessfulSearches}</td><td>{item.metrics.successfulDeletions} / {item.metrics.failedDeletions}</td></tr>)}</tbody></table></div><p className="chart-footnote">Actual engine output · {workload} · {Number(size).toLocaleString()} insertion attempts · search/delete samples are bounded.</p></div>
              : result
                ? <div className="benchmark-empty-result"><div className="result-mark"><ChartNoAxesCombined size={21} /></div><h3>Engine connection required</h3><p>{result[0]?.message}</p><span>{workload} · {Number(size).toLocaleString()} keys</span></div>
                : <div className="benchmark-chart-placeholder"><div className="chart-placeholder-line" /><div className="placeholder-label">TIME / COMPARISONS / TREE HEIGHT</div><div className="placeholder-legend"><span><i style={{ background: '#f6b6a6' }} />BST</span><span><i style={{ background: '#f58a62' }} />AVL</span><span><i style={{ background: '#e99aa8' }} />Red-Black</span></div><p>Run a benchmark to view engine measurements here.</p></div>}
          </GlassCard>
          <div className="result-metrics-grid">{[
            ['Execution time', bestTime ? formatDuration(bestTime.totalDurationNanoseconds) : '—', bestTime?.algorithm || 'No engine data'],
            ['Comparisons', bestComparisons ? bestComparisons.metrics.keyComparisons.toLocaleString() : '—', bestComparisons?.algorithm || 'No engine data'],
            ['Rotations', bestRotations ? bestRotations.metrics.rotations.toLocaleString() : '—', bestRotations?.algorithm || 'No engine data'],
            ['Final height', bestHeight ? bestHeight.finalTreeHeight : '—', bestHeight?.algorithm || 'No engine data'],
          ].map(([label, value, foot]) => <GlassCard className="result-metric" key={label}><span>{label}</span><b>{value}</b><small>{foot}</small></GlassCard>)}</div>
          <GlassCard className="workload-note"><div className="note-icon"><FlaskConical size={17} /></div><div><b>Benchmark, with context.</b><p>Workloads, dataset size, and engine version travel with each run so comparisons stay reproducible.</p></div><ArrowRight size={15} /></GlassCard>
        </div>
      </div>
    </div>
  )
}

export { workloads, sizes }
