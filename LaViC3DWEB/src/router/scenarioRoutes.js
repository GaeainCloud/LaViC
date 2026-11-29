// 场景与想定相关路由
export const scenarioRoutes = [
  {
    path: '/scenarioTable',
    name: 'scenarioTable',
    component: () => import('../../src/components/scenarioTable.vue')
  },
  {
    path: '/scenarioCaseList',
    name: 'scenarioCaseList',
    component: () => import('../../src/components/scenarioCaseList.vue')
  },
  {
    path: '/scenarioCase',
    name: 'scenarioCase',
    component: () => import('../components/scenarioManager/scenarioCase.vue')
  },
  {
    path: '/scenarioCaseDetails',
    name: 'scenarioCaseDetails',
    component: () => import('../components/scenarioManager/scenarioCaseDetails.vue')
  },
  {
    path: '/dialogueDetails',
    name: 'scenarioCaseDetail_DialogueDetailsPage',
    component: () => import('../components/scenarioManager/scenarioCaseDetail_DialogueDetailsPage.vue')
  },
  {
    path: '/reviewTable',
    name: 'reviewTable',
    component: () => import('../views/PassStation/reviewTable.vue')
  },
  {
    path: '/exampleTable',
    name: 'exampleTable',
    component: () => import('../../src/components/exampleTable.vue'),
    children: [
      {
        path: '/exampleTable_ExampleDetails',
        name: 'exampleTable_ExampleDetails',
        component: () => import('../../src/components/exampleDetail/exampleTable_ExampleDetails.vue')
      }
    ]
  },
  {
    path: '/situationPage',
    name: 'situationPage',
    component: () => import('../views/situation/situationPage.vue')
  }
]
