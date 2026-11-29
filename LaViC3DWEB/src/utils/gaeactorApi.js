import axios from './gaeactorHttp.js'

//动作脚本语法检查
export function checkActionScript (data) {
    return axios({
        url: '/checkActionScript',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//OODA脚本语法检查
export function checkOODAScript (data) {
    return axios({
        url: '/checkOODAScript',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}