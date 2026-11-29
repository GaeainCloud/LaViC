import { scenarioRoutes } from './scenarioRoutes.js'
import { simulationRoutes } from './simulationRoutes.js'
import { aiHubRoutes } from './aiHubRoutes.js'
import { assessmentRoutes } from './assessmentRoutes.js'
import { adminRoutes } from './adminRoutes.js'
import { miscRoutes } from './miscRoutes.js'

const routes = [
  {
    path: '/login',
    name: 'login',
    component: () => import('../views/Login.vue')
  },
  {
    path: '/',
    name: 'layout',
    component: () => import('../components/Layout.vue'),
    redirect: '/scenarioCaseDetails',
    children: [
      ...scenarioRoutes,
      ...simulationRoutes,
      ...aiHubRoutes,
      ...assessmentRoutes,
      ...adminRoutes,
      ...miscRoutes,
      // 强化学习路由
    {
      path: '/learnTable',
      name: 'learnTable',
      component: () => import('../components/ReinforcementLearning/learnTable.vue')
    },
    {
      path: '/learnDetails',
      name: 'learnDetails',
      component: () => import('../components/ReinforcementLearning/learnDetails.vue')
    },
    ]
  },
  {
    path: '/wechatValidate',
    name: 'wechatValidate',
    component: () => import('../views/wechatValidate.vue')
  },
  {
    path: '/loginVaild',
    name: 'loginVaild',
    component: () => import('../views/loginValidate.vue')
  }
]

export default routes
