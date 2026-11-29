import axios from './http.js';

//获取
export function getFlightList(pageNum,pageSize,simulationKey) {
    return axios({
        url: '/lavic-upload/getFlightList',
        method: 'get',
        params:{
            pageNum:pageNum,
            pageSize:pageSize,
            simulationKey:simulationKey
        }
    })
}

//获取all
export function getAllFlight(simulationKey) {
    return axios({
        url: '/lavic-upload/getAllFlight',
        method: 'get',
        params:{
            simulationKey:simulationKey
        }
    })
}

//添加
export function saveFlight(data) {
    return axios({
        url: '/lavic-upload/saveFlight',
        method: 'post',
        data:data
    })
}