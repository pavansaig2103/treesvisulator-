export const algorithms = [
  { id: 'bst', name: 'Binary Search Tree', short: 'BST', color: '#f6b6a6', description: 'Simple by design. Shape follows insertion order.' },
  { id: 'avl', name: 'AVL Tree', short: 'AVL', color: '#f58a62', description: 'Strictly balanced for consistently fast lookups.' },
  { id: 'red-black', name: 'Red–Black Tree', short: 'R-B', color: '#e99aa8', description: 'A pragmatic balance between speed and updates.' },
]

export const demoTree = {
  root: 42,
  nodes: [
    { id: 42, x: 50, y: 18, color: 'black' },
    { id: 23, x: 27, y: 43, color: 'red' },
    { id: 68, x: 73, y: 43, color: 'black' },
    { id: 11, x: 14, y: 70, color: 'black' },
    { id: 31, x: 37, y: 70, color: 'black' },
    { id: 56, x: 62, y: 70, color: 'red' },
    { id: 81, x: 87, y: 70, color: 'red' },
    { id: 7, x: 7, y: 93, color: 'red' },
    { id: 18, x: 21, y: 93, color: 'red' },
    { id: 28, x: 31, y: 93, color: 'red' },
    { id: 36, x: 43, y: 93, color: 'red' },
    { id: 51, x: 56, y: 93, color: 'black' },
    { id: 61, x: 68, y: 93, color: 'black' },
    { id: 75, x: 80, y: 93, color: 'black' },
    { id: 89, x: 94, y: 93, color: 'black' },
  ],
  edges: [[42, 23], [42, 68], [23, 11], [23, 31], [68, 56], [68, 81], [11, 7], [11, 18], [31, 28], [31, 36], [56, 51], [56, 61], [81, 75], [81, 89]],
}

export const dashboardMetrics = [
  { label: 'Operations run', value: '—', foot: 'Connect an engine to begin', icon: 'activity' },
  { label: 'Tree height', value: '—', foot: 'No active session', icon: 'git-branch' },
  { label: 'Comparisons', value: '—', foot: 'Awaiting first operation', icon: 'scan-search' },
  { label: 'Rotations', value: '—', foot: 'Engine output only', icon: 'rotate-cw' },
]

export const comparisonData = [
  { size: '100', BST: 13, AVL: 7, 'Red-Black': 8 },
  { size: '1k', BST: 19, AVL: 10, 'Red-Black': 12 },
  { size: '10k', BST: 25, AVL: 14, 'Red-Black': 16 },
  { size: '50k', BST: 30, AVL: 16, 'Red-Black': 18 },
  { size: '200k', BST: 35, AVL: 18, 'Red-Black': 20 },
]

export const demoBenchmark = {
  source: 'illustrative',
  workload: 'Random insertion',
  size: 1000,
  results: [
    { algorithm: 'BST', time: 0.0, comparisons: 0, rotations: 0, height: 0 },
    { algorithm: 'AVL', time: 0.0, comparisons: 0, rotations: 0, height: 0 },
    { algorithm: 'Red-Black', time: 0.0, comparisons: 0, rotations: 0, height: 0 },
  ],
}

export const validationChecks = {
  bst: ['Ordering property', 'Valid left subtree', 'Valid right subtree'],
  avl: ['BST ordering', 'Balance factor in range', 'Stored heights consistent'],
  'red-black': ['Root is black', 'Red nodes have black children', 'Equal black height', 'BST ordering', 'Valid parent-child links'],
}

export const navItems = [
  { id: 'overview', label: 'Overview', icon: 'layout-dashboard', group: 'WORKSPACE' },
  { id: 'visualizer', label: 'Tree visualizer', icon: 'git-branch', group: 'WORKSPACE' },
  { id: 'benchmark', label: 'Benchmark lab', icon: 'flask-conical', group: 'WORKSPACE' },
  { id: 'comparison', label: 'Compare algorithms', icon: 'chart-no-axes-combined', group: 'INSIGHTS' },
  { id: 'validation', label: 'Validation center', icon: 'shield-check', group: 'INSIGHTS' },
  { id: 'reports', label: 'Reports & results', icon: 'files', group: 'INSIGHTS' },
]
