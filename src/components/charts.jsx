import { Bar, BarChart, CartesianGrid, Cell, Legend, Line, LineChart, ResponsiveContainer, Tooltip, XAxis, YAxis } from 'recharts'

const COLORS = { BST: '#F7F1EA', AVL: '#d596a3', 'Red-Black': '#a93652' }

const tooltipStyle = {
  contentStyle: { background: 'rgba(42,31,46,.96)', border: '1px solid rgba(255,255,255,.14)', borderRadius: 12, color: '#fff', fontSize: 12 },
  labelStyle: { color: 'rgba(255,255,255,.65)' },
}

export function BenchmarkChart({ data, type = 'line', metric = 'height', height = 280 }) {
  const Chart = type === 'bar' ? BarChart : LineChart
  return (
    <div className="chart-wrap" style={{ height }}>
      <ResponsiveContainer width="100%" height="100%">
        <Chart data={data} margin={{ top: 12, right: 12, left: -18, bottom: 0 }}>
          <CartesianGrid stroke="rgba(255,255,255,.075)" vertical={false} />
          <XAxis dataKey="size" stroke="rgba(255,255,255,.38)" tickLine={false} axisLine={false} tick={{ fill: 'rgba(255,255,255,.55)', fontSize: 11 }} />
          <YAxis stroke="rgba(255,255,255,.38)" tickLine={false} axisLine={false} tick={{ fill: 'rgba(255,255,255,.55)', fontSize: 11 }} />
          <Tooltip {...tooltipStyle} />
          <Legend iconType="circle" wrapperStyle={{ color: 'rgba(255,255,255,.68)', fontSize: 11, paddingTop: 12 }} />
          {['BST', 'AVL', 'Red-Black'].map((name) => type === 'bar'
            ? <Bar key={name} dataKey={name} fill={COLORS[name]} radius={[4, 4, 0, 0]} maxBarSize={26} />
            : <Line key={name} type="monotone" dataKey={name} stroke={COLORS[name]} strokeWidth={2.5} dot={{ r: 3, fill: COLORS[name], strokeWidth: 0 }} activeDot={{ r: 5 }} />)}
        </Chart>
      </ResponsiveContainer>
    </div>
  )
}

export function MiniBars({ data, dataKey, color = '#f58a62' }) {
  return <div className="chart-wrap" style={{ height: 190 }}><ResponsiveContainer width="100%" height="100%"><BarChart data={data} margin={{ top: 10, right: 5, left: -20, bottom: 0 }}><CartesianGrid stroke="rgba(255,255,255,.07)" vertical={false} /><XAxis dataKey="name" stroke="rgba(255,255,255,.4)" tickLine={false} axisLine={false} tick={{ fill: 'rgba(255,255,255,.55)', fontSize: 10 }} /><YAxis stroke="rgba(255,255,255,.4)" tickLine={false} axisLine={false} tick={{ fill: 'rgba(255,255,255,.5)', fontSize: 10 }} /><Tooltip {...tooltipStyle} /><Bar dataKey={dataKey} fill={color} radius={[4, 4, 0, 0]}>{data.map((entry, index) => <Cell key={entry.name || index} fill={entry.color || color} />)}</Bar></BarChart></ResponsiveContainer></div>
}
