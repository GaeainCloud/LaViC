// 仿真模型与实例相关路由
export const simulationRoutes = [
  {
    path: '/mineModelList',
    name: 'mineModelList',
    component: () => import('../components/simModelLib/mineModelList.vue')
  },
  {
    path: '/mineModelList_ModelInfoDetails',
    name: 'mineModelList_ModelInfoDetails',
    component: () => import('../components/simModelLib/mineModelList_ModelInfoDetails.vue')
  },
  {
    path: '/agentModelList',
    name: 'agentModelList',
    component: () => import('../components/simModelLib/agentModelList.vue')
  },
  {
    path: '/agentEditPage',
    name: 'agentEditPage',
    component: () => import('../components/simModelLib/agentManage/agentEditPage.vue')
  },
  {
    path: '/oodaShowPage',
    name: 'oodaShowPage',
    component: () => import('../components/OODANet/oodaShowPage.vue')
  },
  {
    path: '/formationCardList',
    name: 'formationCardList',
    component: () => import('../components/formationVue/formationCardList.vue')
  },
  {
    path: '/formationDetails',
    name: 'formationDetails',
    component: () => import('../components/formationVue/formationDetails.vue')
  },
  {
    path: '/seat',
    name: 'seat',
    component: () => import('../views/spaceFlight/seat.vue')
  },
  {
    path: '/fleet',
    name: 'fleet',
    component: () => import('../views/spaceFlight/fleet.vue')
  },
  {
    path: '/environmentAssetDetail',
    name: 'environmentAssetDetail',
    component: () => import('../components/simModelLib/EnvironmentAssetDetail.vue')
  }
]
