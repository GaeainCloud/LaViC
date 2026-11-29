// AI与插件相关路由
export const aiHubRoutes = [
  {
    path: '/AIHub',
    name: 'AIHub',
    component: () => import('../components/AIConversation/AIHub.vue'),
    children: []
  },
  {
    path: '/chatPage',
    name: 'chatPage',
    component: () => import('../components/AIConversation/index.vue')
  },
  {
    path: '/extendStory',
    name: 'extendStory',
    component: () => import('../components/extend/extendStory.vue')
  },
  {
    path: '/myPlugin',
    name: 'myPlugin',
    component: () => import('../components/extend/myPlugin.vue')
  },
  {
    path: '/developerAPI',
    name: 'developerAPI',
    component: () => import('../components/extend/developerAPI.vue')
  },
  {
    path: '/extendDetails',
    name: 'extendDetails',
    component: () => import('../components/extend/extendDetails.vue')
  }
]
