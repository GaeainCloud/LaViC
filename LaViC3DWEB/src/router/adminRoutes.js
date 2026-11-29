// 管理与辅助相关路由
export const adminRoutes = [
  {
    path: '/helpPage',
    name: 'helpPage',
    component: () => import('../views/heleManage/helpPage.vue')
  },
  {
    path: '/tenantList',
    name: 'tenantList',
    component: () => import('../views/admin/tenantList.vue')
  },
  {
    path: '/userManagement',
    name: 'userManagement',
    component: () => import('../views/admin/userManagement.vue')
  },
  {
    path: '/intelligenceList',
    name: 'intelligenceList',
    component: () => import('../views/intelligence/intelligenceList.vue')
  },
  {
    path: '/intelligenceVersion',
    name: 'intelligenceVersion',
    component: () => import('../views/intelligence/intelligenceVersion.vue')
  },
  {
    path: '/campTableList',
    name: 'campTableList',
    component: () => import('../views/admin/campTableList.vue')
  }
]
