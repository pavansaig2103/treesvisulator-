import { useEffect, useState } from 'react'
import { Activity, Bell, ChartNoAxesCombined, ChevronDown, Command, Files, FlaskConical, GitBranch, LayoutDashboard, Menu, PanelLeftClose, ShieldCheck, X } from 'lucide-react'
import { navItems } from '../data/mockData'
import { StatusBadge } from './common'
import { engineService } from '../services/engineService'

const navIcons = {
  'layout-dashboard': LayoutDashboard,
  'git-branch': GitBranch,
  'flask-conical': FlaskConical,
  'chart-no-axes-combined': ChartNoAxesCombined,
  'shield-check': ShieldCheck,
  files: Files,
}

export function NavigationSidebar({ page, onNavigate, open, onClose, engineStatus }) {
  const groups = [...new Set(navItems.map((item) => item.group))]
  return (
    <>
      {open && <button aria-label="Close navigation" className="mobile-scrim" onClick={onClose} />}
      <aside className={`sidebar ${open ? 'sidebar-open' : ''}`}>
        <div className="brand-row">
          <div className="brand-mark"><span /><span /><span /></div>
          <div className="brand-name">treebench<span>®</span><small>ENGINEERING SUITE</small></div>
          <button aria-label="Close navigation" className="icon-button sidebar-close" onClick={onClose}><X size={18} /></button>
        </div>
        <div className="workspace-switch"><div className="workspace-avatar">T</div><div><b>Treebench Studio</b><small>Personal workspace</small></div><ChevronDown size={15} /></div>
        <nav className="sidebar-nav">
          {groups.map((group) => (
            <div className="nav-group" key={group}>
              <div className="nav-group-label">{group}</div>
              {navItems.filter((item) => item.group === group).map((item) => {
                const Icon = navIcons[item.icon] || Activity
                return <button key={item.id} className={`nav-item ${page === item.id ? 'nav-active' : ''}`} onClick={() => { onNavigate(item.id); onClose() }}><Icon size={17} strokeWidth={1.8} /><span>{item.label}</span>{item.id === 'benchmark' && <i className="nav-new">NEW</i>}</button>
              })}
            </div>
          ))}
        </nav>
        <div className="sidebar-bottom">
          <div className={`engine-status engine-${engineStatus}`}><span className="status-light" /><div><b>Engine connection</b><small>{engineStatus === 'online' ? 'C++ service ready' : engineStatus === 'checking' ? 'Checking C++ service…' : engineStatus === 'offline' ? 'API is unreachable' : 'Using local demo data'}</small></div><StatusBadge tone={engineStatus === 'online' ? 'success' : 'muted'}>{engineStatus === 'online' ? 'Ready' : engineStatus === 'checking' ? 'Checking' : engineStatus === 'offline' ? 'Offline' : 'Demo'}</StatusBadge></div>
          <div className="sidebar-profile"><div className="profile-avatar">TB</div><div><b>Researcher</b><small>{engineStatus === 'online' ? 'C++ engine mode' : 'Local workspace'}</small></div><button className="icon-button"><ChevronDown size={15} /></button></div>
        </div>
      </aside>
    </>
  )
}

export function TopNavigation({ pageTitle, onMenu, onNavigate, engineStatus }) {
  const [search, setSearch] = useState('')
  const submitSearch = (event) => {
    event.preventDefault()
    const found = navItems.find((item) => item.label.toLowerCase().includes(search.toLowerCase()))
    if (found) onNavigate(found.id)
  }
  return (
    <header className="topbar">
      <div className="topbar-left"><button className="icon-button mobile-menu" onClick={onMenu} aria-label="Open navigation"><Menu size={19} /></button><span className="breadcrumb-muted">Workspace</span><span className="breadcrumb-slash">/</span><b>{pageTitle}</b></div>
      <div className="topbar-right">
        <form className="command-search" onSubmit={submitSearch}><Command size={15} /><input value={search} onChange={(event) => setSearch(event.target.value)} placeholder="Jump to…" aria-label="Jump to a page" /><kbd>⌘ K</kbd></form>
        <div className={`top-engine engine-${engineStatus}`}><span className="status-light" /> {engineStatus === 'online' ? 'Engine connected' : engineStatus === 'checking' ? 'Checking engine' : engineStatus === 'offline' ? 'Engine offline' : 'Demo mode'}</div>
        <button className="icon-button notification-button" aria-label="Notifications"><Bell size={18} /><i /></button>
        <div className="top-avatar">TB</div>
        <button className="icon-button hide-mobile" aria-label="Collapse sidebar"><PanelLeftClose size={17} /></button>
      </div>
    </header>
  )
}

export function AppLayout({ page, onNavigate, children, pageTitle }) {
  const [mobileOpen, setMobileOpen] = useState(false)
  const [engineStatus, setEngineStatus] = useState(engineService.isConnected ? 'checking' : 'demo')
  useEffect(() => {
    let active = true
    if (!engineService.isConnected) {
      setEngineStatus('demo')
      return () => { active = false }
    }
    engineService.getHealth()
      .then((health) => {
        if (active) setEngineStatus(health.engineRunning ? 'online' : 'offline')
      })
      .catch(() => {
        if (active) setEngineStatus('offline')
      })
    return () => { active = false }
  }, [])
  return <div className="app-shell"><NavigationSidebar page={page} onNavigate={onNavigate} open={mobileOpen} onClose={() => setMobileOpen(false)} engineStatus={engineStatus} /><div className="main-shell"><TopNavigation pageTitle={pageTitle} onMenu={() => setMobileOpen(true)} onNavigate={onNavigate} engineStatus={engineStatus} /><main className="main-content">{children}</main></div></div>
}
