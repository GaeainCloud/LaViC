import axios from 'axios'
const instance = axios.create({
    // baseURL: 'http://121.37.93.124:7980' //现华为云的uat
    // baseURL: 'http://192.168.31.218:7980' //dev
    // baseURL: "http://116.204.14.119:7980", //prd
    // baseURL: 'http://192.168.31.252:7980', //本地
    baseURL: window.gaeactorUrl, //本地
    // baseURL: "http://192.168.100.100:7980", //421 展台
    // baseURL: "http://192.168.31.230:7980", //工程机
    // baseURL: "http://192.168.1.196:7980", //
    // baseURL: "http://192.168.1.167:7980", //傲世
    // baseURL: "http://192.168.137.202:7980", //浙大
    // baseURL: "http://192.168.31.193:7980", //
    // timeout: 30000
});
instance.interceptors.request.use(function(config) {
    // if (config.url != '/api/v1/blade-user/login') {
    //     if (sessionStorage.getItem('token')) {
    //         config.headers['Authorization'] = 'admin-Token=' + sessionStorage.getItem('token')
    //     }
    // }
    return config;
}, function(error) {
    return Promise.reject(error);
});

instance.interceptors.response.use(function(response) {
    return response.status == 200 ? response.data : response;
}, function(error) {
    return Promise.reject(error);
});
export default instance;