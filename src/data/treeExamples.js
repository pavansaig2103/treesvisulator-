export const treeExamples = [
  {
    id: 'bst-balanced',
    algorithm: 'bst',
    label: 'Balanced sample',
    description: 'A symmetrical insertion order for a compact BST.',
    keys: [50, 25, 75, 12, 37, 62, 87, 6, 18, 31, 43, 56, 68, 81, 93],
  },
  {
    id: 'bst-offset',
    algorithm: 'bst',
    label: 'Offset branches',
    description: 'A second shape with a different root and branch spread.',
    keys: [42, 20, 68, 10, 31, 56, 82, 5, 15, 26, 37, 50, 61, 75, 90],
  },
  {
    id: 'avl-balanced',
    algorithm: 'avl',
    label: 'Balanced rotations',
    description: 'A rotation-friendly sequence that stays height-balanced.',
    keys: [8, 4, 12, 2, 6, 10, 14, 1, 3, 5, 7, 9, 11, 13, 15],
  },
  {
    id: 'avl-wide',
    algorithm: 'avl',
    label: 'Wide branches',
    description: 'A wider key range with the same AVL guarantees.',
    keys: [40, 20, 70, 10, 30, 60, 90, 5, 15, 25, 35, 50, 65, 80, 95],
  },
  {
    id: 'red-black-classic',
    algorithm: 'red-black',
    label: 'Classic balance',
    description: 'A compact set to inspect red–black coloring and links.',
    keys: [45, 20, 75, 10, 30, 60, 90, 5, 15, 25, 35, 55, 65, 85, 95],
  },
  {
    id: 'red-black-range',
    algorithm: 'red-black',
    label: 'Expanded range',
    description: 'A second colored tree with a broader key range.',
    keys: [64, 32, 96, 16, 48, 80, 112, 8, 24, 40, 56, 72, 88, 104, 120],
  },
]

export function getTreeExamples(algorithm) {
  return treeExamples.filter((example) => example.algorithm === algorithm)
}

export function getTreeExample(exampleId) {
  return treeExamples.find((example) => example.id === exampleId)
}
