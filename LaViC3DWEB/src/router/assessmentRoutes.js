// 评估与DOE相关路由
export const assessmentRoutes = [
  {
    path: '/DoEList',
    name: 'DoEList',
    component: () => import('../views/DoEmana/DoEList.vue'),
    children: [
      {
        path: '/DoeEditDetials',
        name: 'DoeEditDetials',
        component: () => import('../views/DoEmana/DoeEditDetials.vue')
      }
    ]
  },
  {
    path: '/DoeBatchList',
    name: 'DoeBatchList',
    component: () => import('../views/DoEmana/DoeBatchList.vue')
  },
  {
    path: '/DoEDetails',
    name: 'DoEDetails',
    component: () => import('../views/DoEmana/DoEDetails.vue')
  },
  {
    path: '/assessmentOperator',
    name: 'assessmentOperator',
    component: () => import('../views/Assessment/assessmentOperator.vue')
  },
  {
    path: '/assessmentApplication',
    name: 'assessmentApplication',
    component: () => import('../views/Assessment/assessmentApplication.vue')
  },
  {
    path: '/AssessmentList',
    name: 'AssessmentList',
    component: () => import('../views/Assessment/AssessmentList.vue')
  },
  {
    path: '/ConfigurationResults',
    name: 'ConfigurationResults',
    component: () => import('../views/DoEmana/ConfigurationResults.vue')
  },
  {
    path: '/addEvalSys',
    name: 'addEvalSys',
    component: () => import('../components/evaluationManagement/addEvalSys.vue')
  }
]
