import { useEffect, useState } from 'react'
import { Activity, ArrowRight, ArrowUpRight, BarChart3, ChevronRight, CircleHelp, GitBranch, MoveUpRight, RotateCw, ScanSearch, Sparkles, Trees } from 'lucide-react'
import { algorithms } from '../data/mockData'
import { GlassCard, GradientButton, MetricCard, SectionHeading, StatusBadge } from './common'
import { engineService } from '../services/engineService'

const metricIcons = { activity: Activity, 'git-branch': GitBranch, 'scan-search': ScanSearch, 'rotate-cw': RotateCw }

export function Dashboard({ onNavigate }) {
  const [session, setSession] = useState(engineService.getSession())
  useEffect(() => engineService.subscribeSession(setSession), [])
  const metrics = session.source === 'engine' && session.metrics
    ? [
      {
        label: 'Operations run',
        value: session.operationCount.toLocaleString(),
        foot: `${session.nodeCount} keys · ${session.algorithm}`,
        icon: 'activity',
      },
      { label: 'Tree height', value: session.height, foot: 'Current C++ tree state', icon: 'git-branch' },
      { label: 'Comparisons', value: session.metrics.keyComparisons.toLocaleString(), foot: 'Key comparisons', icon: 'scan-search' },
      { label: 'Rotations', value: session.metrics.rotations.toLocaleString(), foot: 'Primitive rotations', icon: 'rotate-cw' },
    ]
    : [
      { label: 'Operations run', value: '—', foot: 'No active engine tree', icon: 'activity' },
      { label: 'Tree height', value: '—', foot: 'No active session', icon: 'git-branch' },
      { label: 'Comparisons', value: '—', foot: 'Awaiting first operation', icon: 'scan-search' },
      { label: 'Rotations', value: '—', foot: 'Engine output only', icon: 'rotate-cw' },
    ]
  return (
    <div className="page-stack">
      <SectionHeading eyebrow="WEDNESDAY, DECEMBER 23" title="Good evening, researcher." description="A clearer view of how your trees perform." action={<StatusBadge tone="muted" dot>Local workspace</StatusBadge>} />
      <section className="hero-banner">
        <div className="hero-orb hero-orb-one" /><div className="hero-orb hero-orb-two" /><div className="hero-noise" />
        <div className="hero-copy">
          <div className="hero-kicker"><Sparkles size={13} /> TREE INTELLIGENCE, VISUALIZED</div>
          <h2>Make every<br /><em>comparison</em> count.</h2>
          <p>Explore the structures behind fast search. Visualize, benchmark, and understand how self-balancing trees behave.</p>
          <div className="hero-actions"><GradientButton icon={GitBranch} onClick={() => onNavigate('visualizer')}>Open TreeLab</GradientButton><button className="hero-secondary" onClick={() => onNavigate('benchmark')}>Explore benchmarks <ArrowRight size={15} /></button></div>
        </div>
        <div className="hero-visual" aria-hidden="true"><div className="hero-visual-glow" /><div className="hero-tree-line line-a" /><div className="hero-tree-line line-b" /><div className="hero-tree-line line-c" /><div className="hero-tree-line line-d" /><div className="hero-tree-line line-e" /><div className="hero-tree-line line-f" /><div className="hero-tree-node root">42</div><div className="hero-tree-node node-left">23</div><div className="hero-tree-node node-right">68</div><div className="hero-tree-node node-left-bottom">11</div><div className="hero-tree-node node-mid">31</div><div className="hero-tree-node node-right-mid">56</div><div className="hero-tree-node node-right-bottom">81</div><div className="floating-chip"><span className="status-light" />BALANCED BY DESIGN</div></div>
        <div className="hero-index">01 <span>/</span> TREEBENCH ENGINE</div>
      </section>
      <div className="metrics-grid">{metrics.map((metric) => <MetricCard key={metric.label} label={metric.label} value={metric.value} foot={metric.foot} icon={metricIcons[metric.icon]} />)}</div>
      <div className="home-grid">
        <GlassCard className="algorithm-section">
          <div className="card-heading"><div><div className="eyebrow">CHOOSE YOUR STRUCTURE</div><h3>Three trees. Different trade-offs.</h3></div><button className="quiet-link" onClick={() => onNavigate('comparison')}>Compare all <ChevronRight size={14} /></button></div>
          <div className="algorithm-grid">{algorithms.map((item, index) => <button className="algorithm-card" key={item.id} onClick={() => onNavigate('visualizer')}><div className="algorithm-card-top"><span className="algorithm-orb" style={{ '--orb': item.color }}><Trees size={17} /></span><span className="algorithm-number">0{index + 1}</span></div><h4>{item.name}</h4><p>{item.description}</p><span className="algorithm-learn">Open visualizer <ArrowUpRight size={13} /></span></button>)}</div>
        </GlassCard>
        <GlassCard className="quick-panel">
          <div className="eyebrow">YOUR WORKSPACE</div><h3>What would you like to explore?</h3>
          <button className="quick-row" onClick={() => onNavigate('visualizer')}><span className="quick-icon"><GitBranch size={17} /></span><span><b>Visualize a tree</b><small>Inspect nodes, operations & structure</small></span><MoveUpRight size={15} /></button>
          <button className="quick-row" onClick={() => onNavigate('benchmark')}><span className="quick-icon quick-orange"><BarChart3 size={17} /></span><span><b>Run a benchmark</b><small>Measure workloads at scale</small></span><MoveUpRight size={15} /></button>
          <button className="quick-row" onClick={() => onNavigate('comparison')}><span className="quick-icon quick-pink"><CircleHelp size={17} /></span><span><b>Compare algorithms</b><small>Understand the trade-offs</small></span><MoveUpRight size={15} /></button>
          <div className="quick-note"><span className="note-symbol">i</span>{engineService.isConnected ? 'C++ engine mode is enabled. Open TreeLab to create or continue a measured tree session.' : 'Demo mode is active. Connect the C++ engine to generate real measurements.'}</div>
        </GlassCard>
      </div>
      <div className="home-footer"><span><span className="footer-dot" />{engineService.isConnected ? 'C++ ENGINE MODE' : 'DEMO MODE'}</span><span>TREEBENCH · COMPARATIVE SELF-BALANCING SEARCH</span></div>
    </div>
  )
}
