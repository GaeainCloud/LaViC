import axios from './http18088.js'

//获取到目标列表
export function SensingAgentQueryRunning (data) {
    return axios ({
        url: '/SensingAgentQueryRunning',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//获取到指派列表接口
export function AttachAgentQueryRunning (data) {
    return axios ({
        url: '/AttachAgentQueryRunning',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//挂载接口
export function TargetAgentQueryRunning (data) {
    return axios ({
        url: '/TargetAgentQueryRunning',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//挂载接口
export function setHandleAgents (data) {
    return axios ({
        url: '/setHandleAgents',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//重置数据接口，以及启停继续，修改倍速的接口
export function progressCtrlRest (data) {
    return axios ({
        url: '/progressCtrl',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//获取到启停状态
export function getProcessCtrl (data) {
    return axios ({
        url: '/getProcessCtrl',
        method: 'get',
        params: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//获取到倍速
export function getPrgCtrl (data) {
    return axios ({
        url: '/getPrgCtrl',
        method: 'get',
        params: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//获取到依据Handle返回目标信息
export function getHandleInfos (data) {
    return axios ({
        url: '/getHandleInfos',
        method: 'get',
        params: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//修改仿真运行模式
export function setRunningMode (data) {
    return axios ({
        url: '/setRunningMode',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

// 航路冲突检查
export function checkRoutePath (data) {
    return axios ({
        url: '/checkRoutePath',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}


//是否开启回放存储
export function recordCtrl (data) {
    return axios ({
        url: '/recordCtrl',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//获取回放列表
export function getsimreview () {
    return axios ({
        url: '/getsimreview',
        method: 'get',
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//删除回放项
export function simulationReview (data) {
    return axios ({
        url: '/simulationReview',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//获取到回放启停状态
export function getReviewProcessCtrl () {
    return axios ({
        url: '/getReviewProcessCtrl',
        method: 'get',
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//修改回放启停 //修改回放进度或者速度
export function progressReviewCtrl (data) {
    return axios ({
        url: '/progressReviewCtrl',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//载入回放记录
export function getRecordCtrl () {
    return axios ({
        url: '/getRecordCtrl',
        method: 'get',
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

///获取回放的进度
export function getSimulationReviewRange () {
    return axios ({
        url: '/getSimulationReviewRange',
        method: 'get',
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

// 获取回放的速度
export function getReviewPrgCtrl () {
    return axios ({
        url: '/getReviewPrgCtrl',
        method: 'get',
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//获取到回放状态
export function getSimReviewParamCtrl () {
    return axios ({
        url: '/getSimReviewParamCtrl',
        method: 'get',
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//获取logDir
export function getlogdir () {
    return axios ({
        url: '/getlogdir',
        method: 'get',
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}