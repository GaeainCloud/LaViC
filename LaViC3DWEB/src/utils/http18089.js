import axios from 'axios'
// import { Gaea88Url } from '/public/js/config/index.js'

const instance = axios.create({
    baseURL: `${window.Gaea89Url}`, //dev
    // timeout: 10000
});

// 请求拦截器
instance.interceptors.request.use((config) => {
    config.baseURL = `${window.Gaea89Url}`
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