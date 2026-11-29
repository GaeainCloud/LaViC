import axios from 'axios'
import { message } from 'ant-design-vue'
import router from '../router/index.js'
// import { BaseUrl } from '/public/js/config/index.js'

// 服务类型配置
const SERVICE_TYPE = {
    UNIFIED: 'unified', // 统一服务模式
    MICRO: 'micro'      // 微服务模式
};

// 服务映射配置 - 将原微服务路径映射到新的统一服务
const SERVICE_MAPPING = {
    'lavic_agent': '/lavic-core',
    'lavic_model': '/lavic-core',
    'lavic_doe': '/lavic-core',
    'lavic-upload': '/lavic-core',
    'lavic_check': '/lavic-core',
    'lavic_satellite': '/lavic-core',
    'blade-user': '/lavic-user'
};

const instance = axios.create({
    baseURL: window.BaseUrl, //本地
    // timeout: 30000
});

// 防抖函数
const debounce = (fn, delay) => {
    let timer = null;
    return function (...args) {
        if (timer) {
            clearTimeout(timer);
        }
        timer = setTimeout(() => {
            fn.apply(this, args);
            timer = null;
        }, delay);
    }
};

// 处理401错误的防抖函数
const handle401Error = debounce((msg) => {
    if(msg) {
        message.error(msg);
    }
    router.push('/login');
}, 2000); // 2秒内只触发一次

// 请求拦截器
instance.interceptors.request.use((config) => {
    // 添加认证头
    if (config.url !== '/api/v1/blade-user/login') {
        if (sessionStorage.getItem('token')) {
            config.headers['Authorization'] = 'admin-Token=' + sessionStorage.getItem('token')
        }
    }
    
    // 根据 window.requestType 决定使用哪种服务模式
    const requestType = window.requestType || SERVICE_TYPE.MICRO;
    
    if (requestType === SERVICE_TYPE.UNIFIED) {
        // 统一服务模式 - 重写URL
        const originalUrl = config.url;
        
        // 检查URL是否以斜杠开头
        const urlWithoutLeadingSlash = originalUrl.startsWith('/') ? originalUrl.substring(1) : originalUrl;
        
        // 查找服务前缀
        for (const [prefix, targetUrl] of Object.entries(SERVICE_MAPPING)) {
            if (urlWithoutLeadingSlash.startsWith(prefix)) {
                // 替换服务前缀为目标URL
                const newUrl = urlWithoutLeadingSlash.replace(prefix, targetUrl);
                config.url = newUrl;
                break;
            }
        }
    }
    
    // 设置基础URL
    config.baseURL = `${window.BaseUrl}/`;

    // 防缓存：对 GET 请求添加时间戳参数与禁止缓存头
    if (config.method && config.method.toLowerCase() === 'get') {
        const ts = Date.now();
        config.headers = {
            ...(config.headers || {}),
            'Cache-Control': 'no-cache',
            'Pragma': 'no-cache',
            'Expires': '0'
        };
        if (config.params && typeof config.params === 'object') {
            config.params = { ...config.params, _ts: ts };
        } else {
            config.params = { _ts: ts };
        }
    }
    return config;
}, function (error) {
    return Promise.reject(error);
});

instance.interceptors.response.use(function (response) {
    return response.status === 200 ? response.data : response;
}, function (error) {
    if(error.response && error.response.status === 401) {
        handle401Error(error.response.data.message);
        return Promise.reject(error);
    }
    return Promise.reject(error);
});

// 创建SSE连接函数
export function createSSEConnection (url, params = {}) {
    // 处理URL路径
    const requestType = window.requestType || SERVICE_TYPE.MICRO;
    let processedUrl = url;
    
    if (requestType === SERVICE_TYPE.UNIFIED) {
        // 检查URL是否以斜杠开头
        const urlWithoutLeadingSlash = url.startsWith('/') ? url.substring(1) : url;
        
        // 查找服务前缀
        for (const [prefix, targetUrl] of Object.entries(SERVICE_MAPPING)) {
            if (urlWithoutLeadingSlash.startsWith(prefix)) {
                // 替换服务前缀为目标URL
                processedUrl = urlWithoutLeadingSlash.replace(prefix, targetUrl);
                break;
            }
        }
    }
    
    // 确保URL以斜杠开头
    if (!processedUrl.startsWith('/')) {
        processedUrl = '/' + processedUrl;
    }
    
    // 构建url参数
    const queryParams = Object.keys(params)
        .map(key => `${encodeURIComponent(key)}=${encodeURIComponent(params[key])}`)
        .join('&');
    
    // 获取token
    const token = sessionStorage.getItem('token');
    
    // 添加token到参数 - 对于SSE连接，我们需要通过URL参数传递token
    // 因为浏览器的EventSource API不支持自定义请求头
    let fullQueryParams = queryParams;
    if (token) {
        const tokenParam = `admin-token=${encodeURIComponent(token)}`;
        fullQueryParams = queryParams ? `${queryParams}&${tokenParam}` : tokenParam;
    }
    
    // 构建完整url (包含token作为URL参数)
    const fullUrl = `${window.BaseUrl}${processedUrl}${fullQueryParams ? '?' + fullQueryParams : ''}`;
    
    console.log('创建SSE连接:', fullUrl);
    
    // 创建EventSource实例
    const eventSource = new EventSource(fullUrl);
    
    return eventSource;
}

export default instance;