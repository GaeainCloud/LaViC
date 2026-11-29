import axios from 'axios'
// import { chatUrl } from '/public/js/config/index.js'

const instance = axios.create({
    // baseURL: 'http://192.168.31.230:7861', //工程机
    // baseURL: 'http://121.37.110.183:7861', //工程机
    baseURL: `${window.chatUrl}`, //工程机
    // timeout: 10000
});
// 请求拦截器
instance.interceptors.request.use((config) => {
    config.baseURL = `${window.chatUrl}`
    return config;
}, function(error) {
    return Promise.reject(error);
});

instance.interceptors.response.use(function(response) {
    return response.status == 200 ? response : response;
}, function(error) {
    return Promise.reject(error);
});
export default instance;