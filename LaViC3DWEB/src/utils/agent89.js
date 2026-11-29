import axios from './http18089.js'

//获取到启停状态
export function getReviewProcessCtrl(data) {
    return axios({
        url: '/getReviewProcessCtrl',
        method: 'get',
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//修改回放启停 //修改回放进度或者速度
export function progressReviewCtrl(data) {
    return axios({
        url: '/progressReviewCtrl',
        method: 'post',
        data:data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//载入回放记录
export function getRecordCtrl() {
    return axios({
        url: '/getRecordCtrl',
        method: 'get',
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//是否开启回放存储
export function recordCtrl(data) {
    return axios({
        url: '/recordCtrl',
        method: 'post',
        data:data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//获取回放列表
export function getsimreview() {
    return axios({
        url: '/getsimreview',
        method: 'get',
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//删除回放项
export function simulationReview(data) {
    return axios({
        url: '/simulationReview',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//提交航班url
export function simulationData(data) {
    return axios({
        url: '/simulationData',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//获取启停状态
export function getProcessCtrl89(data) {
    return axios({
        url: '/getProcessCtrl',
        method: 'get',
        params: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}
//获取到倍速
export function getPrgCtrl89(data) {
    return axios({
        url: '/getPrgCtrl',
        method: 'get',
        params: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}
//重置数据接口，以及启停继续，修改倍速的接口
export function progressCtrlRest89(data) {
    return axios({
        url: '/progressCtrl',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

// getSimReviewParamCtrl
export function getSimReviewParamCtrl() {
    return axios({
        url: '/getSimReviewParamCtrl',
        method: 'get',
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

///获取回放的进度
export function getSimulationReviewRange() {
    return axios({
        url: '/getSimulationReviewRange',
        method: 'get',
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}
// 获取回放的速度
export function getReviewPrgCtrl() {
    return axios({
        url: '/getReviewPrgCtrl',
        method: 'get',
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

