// 导入router所需的方法
import { createRouter, createWebHistory, createWebHashHistory } from 'vue-router'

// 导入路由页面的配置
import routes from './routes.js'

// 路由参数配置
const router = createRouter({
    // 使用hash(createWebHashHistory)模式，(createWebHistory是HTML5历史模式，支持SEO)
    history: createWebHashHistory(),
    routes: routes,
})

// const router = createRouter({
//     mode:'hash',
//     base: process.env.BASE_URL,
//     history: createWebHistory(process.env.BASE_URL),
//     routes
//   })

// 全局前置守卫，这里可以加入用户登录判断
// loginValidate
router.beforeEach((to, from, next) => {
    if (to.path === "/loginValidate" || to.path === "/wechatValidate") {
        next()
    } else {
        const token = sessionStorage.getItem('token')
        if (!token && to.path !== '/login') { // 排除登录页面
            next('/login')
        } else {
            // 如果是根路径且已登录，重定向到AIHub
            if (to.path === '/' && token) {
                next('/AIHub')
            } else {
                next()
            }
        }
    }
    // next()
})

// 全局后置钩子，这里可以加入改变页面标题等操作
router.afterEach((to, from) => {
    const _title = to.meta.title
    if (_title) {
        window.document.title = _title
    }
})



// 导出默认值
export default router