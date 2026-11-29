// 杂项与未归类路由
export const miscRoutes = [
  {
    path: '/KnownledgeMap',
    name: 'd3js',
    component: () => import('../views/PassStation/d3js.vue')
  },
  {
    path: '/zunnzunn',
    name: 'zunnzunn',
    component: () => import('../views/PassStation/zunnzunn.vue')
  }
]
