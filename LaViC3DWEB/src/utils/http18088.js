import axios from 'axios'
// import { Gaea88Url } from '/public/js/config/index.js'

const instance = axios.create({
    // baseURL: 'http://192.168.31.252:18087',
    // baseURL: 'http://192.168.31.213:18087',
    // baseURL: 'http://121.37.93.124:18087', //云
    // baseURL: 'http://192.168.31.230:18087', //工程机
    // baseURL: 'http://192.168.31.251:18087', //本地
    // baseURL: 'http://192.168.31.212:18087', //dev
    baseURL: `${window.Gaea88Url}`, //dev
    // timeout: 10000
});

// 请求拦截器
instance.interceptors.request.use((config) => {
    config.baseURL = `${window.Gaea88Url}`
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