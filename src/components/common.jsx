import { motion } from 'framer-motion'
import { ArrowUpRight, LoaderCircle, Sparkles } from 'lucide-react'

export function GlassCard({ children, className = '', ...props }) {
  return <section className={`glass-card ${className}`} {...props}>{children}</section>
}

export function GlassPanel({ children, className = '', ...props }) {
  return <div className={`glass-panel ${className}`} {...props}>{children}</div>
}

export function GradientButton({ children, icon: Icon, variant = 'primary', className = '', ...props }) {
  return (
    <button className={`button button-${variant} ${className}`} {...props}>
      {Icon && <Icon size={16} strokeWidth={1.8} />}
      <span>{children}</span>
    </button>
  )
}

export function StatusBadge({ children, tone = 'neutral', dot = false }) {
  return <span className={`status-badge badge-${tone}`}>{dot && <i />}{children}</span>
}

export function MetricCard({ label, value, foot, icon: Icon, accent = false }) {
  return (
    <GlassCard className="metric-card">
      <div className="metric-top"><span>{label}</span><span className={`metric-icon ${accent ? 'metric-icon-accent' : ''}`}>{Icon && <Icon size={17} />}</span></div>
      <div className="metric-value">{value}</div>
      <div className="metric-foot">{foot}</div>
    </GlassCard>
  )
}

export function EmptyState({ icon: Icon = Sparkles, title, description, action }) {
  return <div className="empty-state"><span className="empty-icon"><Icon size={22} /></span><h3>{title}</h3><p>{description}</p>{action}</div>
}

export function LoadingState({ label = 'Working on it…' }) {
  return <div className="loading-state"><LoaderCircle className="spin" size={18} />{label}</div>
}

export function SectionHeading({ eyebrow, title, description, action }) {
  return <div className="section-heading"><div><div className="eyebrow">{eyebrow}</div><h1>{title}</h1>{description && <p>{description}</p>}</div>{action}</div>
}

export function PageMotion({ children }) {
  return <motion.div className="page-content" initial={{ opacity: 0, y: 8 }} animate={{ opacity: 1, y: 0 }} transition={{ duration: 0.26 }}>{children}</motion.div>
}

export function TextLink({ children, onClick }) {
  return <button className="text-link" onClick={onClick}>{children}<ArrowUpRight size={14} /></button>
}
