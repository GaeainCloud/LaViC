import { createApp } from 'vue'
import App from '../App.vue'

import { createI18n } from 'vue-i18n'
import messages from './index'


const app = createApp(App)

const i18n = createI18n({
    legacy: false, // 非遗留模式
    locale: localStorage.getItem('lang') || "zhCN", // 默认语言
    messages,
    globalInjection: true, //全局生效$t
});

export default function(app) {
    app.use(i18n)
}