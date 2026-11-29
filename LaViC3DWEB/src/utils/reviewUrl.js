import axios from 'axios'

const instance = axios.create({
    baseURL: `${window.reviewUrl}`, //dev
    // timeout: 10000
});

// 请求拦截器
instance.interceptors.request.use((config) => {
    config.baseURL = `${window.reviewUrl}`
    return config;
}, function (error) {
    return Promise.reject(error);
});

instance.interceptors.response.use(function (response) {
    return response.status === 200 ? response : response;
}, function (error) {
    return Promise.reject(error);
});
export default instance;