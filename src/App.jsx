import { useState } from 'react'
import { Activity, AlertCircle, Check, X } from 'lucide-react'
import { AppLayout } from './components/layout'
import { Dashboard } from './components/dashboard'
import { TreeLab } from './components/visualizer'
import { BenchmarkLab } from './components/benchmark'
import { Comparison, Reports, Validation } from './components/insights'
import { PageMotion } from './components/common'
import { navItems } from './data/mockData'
import { engineService } from './services/engineService'

export default function App() {
  const [page, setPage] = useState('overview')
  const [toast, setToast] = useState(null)
  const notify = (message, tone = 'success') => {
    setToast({ message, tone })
    window.setTimeout(() => setToast(null), 3500)
  }
  const pageTitle = navItems.find((item) => item.id === page)?.label || 'Overview'
  const content = {
    overview: <Dashboard onNavigate={setPage} />,
    visualizer: <TreeLab notify={notify} />,
    benchmark: <BenchmarkLab notify={notify} />,
    comparison: <Comparison notify={notify} />,
    validation: <Validation notify={notify} />,
    reports: <Reports />,
  }[page]

  return (
    <>
      <div className="ambient ambient-one" /><div className="ambient ambient-two" /><div className="ambient ambient-three" />
      <AppLayout page={page} pageTitle={pageTitle} onNavigate={setPage}><PageMotion key={page}>{content}</PageMotion></AppLayout>
      {toast && <div className={`toast toast-${toast.tone}`}><span>{toast.tone === 'error' ? <AlertCircle size={16} /> : <Check size={16} />}</span><p>{toast.message}</p><button aria-label="Dismiss notification" onClick={() => setToast(null)}><X size={15} /></button></div>}
      <div className="ambient-label"><Activity size={11} /> TREEBENCH · {engineService.isConnected ? 'C++ API MODE' : 'DEMO ENVIRONMENT'}</div>
    </>
  )
}
