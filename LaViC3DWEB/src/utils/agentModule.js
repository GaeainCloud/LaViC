import axios from './httpC.js'
import coreAxios from './http.js'
//18087端口的接口

//获得agent样式
export function AgentLoadedInstances() {
    return axios({
        url: '/AgentLoadedInstances',
        method: 'get'
    })
}

//停止实体logout
export function AgentOperate(data) {
    return axios({
        url: '/AgentOperate',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        },
    })
}

//通过agentsId查看感知域id
export function AgentQueryRunning(data) {
    return axios({
        url: '/AgentQueryRunning',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//点击调用指令
export function PoiCmd(data) {
    return axios({
        url: '/PoiCmd',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//甘特图数据
export function EventsPageQuery(data) {
    return axios({
        url: '/EventsPageQuery',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}


//通过id查询航班信息
export function FlightQuery(data) {
    return axios({
        url: '/FlightQuery',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}


//通过agentsId查看感知域id
export function AgentRuntimeQuery(data) {
    return axios({
        url: '/AgentRuntimeQuery',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//查询是否是过站仿真还是FKFD
export function getReviewProcessCtrl(data) {
    return axios({
        url: '/getReviewProcessCtrl',
        method: 'get',
        params: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//获取到运行实例列表
export function getAttachAgents(data) {
    return axios({
        url: '/getAttachAgents',
        method: 'get',
        params: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

// 通过 Core 按 recordSig 代理获取引擎权威运行实例快照。
// 保持 { data } 外层以兼容既有调用方，但不再读取 window.GaeaUrl。
export function getAgentRuntimeState ({ recordSig, signal, timeoutMs } = {}) {
    const scopedRecordSig = String(recordSig ?? '').trim()
    if (!scopedRecordSig) {
        return Promise.reject(new TypeError('recordSig is required for runtime state'))
    }
    return coreAxios({
        url: 'lavic-core/AgentRuntimeState',
        method: 'get',
        params: { recordSig: scopedRecordSig },
        signal,
        timeout: Number(timeoutMs) > 0 ? Number(timeoutMs) : undefined,
        headers: {
            'Content-Type': 'text/plain',
        }
    }).then(result => {
        if (result?.code !== 200 || !result?.data) {
            throw new Error(result?.message || 'runtime state proxy request failed')
        }
        return { data: result.data }
    })
}

//获取到运行时间
export function getSimulationRange(data) {
    return axios({
        url: '/getSimulationRange',
        method: 'get',
        params: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}


//获取到启停状态
export function getProcessCtrl(data) {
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
export function getPrgCtrl(data) {
    return axios({
        url: '/getPrgCtrl',
        method: 'get',
        params: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}
//点击启动
export function progressCtrl(data) {
    return axios({
        url: '/progressCtrl',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//编队部分
//根据实例id查询编队信息
export function AgentFormationsQuery(data) {
    return axios({
        url: '/AgentFormationsQuery',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//查询指定的编队信息
export function FormationsQuery(data) {
    return axios({
        url: '/FormationsQuery',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//查询指定的编队下的Agent信息
export function FormationsAgentsQuery(data) {
    return axios({
        url: '/FormationsAgentsQuery',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//设置指定的编队信息
export function FormationsAgentsSet(data) {
    return axios({
        url: '/FormationsAgentsSet',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//获取到边数据（编队组网）
export function getEdgeInfos(data) {
    return axios({
        url: '/getEdgeInfos',
        method: 'get',
        params: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//选择实例发送实例id以及感知域id获取到websocket的时域与频域数据
export function AgentInfoTrans(data) {
    return axios({
        url: '/AgentInfoTrans',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//设置感知域对应的某个目标
export function AgentInfoTransTarget(data) {
    return axios({
        url: '/AgentInfoTransTarget',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}
//输入agentId dt设置操作
export function setAgentsDt(data) {
    return axios({
        url: '/setAgentsDt',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//输出agentId dt设置操作
export function getAgentsDt(data) {
    return axios({
        url: '/getAgentsDt',
        method: 'get',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}

//输入agent dt设置操作获取coordinateFreqs
export function requestAgentSensingmediaInfo (data) {
    return axios({
        url: '/requestAgentSensingmediaInfo',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain',
        }
    })
}
