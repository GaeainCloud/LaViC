import { createApp } from 'vue'
import App from './App.vue'
import router from './router/index'

// 首先导入第三方UI框架的CSS
import Antd, { message } from 'ant-design-vue'
// import 'ant-design-vue/dist/reset.css'
import store from './store/index'
import '/public/css/inter.css';
// 引入Font Awesome
import '@fortawesome/fontawesome-free/css/all.css'
import '@fortawesome/fontawesome-free/js/all.js'

import ElementPlus from 'element-plus'
import 'element-plus/dist/index.css'

import ganttastic from '@infectoone/vue-ganttastic'
import I18n from '@/language/i18n.js'
// 最后导入Tailwind和自定义样式，确保它们能覆盖其他样式
import './style.css';

message.config({
    top: '100px',
    duration: 3,
});

const app = createApp(App)
app.config.globalProperties.$message = message;
app.use(Antd).use(router).use(store).use(ganttastic).use(ElementPlus).use(I18n)
app.mount('#app')