import axios from './http.js'
import { createGaeactorReadRequest } from './gaeactorReadRequest.js'

const gaeactorReadRequest = createGaeactorReadRequest(axios)

//添加运行样式
export function saveAgentPattern (data) {
    return axios ({
        url: '/lavic_agent/saveAgentPattern',
        method: 'post',
        data: data
    })
}

//查询所有agent样式
export function getAllAgentPattern () {
    return axios ({
        url: '/lavic_agent/getAllAgentPattern',
        method: 'get',
    })
}

//根据id查运行样式列表
export function getAgentPatternById (data) {
    return axios ({
        url: '/lavic_agent/getAgentPatternById',
        method: 'get',
        params: data
    })
}

//查询所有代理样式后，根据Agent运行样式id查询Agent数据,并把数据传给GaeaActor
export function sendAgentToGaeactor (data) {
    // data.gaeactorUrl = window.GaeaUrl
    return axios ({
        url: '/lavic_agent/sendAgentToGaeactor',
        method: 'get',
        params: data
    })
}

export function getAgentPatternByIdSendToGaeaActor (data) {
    // data.gaeactorUrl = window.GaeaUrl
    return axios ({
        url: '/lavic_agent/sendAgentPatternToGaeactor',
        method: 'get',
        params: data
    })
}

//删除agent运行样式
export function deleteAgentPatternById (data) {
    return axios ({
        url: `/lavic_agent/deleteAgentPatternById`,
        method: 'post',
        params: data
    })
}

//
export function saveInst (data) {
    return axios ({
        url: `/lavic_agent/saveInst`,
        method: 'post',
        params: data
    })
}

//
export function setAgentId (data) {
    return axios ({
        url: '/lavic_agent/setAgentId',
        method: 'post',
        data: data
    })
}
//查询指令根节点
export function getRootInstruct () {
    return axios ({
        url: '/lavic_agent/getRootInstruct',
        method: 'get',
    })
}

//通过agentKey查询agent
export function getAgentById (data) {
    return axios ({
        url: '/lavic_agent/getAgentById',
        method: 'get',
        params: data
    })
}

//通过agentId查询agent
export function getInstanceByAgentId (data) {
    return axios ({
        url: '/lavic_agent/getInstanceByAgentId',
        method: 'get',
        params: data
    })
}

// 查询所有想定
export function getAllSysOfSysStep (data) {
    return axios ({
        url: '/lavic_agent/getAllSysOfSysStep',
        method: 'get',
        params: data
    })
}

//删除想定
export function deleteSimulation (key) {
    return axios ({
        url: '/lavic_agent/deleteSimulation',
        method: 'post',
        params: { key: key }
    })
}

// 查询所有实例
export function getAllInstance (data) {
    return axios ({
        url: '/lavic_agent/getAllInstance',
        method: 'get',
        params: data
    })
}

// 修改体系推演对象的状态
export function updateState (data) {
    return axios ({
        url: '/lavic_agent/updateState',
        method: 'post',
        params: data
    })
}

// 点击保存想定（体系推演对象）
export function saveSysOfSysStep (data) {
    return axios ({
        url: '/lavic_agent/saveSysOfSysStep',
        method: 'post',
        data: data
    })
}

// 点击修改想定（体系推演对象）
export function updateSysOfSysStep (data) {
    return axios ({
        url: '/lavic_agent/updateSysOfSysStep',
        method: 'post',
        data: data
    })
}


//根据想定id查询实例
export function getInstanceBySId (data) {
    return axios ({
        url: '/lavic_agent/getInstanceBySId',
        method: 'get',
        params: data
    })
}

//根据id查询想定详情
export function getSimulationById (data) {
    return axios ({
        url: '/lavic_agent/getSimulationById',
        method: 'get',
        params: data
    })
}

//运行现有的想定
export function runSimulation (data) {
    return axios ({
        url: '/lavic_agent/runSimulation',
        method: 'get',
        params: data
    })
}

//修改运行样式
export function updateAgentPattern (data) {
    return axios ({
        url: '/lavic_agent/updateAgentPattern',
        method: 'post',
        data: data
    })
}

//修改agentData数据
export function updateAgent (data) {
    return axios ({
        url: '/lavic-core/updateAgent',
        method: 'post',
        data: data
    })
}

//根据Agentid获取AgentData
export function getAgentByAgentId (data) {
    return axios ({
        url: '/lavic_agent/getAgentByAgentId',
        method: 'get',
        params: data
    })
}

//根据父级agentId获取到子级实例
export function getAgentInstByParentId (data) {
    return axios ({
        url: '/lavic_agent/getAgentInstByParentId',
        method: 'get',
        params: data
    })
}
//agentId和想定id获取运行样式
export function getPatternByAgentId (data) {
    return axios ({
        url: '/lavic_agent/getPatternByAgentId',
        method: 'get',
        params: data
    })
}

//根据agentId获取到动作
export function getActionByAgentId (data) {
    return axios ({
        url: '/lavic_agent/getActionByAgentId',
        method: 'get',
        params: data
    })
}

//根据父节点查询子节点
export function getInstructByParentId (rootKey) {
    return axios ({
        url: '/lavic_agent/getInstructByParentId',
        method: 'get',
        params: { rootKey: rootKey }
    })
}

//根据id查询指令
export function getInstructById (id) {
    return axios ({
        url: '/lavic_agent/getInstructById',
        method: 'get',
        params: { id: id }
    })
}

//获取到所有的agent
export function getAllAgent (data) {
    return axios ({
        url: '/lavic_agent/getAllAgent',
        method: 'get',
        params: data
    })
}

//根据参数查询apicall
export function getInstructByParam (param) {
    let params = ''
    for  (const iterator of param) {
        params += 'param=' + iterator + '&'
    }
    params = params.replace (/&$/, '');
    return axios ({
        url: '/lavic_agent/getInstructByParam?' + params,
        method: 'get',
        // params: param
    })
}

//根登录
// 登录
export function login (data) {
    return axios ({
        url: '/blade-user/login',
        method: 'post',
        params: data
    })
}

//修改用户
export function updateUser (data) {
    return axios ({
        url: '/blade-user/updateUser',
        method: 'post',
        data: data
    })
}

//修改用户
export function findUserByTenant (data) {
    return axios ({
        url: '/blade-user/findUserByTenant',
        method: 'get',
        params: data
    })
}

//查询当前启用的租户
export function getTenantIsEnable () {
    return axios ({
        url: '/blade-user/getTenantIsEnable',
        method: 'get'
    })
}

//agentId查询action
export function getActionById (data) {
    return axios ({
        url: '/lavic_agent/getActionById',
        method: 'post',
        params: data
    })
}

//三维模型库列表
export function selectAllModel (data) {
    return axios ({
        url: '/lavic_model/selectAllModel',
        method: 'get',
        params: data
    })
}

//三维模型库列表
export function findTenantById (data) {
    return axios ({
        url: '/blade-user/findTenantById',
        method: 'get',
        params: data
    })
}

//知识图谱关系
export function getInstNode () {
    return axios ({
        url: '/lavic_agent/getInstNode',
        method: 'get'
    })
}

//知识图谱关系
export function getFlightById (data) {
    return axios ({
        url: '/lavic-upload/getFlightById',
        method: 'get',
        params: data
    })
}

//清除所有实例
export function deleteInstance () {
    return axios ({
        url: '/lavic_agent/deleteInstance',
        method: 'post',
    })
}

//获取到三维模型详情
export function getModelById (data) {
    return axios ({
        url: '/lavic_model/getModelById',
        method: 'get',
        params: data
    })
}

//运行样式添加实例并设置一个运行样式
export function setAgentIdWithWps (data) {
    return axios ({
        url: '/lavic_agent/setAgentIdWithWps',
        method: 'post',
        data: data
    })
}

//实验设计配置
//查询所有实验设计配置信息
export function getAllDoeConfig (data) {
    return axios ({
        url: '/lavic_doe/getAllDoeConfig',
        method: 'get',
        params: data
    })
}
//添加实验设计配置信息
export function saveDoe (data) {
    return axios ({
        url: '/lavic_doe/saveDoe',
        method: 'post',
        data: data
    })
}
//编辑实验设计配置信息
export function updateDoe (data) {
    return axios ({
        url: '/lavic_doe/updateDoe',
        method: 'post',
        data: data
    })
}
//删除实验设计配置信息
export function deleteDoe (data) {
    return axios ({
        url: '/lavic_doe/deleteDoe',
        method: 'post',
        params: data
    })
} 
//根据id查询实验设计配置信息
// export function getDoeById (data) {
//     return axios ({
//         url: '/lavic_agent/getPatternByAgentId',
//         method: 'get',
//         params: data
//     })
// }

//根据id查询实验设计配置信息
export function getDoeById (data) {
    return axios ({
        url: '/lavic_doe/getDoeById',
        method: 'get',
        params: data
    })
}

//根据实验设计id查询该配置下的运行信息
export function getInstanceByConfig (data) {
    return axios ({
        url: '/lavic_doe/getInstanceByConfig',
        method: 'get',
        params: data
    })
}

//添加实验设计输入参数信息
export function saveInputParam (data) {
    return axios ({
        url: '/lavic_doe/saveInputParam',
        method: 'post',
        data: data
    })
}
//添加实验设计输出参数信息
export function saveOutputParam (data) {
    return axios ({
        url: '/lavic_doe/saveOutputParam',
        method: 'post',
        data: data
    })
}
//查询实验设计输入参数信息
export function getInputVar (data) {
    return axios ({
        url: '/lavic_doe/getInputVar',
        method: 'post',
        params: data
    })
}
//查询一个输入参数
export function getInputVarById (data) {
    return axios ({
        url: '/lavic_doe/getInputVarById',
        method: 'post',
        params: data
    })
}
//查询实验设计输出参数信息
export function getOutputVar (data) {
    return axios ({
        url: '/lavic_doe/getOutputVar',
        method: 'post',
        params: data
    })
}
//查询一个输出参数
export function getOutputVarById (data) {
    return axios ({
        url: '/lavic_doe/getOutputVarById',
        method: 'post',
        params: data
    })
}
//修改实验设计输入参数信息
export function updateInputVar (data) {
    return axios ({
        url: '/lavic_doe/updateInputVar',
        method: 'post',
        data: data
    })
}
//修改实验设计输出参数信息
export function updateOutputVar (data) {
    return axios ({
        url: '/lavic_doe/updateOutputVar',
        method: 'post',
        data: data
    })
}
//删除实验设计输入参数信息
export function deleteInputVar (data) {
    return axios ({
        url: '/lavic_doe/deleteInputVar',
        method: 'post',
        params: data
    })
} 
//删除实验设计输出参数信息
export function deleteOutputVar (data) {
    return axios ({
        url: '/lavic_doe/deleteOutputVar',
        method: 'post',
        params: data
    })
} 

//停止时候修改批次Id
export function updateDoeCopyStatus (data) {
    return axios ({
        url: '/lavic_doe/updateDoeCopyStatus',
        method: 'post',
        params: data
    })
} 

//输入参数的路径信息
export function getInputVarPath (data) {
    return axios ({
        
        url: '/lavic_agent/getInputVar',
        method: 'get',
        params: data
    })
} 
//输出参数的路径信息
export function getOutputVarPath (data) {
    return axios ({
        url: '/lavic_agent/getOutputVar',
        method: 'get',
        params: data
    })

} 

//修改运行样式中某个实例的路径
export function updateWayPoint (data) {
    return axios ({
        url: '/lavic_agent/updateWayPoint',
        method: 'post',
        data: data
    })
}

//为运行样式下的实例添加一条路径
export function saveWayPoint (data) {
    return axios ({
        url: '/lavic_agent/saveWayPoint',
        method: 'post',
        data: data
    })
}

//删除运行样式下的实例中的某一条路径
export function deleteWayPoint (data) {
    return axios ({
        url: '/lavic_agent/deleteWayPoint',
        method: 'post',
        params: data
    })
}

//切换实例中使用的运行路径
export function updateWpsActivate (data) {
    return axios ({
        url: '/lavic_agent/updateWpsActivate',
        method: 'post',
        params: data
    })
}

//根据想定id和敌我识别码查询实例
export function getInstanceBySIdAndIffCode (data) {
    return axios ({
        url: '/lavic_agent/getInstanceBySIdAndIffCode',
        method: 'get',
        params: data
    })
}

//获取所有运行实例的ip端口信息,doe模块
export function doeRuntimeInstance (data) {
    return axios ({
        url: '/lavic_doe/doeRuntimeInstance',
        method: 'get',
        params: data
    })
}

//传递配置ID和实例id获取到路径输入参数
export function getWpkIndex (data) {
    return axios ({
        url: '/lavic_doe/getWpkIndex',
        method: 'get',
        params: data
    })
}

//获取到正在运行的实验设计
export function getRunningDoeContainer (data) {
    return axios ({
        url: '/lavic_doe/getRunningDoeContainer',
        method: 'get',
        params: data
    })
}

// 根据用户token获取到参与方
export function getCampByUser (data) {
    return axios ({
        url: '/lavic_agent/getCampByUser',
        method: 'get',
        params: data
    })
}

//获取到所有的参与方
export function getAllCamp (data) {
    return axios ({
        url: '/lavic_agent/getAllCamp',
        method: 'get',
        params: data
    })
}

// 查询实验设计配置开始判据
export function getEnterDoe (data) {
    return axios ({
        url: '/lavic_doe/getEnterDoe',
        method: 'get',
        params: data
    })
}

// 查询实验设计配置终止判据
export function getExitDoe (data) {
    return axios ({
        url: '/lavic_doe/getExitDoe',
        method: 'get',
        params: data
    })
}

// 添加实验设计配置开始判据
export function saveEnterDoe (data) {
    return axios ({
        url: '/lavic_doe/saveEnterDoe',
        method: 'post',
        data: data
    })
}

// 修改实验设计配置开始判据
export function updateEnterDoe (data) {
    return axios ({
        url: '/lavic_doe/updateEnterDoe',
        method: 'post',
        data: data
    })
}

// 删除实验设计配置开始判据
export function deleteEnterDoe (data) {
    return axios ({
        url: '/lavic_doe/deleteEnterDoe',
        method: 'post',
        params: data
    })
}

// 添加实验设计配置终止判据
export function saveExitDoe (data) {
    return axios ({
        url: '/lavic_doe/saveExitDoe',
        method: 'post',
        data: data
    })
}

// 修改实验设计配置终止判据
export function updateExitDoe (data) {
    return axios ({
        url: '/lavic_doe/updateExitDoe',
        method: 'post',
        data: data
    })
}

// 删除实验设计配置开始判据
export function deleteExitDoe (data) {
    return axios ({
        url: '/lavic_doe/deleteExitDoe',
        method: 'post',
        params: data
    })
}

// 查询想定中起始条件配置
export function getEnterCriterions (data) {
    return axios ({
        url: '/lavic_agent/getEnterCriterions',
        method: 'get',
        params: data
    })
}

// 查询想定中终止条件配置
export function getExitCriterions (data) {
    return axios ({
        url: '/lavic_agent/getExitCriterions',
        method: 'get',
        params: data
    })
}

// 添加想定中起始条件配置
export function saveEnterCriterions (data) {
    return axios ({
        url: '/lavic_agent/saveEnterCriterions',
        method: 'post',
        data: data
    })
}

// 修改想定中起始条件配置
export function updateEnterCriterions (data) {
    return axios ({
        url: '/lavic_agent/updateEnterCriterions',
        method: 'post',
        data: data
    })
}

// 删除想定中起始条件配置
export function deleteEnterCriterions (data) {
    return axios ({
        url: '/lavic_agent/deleteEnterCriterions',
        method: 'post',
        params: data
    })
}


// 添加想定中终止条件配置
export function saveExitCriterions (data) {
    return axios ({
        url: '/lavic_agent/saveExitCriterions',
        method: 'post',
        data: data
    })
}

// 修改想定中终止条件配置
export function updateExitCriterions (data) {
    return axios ({
        url: '/lavic_agent/updateExitCriterions',
        method: 'post',
        data: data
    })
}

// 删除想定中起始条件配置
export function deleteExitCriterions (data) {
    return axios ({
        url: '/lavic_agent/deleteExitCriterions',
        method: 'post',
        params: data
    })
}

//根据前端传来的pluginType查询到对应的pluginInstances返回给前端
export function getPluginByType (data) {
    return axios ({
        url: 'lavic-core/getPluginByType',
        method: 'get',
        params: data
    })
}

//获取所有通信协议（通信协议和通信协议栈原为2个接口，但显示时需在一起显示）
export function getAllFrame (data) {
    return axios({
        url: 'lavic-core/getAllFrame',
        method: 'get',
        params: data
    })
}

//装备分类
//获取到安装位置的数据
export function getAllInstallPosition (data) {
    return axios ({
        url: 'lavic_agent/getAllInstallPosition',
        method: 'get',
        params: data
    })
}
//获取到装备类型的数据
export function getAllEquipType (data) {
    return axios ({
        url: 'lavic_agent/getAllEquipType',
        method: 'get',
        params: data
    })
}
//获取到装备用途的数据
export function getAllEquipUsage (data) {
    return axios ({
        url: 'lavic_agent/getAllEquipUsage',
        method: 'get',
        params: data
    })
}


//修改实例中条令的接口
export function updateDoctrineFromInst (data) {
    return axios ({
        url: 'lavic_agent/updateDoctrineFromInst',
        method: 'post',
        data: data
    })
}

//根据agentKey查询到动作
export function getAction (data) {
    return axios ({
        url: 'lavic_agent/getAction',
        method: 'get',
        params: data
    })
}

//根据agentKey查询到动作
export function getSubAgent (data) {
    return axios ({
        url: 'lavic_agent/getSubAgent',
        method: 'get',
        params: data
    })
}

//联调模式下进行启动仿真
export function debugStartSimulation (data) {
    return axios ({
        url: 'lavic_doe/debugStartSimulation',
        method: 'get',
        params: data
    })
}

//联调模式下获取到ip
export function debugDoeRuntimeInstance (data) {
    return axios ({
        url: 'lavic_doe/debugDoeRuntimeInstance',
        method: 'get',
        params: data
    })
}

//根据doe的sig获取到批次列表
export function getCopyNos (data) {
    return axios ({
        url: 'lavic_doe/getCopyNos',
        method: 'get',
        params: data
    })
}

//根据doeSig和批次id获取到运行（正在运行的或运行完成的）
export function getDoeInstByDoEAndCopy (data) {
    return axios ({
        url: 'lavic_doe/getDoeInstByDoEAndCopy',
        method: 'get',
        params: data
    })
}

//获取doe运行状态
export function getContainerStatus (data) {
    return axios ({
        url: 'lavic-core/getContainerStatus',
        method: 'get',
        params: data
    })
}

//获取军标类型的列表
export function getIconTypeList () {
    return axios ({
        url: 'lavic_model/getIconTypeList',
        method: 'get',
    })
}

//修改用户选择是否显示军标
export function updateMilitaryStandard (data) {
    return axios ({
        url: 'blade-user/updateMilitaryStandard',
        method: 'post',
        params: data
    })
}

//修改用户选择是否显示阵营颜色
export function updateCampColor (data) {
    return axios ({
        url: 'blade-user/updateCampColor',
        method: 'post',
        params: data
    })
}

//修改用户选择是否显示协议栈
export function updateProtocolStack (data) {
    return axios ({
        url: 'blade-user/updateProtocolStack',
        method: 'post',
        params: data
    })
}

//查询到用户信息
export function findUserByToken () {
    return axios ({
        url: 'blade-user/findUserByToken',
        method: 'get',
    })
}

//OODA网模块
//根据DoE运行Id和批次查询OODA环
export function getOODAByDoEAndCopy (data) {
    return axios ({
        url: 'lavic_doe/getOODAByDoEAndCopy',
        method: 'get',
        params: data
    })
}

//根据想定时间查询指标 (体系贡献率)
export function getOODARateByDoEAndCopy (data) {
    return axios ({
        url: 'lavic_doe/getOODARateByDoEAndCopy',
        method: 'get',
        params: data
    })
}

//查询OODA环的实例树
export function getOodaAgentInst (data) {
    return axios ({
        url: 'lavic_doe/getOodaAgentInst',
        method: 'get',
        params: data
    })
}

//根据实例id删除单个实例
export function deleteInstanceById (data) {
    return axios ({
        url: 'lavic_agent/deleteInstanceById',
        method: 'post',
        params: data
    })
}

//根据想定id获取到运行样式详情
export function getRunPatternBySId (data) {
    return axios ({
        url: 'lavic-core/getRunPatternBySId',
        method: 'get',
        params: data
    })
}


//调试用，获取到agentData和运行样式、doe、条令数据
export function getDoeInstData (data) {
    return axios ({
        url: 'lavic_doe/getDoeInstData',
        method: 'get',
        params: data
    })
}

//获取到启动进度
export function getStartProgress (data) {
    return axios ({
        url: 'lavic_doe/getStartProgress',
        method: 'get',
        params: data
    })
}

//获取到服务信息
export function getAllService (data) {
    return axios ({
        url: 'lavic_check/getAllService',
        method: 'get',
        params: data
    })
}

//启动某个服务
export function startService (data) {
    return axios ({
        url: 'lavic-check/startService',
        method: 'post',
        params: data
    })
}

//获取服务日志
export function getServiceLog (data) {
    return axios ({
        url: 'lavic-check/getServiceLog',
        method: 'get',
        params: data
    })
}

//导出想定
export function exportSimulation (data) {
    return axios ({
        url: 'lavic_agent/exportSimulation',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'application/json'
        },
    })
}

//发布想定
export function publishSim (data) {
    return axios ({
        url: 'lavic_agent/publishSim',
        method: 'post',
        params: data,
    })
}

//删除想定中实例
export function deleteInstInSimulation (data) {
    return axios ({
        url: 'lavic_agent/deleteInstInSimulation',
        method: 'post',
        params: data,
    })
}
//导入想定
export function inputSimulation (data) {
    return axios ({
        url: 'lavic_agent/inputSimulation',
        method: 'post',
        data: data,
        headers: {
            // 'Accept': '*/*',
            'Content-Type': 'multipart/form-data',
        }
    })
}

//判断想定文件是否存在
export function existSimulationZip (data) {
    return axios ({
        url: 'lavic_agent/existSimulationZip',
        method: 'post',
        params: data
    })
}

//上传文件返回下载地址
export function uploadObject (data) {
    return axios ({
        url: 'lavic-upload/uploadObject',
        method: 'post',
        data: data
    })
}

//查询航班计划表数据
export function getFlightScheduleList (data) {
    return axios ({
        url: 'lavic-upload/getFlightScheduleList',
        method: 'get',
        params: data
    })
}

//保存航班计划表数据
export function saveFlightSchedule (data) {
    return axios ({
        url: 'lavic-upload/saveFlightSchedule',
        method: 'post',
        data: data
    })
}

//修改航班计划表数据
export function updateFlightSchedule (data) {
    return axios ({
        url: 'lavic-upload/updateFlightSchedule',
        method: 'post',
        data: data
    })
}

//删除航班计划表数据
export function deleteFlightScheduleById (data) {
    return axios ({
        url: 'lavic-upload/deleteFlightScheduleById',
        method: 'delete',
        params: data
    })
}

//根据计划id查找flight
export function getFlightByParentId (data) {
    return axios ({
        url: 'lavic-upload/getFlightByParentId',
        method: 'get',
        params: data
    })
}

//根据id查找对应信息
export function getFlightScheduleById (data) {
    return axios ({
        url: 'lavic-upload/getFlightScheduleById',
        method: 'get',
        params: data
    })
}

//根据parentId和flightId获取一条flight数据
export function getFlightByParentIdAndFlightId (data) {
    return axios ({
        url: 'lavic-upload/getFlightByParentIdAndFlightId',
        method: 'get',
        params: data
    })
}

//合并想定
export function mergeSimulation (data) {
    return axios ({
        url: 'lavic_agent/mergeSimulation',
        method: 'post',
        data: data
    })
}

//拆分想定
export function splitSimulation (data) {
    return axios ({
        url: 'lavic_agent/splitSimulation',
        method: 'post',
        data: data
    })
}

//保存编队编成
export function saveFormation (data) {
    return axios ({
        url: 'lavic_agent/saveFormation',
        method: 'post',
        data: data
    })
}

//获取所有的编队编成
export function getAllFormation (data) {
    return axios ({
        url: 'lavic_agent/getAllFormation',
        method: 'get',
        params: data
    })
}

//删除编队编成
export function deleteFormation (data) {
    return axios ({
        url: 'lavic_agent/deleteFormation',
        method: 'post',
        params: data
    })
}

//修改编队编成
export function updateFormation (data) {
    return axios ({
        url: 'lavic_agent/updateFormation',
        method: 'post',
        data: data
    })
}

//根据id获取编队编成
export function getFormationById (data) {
    return axios ({
        url: 'lavic_agent/getFormationById',
        method: 'get',
        params: data
    })
}

//查询到同阵营的动作
export function getActionByCampAndJetd (data) {
    return axios ({
        url: 'lavic_agent/getActionByCampAndJetd',
        method: 'get',
        params: data
    })
}

//向一个编队中添加一个实例装备
export function saveMember (data) {
    return axios ({
        url: 'lavic_agent/saveMember',
        method: 'post',
        data: data
    })
}

//从一个编队中删除一个实例装备
export function deleteMember (data) {
    return axios ({
        url: 'lavic_agent/deleteMember',
        method: 'post',
        params: data
    })
}

//导入编队编成到想定中
export function inputFormationWithWps (data) {
    return axios ({  
        url: 'lavic_agent/inputFormationWithWps',
        method: 'post',
        data: data
    })
}

//根据想定Id和实例Id查询编队
export function getFormationBySimAndAgentId (data) {
    return axios ({  
        url: 'lavic_agent/getFormationBySimAndAgentId',
        method: 'get',
        params: data
    })
}

//根据实例Id查询编队
export function getFormationByAgentId (data) {
    return axios ({  
        url: 'lavic_agent/getFormationByAgentId',
        method: 'get',
        params: data
    })
}

//查询想定中不在编队的实例
export function getUnrepeatedAgentInst (data) {
    return axios ({  
        url: 'lavic_agent/getUnrepeatedAgentInst',
        method: 'get',
        params: data
    })
}

//查询想定中不在编队的实例
export function saveAgentInstToFormation (data) {
    return axios ({  
        url: 'lavic_agent/saveAgentInstToFormation',
        method: 'post',
        data: data
    })
}

//查询想定下编队中是否有长机
export function getMainRootInSimulation (data) {
    return axios ({  
        url: 'lavic_agent/getMainRootInSimulation',
        method: 'get',
        params: data
    })
}

//暂停卫星服务
export function pauseStatellite (data) {
    return axios ({  
        url: 'lavic_satellite/realtime/pause',
        method: 'post',
        params: data
    })
}

//恢复卫星服务
export function presumeStatellite (data) {
    return axios ({  
        url: 'lavic_satellite/realtime/resume',
        method: 'post',
        params: data
    })
}

//恢复卫星服务
export function getInstOoda (data) {
    return axios ({  
        url: 'lavic_agent/getInstOoda',
        method: 'get',
        params: data
    })
}

//删除想定下的编队
export function deleteFormationInSim (data) {
    return axios ({  
        url: 'lavic_agent/deleteFormationInSim',
        method: 'post',
        params: data
    })
}

//删除想定编队中的某个实例
export function deleteInstFromFormation (data) {
    return axios ({  
        url: 'lavic_agent/deleteInstFromFormation',
        method: 'post',
        params: data
    })
}

//修改运行样式下的某个实例
export function updateInstInPattern (data) {
    return axios ({  
        url: 'lavic_agent/updateInstInPattern',
        method: 'post',
        data: data
    })
}

//查询运行样式下的某个实例
export function getInstByPatternId (data) {
    return axios ({  
        url: 'lavic_agent/getInstByPatternId',
        method: 'get',
        params: data
    })
}

//修改实例
export function updateInst (data) {
    return axios ({  
        url: 'lavic_agent/updateInst',
        method: 'post',
        data: data
    })
}

//导出DoE数据
export function exportDoE (data) {
    return axios ({  
        url: 'lavic_doe/exportDoE',
        method: 'post',
        params: data
    })
}

//导入DoE数据
export function inputDoE (data) {
    return axios ({  
        url: 'lavic_doe/inputDoE',
        method: 'post',
        data: data
    })
}

//判断doe文件是否存在
export function isDoeExist (data) {
    return axios ({
        url: 'lavic_doe/isDoeExist',
        method: 'post',
        data: data,
        headers: {
            // 'Accept': '*/*',
            'Content-Type': 'multipart/form-data',
        }
    })
}

//判断doe文件是否存在
export function removeTempRunPattern (data) {
    return axios ({
        url: 'lavic_agent/removeTempRunPattern',
        method: 'post',
        params: data,
    })
}


//想定下的评估

// 查询获取到想定下的评估模板
export function getScenarioEval (data) {
    return axios ({  
        url: 'lavic_agent/getScenarioEval',
        method: 'get',
        params: data
    })
}

// 新增想定下的评估模板
export function saveScenarioEval (data) {
    return axios ({  
        url: 'lavic_agent/saveScenarioEval',
        method: 'post',
        data: data
    })
}

//查询评估方案
export function getAllEvalProposal (data) {
    return axios ({  
        url: 'lavic_agent/getAllEvalProposal',
        method: 'get',
        params: data
    })
}

//查询单个评估方案
export function getEvalProposalById (data) {
    return axios ({  
        url: 'lavic_agent/getEvalProposalById',
        method: 'get',
        params: data
    })
}

//新增评估方案
export function saveEvalProposal (data) {
    return axios ({  
        url: 'lavic_agent/saveEvalProposal',
        method: 'post',
        data: data
    })
}

//修改评估方案
export function updateEvalProposal (data) {
    return axios ({  
        url: 'lavic_agent/updateEvalProposal',
        method: 'post',
        data: data
    })
}

//删除单个评估
export function deleteEvalProposalById (data) {
    return axios ({  
        url: 'lavic_agent/deleteEvalProposalById',
        method: 'post',
        params: data
    })
}

//查询评估组件
export function getAllComponent (data) {
    return axios ({  
        url: 'lavic_agent/getAllComponent',
        method: 'get',
        params: data
    })
}

//上传文件到指令目录
export function updateEvalSourceFile (data) {
    return axios ({  
        url: 'lavic_agent/updateEvalSourceFile',
        method: 'post',
        data: data
    })
}

//上传文件到指令目录
export function runEvalProposal (data) {
    return axios ({  
        url: 'lavic_agent/runEvalProposal',
        method: 'post',
        params: data
    })
}

//获取到评估方案中数据源节点上传的文件
export function loadFile (data) {
    if (data.type === 'Excel' || data.type === 'SQLITE') {
        return axios ({  
            url: 'lavic_agent/loadFile',
            method: 'get',
            responseType: 'arraybuffer',
            params: data
        })
    }else{
        return axios ({  
            url: 'lavic_agent/loadFile',
            method: 'get',
            params: data
        })
    }
}

//删除评估方案中数据源节点的数据
export function deleteRowXls (data) {
    return axios ({  
        url: 'lavic_agent/deleteRowXls',
        method: 'post',
        params: data
    })
}

//修改评估方案中数据源节点的数据
export function modifyXlsxCell (data) {
    return axios ({  
        url: 'lavic_agent/modifyXlsxCell',
        method: 'post',
        params: data
    })
}

//新增评估方案中数据源节点的数据
export function addRowToExcel (data) {
    return axios ({  
        url: 'lavic_agent/addRowToExcel',
        method: 'post',
        params: data
    })
}

//运行时添加实例
export function appendAgentInstRunning (data) {
    return axios ({  
        url: 'lavic_doe/appendAgentInstRunning',
        method: 'post',
        params: data
    })
}

// 启停运行状态



//启动仿真运行
export function startSimulation (data) {
    const requestData = data?.simulationId && !data?.startType
        ? { ...data, startType: 'simulation' }
        : data
    return axios ({
        url: '/lavic_doe/startSimulation',
        method: 'post',
        data: requestData
    })
}

//暂停仿真运行
export function pauseSimulation (data) {
    return axios ({
        url: '/lavic_doe/pauseSimulation',
        method: 'post',
        data: data
    })
}

//恢复仿真运行
export function resumeDoeInstance (data) {
    return axios ({
        url: '/lavic_doe/resumeDoeInstance',
        method: 'post',
        params: data
    })
}

//停止仿真运行
export function stopSimulation (data) {
    return axios ({
        url: '/lavic_doe/stopSimulation',
        method: 'post',
        data: data
    })
}

//停止Doe下所有仿真运行
export function stopDoE (data) {
    return axios ({
        url: '/lavic-core/stopDoe',
        method: 'post',
        params: data
    })
}

// 启动Doe下所有仿真运行
export function startDoeBySig (data) {
    return axios ({
        url: '/lavic_doe/startDoeBySig',
        method: 'get',
        params: data
    })
}

//恢复Doe下所有仿真运行
export function resumeSimulation (data) {
    return axios ({
        url: '/lavic_doe/resumeSimulation',
        method: 'post',
        data: data
    })
}

//暂停Doe下所有仿真运行
export function pauseByDoeSig (data) {
    return axios ({
        url: '/lavic_doe/pauseByDoeSig',
        method: 'post',
        params: data
    })
}


//获取到同阵营下的装备分类
export function getJetdsCodeByCamp (data) {
    return axios ({
        url: '/lavic_agent/getJetdsCodeByCamp',
        method: 'get',
        params: data
    })
}


//根据想定id查询实例（调试接口）
export function getDebugInstanceBySId (data) {
    return axios ({
        url: '/lavic_agent/getDebugInstanceBySId',
        method: 'get',
        params: data
    })
}

//改变想定选中状态
export function selectSim (data) {
    return axios ({
        url: '/lavic_agent/selectSim',
        method: 'post',
        params: data
    })
}

//获取到当前选中的想定
export function getSelectedSysOfSys (data) {
    return axios ({
        url: '/lavic_agent/getSelectedSysOfSys',
        method: 'get',
        params: data
    })
}

//想定启动前判断用户最大启动数量
export function canStartNewSimulation (data) {
    return axios ({
        url: '/lavic_doe/canStartNewSimulation',
        method: 'get',
        params: data
    })
}

//启动回放
export function startReview (data) {
    return axios ({
        url: '/lavic_doe/startReview',
        method: 'get',
        params: data
    })
}

//获取到回放的ip和端口
export function getReviewStatus (data) {
    return axios ({
        url: '/lavic_doe/getReviewStatus',
        method: 'get',
        params: data
    })
}

//停止某一个回放
export function stopReview (data) {
    return axios ({
        url: '/lavic_doe/stopReview',
        method: 'get',
        params: data
    })
}

//获取回放列表
export function getReviewList (data) {
    return axios ({
        url: '/lavic_doe/getReviewList',
        method: 'get',
        params: data
    })
}

//获取调试工具某个表的数据
export function getDebugData (data) {
    return axios ({
        url: '/lavic_doe/getDebugData',
        method: 'get',
        params: data
    })
}


// AI模块
//获取对话机器人列表
export function getAllBot (data) {
    return axios ({
        url: '/lavic_agent/getAllBot',
        method: 'get',
        params: data
    })
}

//发送聊天接口
export function chat (data) {
    return axios ({
        url: '/lavic_agent/chat',
        method: 'get',
        params: data
    })
}


//评估
//获取所有评估结果（系统想定）
export function getAllEvalResult (data) {
    return axios ({
        url: '/lavic-core/getAllEvalResult',
        method: 'get',
        params: data
    })
}

//修改评估节点
export function updateJsonData (data) {
    return axios ({
        url: '/lavic-core/updateJsonData',
        method: 'post',
        data: data
    })
}

//获取所有评估体系
export function getAllEvalSys (data) {
    return axios ({
        url: '/lavic-core/getAllEvalSys',
        method: 'get',
        params: data
    })
}

//AI模块,根据想定查询批次
export function getCopyNoBySimulation (data) {
    return axios ({
        url: '/lavic-core/getCopyNoBySimulation',
        method: 'get',
        params: data
    })
}

//复制想定
export function copySimulation (data) {
    return axios ({
        url: '/lavic-core/copySimulation',
        method: 'post',
        params: data
    })
}

//根据token获取用户Id
export function decodeToken (data) {
    return axios ({
        url: '/lavic-user/decodeToken',
        method: 'get',
        params: data
    })
}

//获取用户ID获取详情
export function findUserById (data) {
    return axios ({
        url: '/lavic-user/findUserById',
        method: 'get',
        params: data
    })
}

// 获取到版本信息
export function getVersion (data) {
    return axios ({
        url: '/lavic-core/getVersion',
        method: 'get',
        params: data
    })
}

// 获取容器日志
export function getContainerLogs (data) {
    return axios ({
        url: '/lavic-core/getContainerLogs',
        method: 'get',
        params: data
    })
}

// 服务器监控相关接口
export function startServerMonitor (data) {
    return axios ({
        url: '/lavic-check/startMonitor',
        method: 'get',
        params: data
    })
}

// 重启容器
export function restartContainer (data) {
    return axios ({
        url: '/lavic-core/restartContainer',
        method: 'post',
        params: data
    })
}

//AI会话
//获取所有会话
export function getAllConversation (data) {
    return axios ({
        url: '/lavic-core/getAllConversation',
        method: 'get',
        params: data
    })
}

// 删除会话
export function deleteConversation (data) {
    return axios ({
        url: '/lavic-core/deleteConversation',
        method: 'post',
        params: data
    })
}

//根据会话id获取会话
export function getMsgByConversationId (data) {
    return axios ({
        url: '/lavic-core/getMsgByConversationId',
        method: 'get',
        params: data
    })
}

//添加新会话
export function saveConversation (data) {
    return axios ({
        url: '/lavic-core/saveConversation',
        method: 'post',
        params: data
    })
}

//重命名
export function rename (data) {
    return axios ({
        url: '/lavic-core/rename',
        method: 'get',
        params: data
    })
}

// 删除智能体
export function deleteAgent (data) {
    return axios ({
        url: '/lavic-core/deleteAgent',
        method: 'post',
        params: data
    })
}

// 复制智能体
export function copyAgent (data) {
    return axios ({
        url: '/lavic-core/copyAgent',
        method: 'post',
        params: data
    })
}

//批量导出智能体
export function exportAgent (data) {
    return axios ({
        url: '/lavic-core/exportAgent',
        method: 'post',
        params: data
    })
}

//上传智能体json
export function inputAgent (data) {
    return axios ({
        url: '/lavic-core/inputAgent',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'multipart/form-data',
        }
    })
}

//判断智能体是否存在
export function isAgentExist (data) {
    return axios ({
        url: '/lavic-core/isAgentExist',
        method: 'POST',
        data: data,
        headers: {
            'Content-Type': 'multipart/form-data',
        }
    })
}

//ooda闭环检查
export function getAgentOoda (data) {
    return axios ({
        url: '/lavic-core/getAgentOoda',
        method: 'get',
        params: data
    })
}

//新增智能体
export function saveAgent (data) {
    return axios ({
        url: '/lavic-core/saveAgent' + '?isGitLab=' + data.gitLabStore,
        method: 'post',
        data: data
    })
}

//复制智能体的模型到新的智能体中
export function copyAgentModel (data) {
    return axios ({
        url: '/lavic-core/copyAgentModel',
        method: 'post',
        params: data
    })
}

//获取到插件详情
export function getPluginByTypeAndName (data) {
    return axios ({
        url: '/lavic-core/getPluginByTypeAndName',
        method: 'get',
        params: data
    })
}

//获取到实验设计配置下的计算结果，即计算的输入、输出参数
export function getDoeResultByConfig (data) {
    return axios ({
        url: '/lavic-core/getDoeResultByConfig',
        method: 'get',
        params: data
    })
}

//获取到运行列表
export function getAllRecord (data) {
    return axios ({
        url: '/lavic-core/getAllRecord',
        method: 'get',
        params: data
    })
}

//导出运行记录的过程数据
export function getRecordData (data) {
    return axios ({
        url: '/lavic-core/getRecordData',
        method: 'post',
        params: data
    })
}

//导出运行记录的评估数据
export function getRecordResult (data) {
    return axios ({
        url: '/lavic-core/getRecordResult',
        method: 'post',
        data: data
    })
}

//根据想定ID和用户获取到态势页面的对话记录
export function getConversationBySimulation (data) {
    return axios ({
        url: '/lavic-core/getConversationBySimulation',
        method: 'get',
        params: data
    })
}

//获取到预览链接
export function previewByUrl (data) {
    return axios ({
        url: '/lavic-core/previewByUrl',
        method: 'get',
        params: data
    })
}

//暂停回放
export function pauseReviewer (data) {
    return axios ({
        url: '/lavic-core/pauseReviewer',
        method: 'post',
        params: data
    })
}

//继续回放
export function resumeReviewer (data) {
    return axios ({
        url: '/lavic-core/resumeReviewer',
        method: 'post',
        params: data
    })
}

//批量删除运行记录
export function deleteBatchRecord (data) {
    return axios ({
        url: '/lavic-core/deleteBatchRecord',
        method: 'post',
        data: data
    })
}

//修改图层
export function updateMapLayer (data) {
    return axios ({
        url: '/blade-user/updateMapLayer',
        method: 'post',
        params: data
    })
}

//修改系统模式
export function updateSysMode (data) {
    return axios ({
        url: '/blade-user/updateSysMode',
        method: 'post',
        params: data
    })
}

//判断智能体模型的名称是否已经存在
export function isNameExist (data) {
    return axios ({
        url: '/lavic-core/isNameExist',
        method: 'post',
        params: data
    })
}


//获取到模型介绍详情
export function getAgentDescById (data) {
    return axios ({
        url: '/lavic-core/getAgentDescById',
        method: 'get',
        params: data
    })
}

//修改模型详情
export function updateAgentDesc (data) {
    return axios ({
        url: '/lavic-core/updateAgentDesc',
        method: 'post',
        data: data
    })
}

//启动前校验数据是否完整
export function validateData (data) {
    return axios ({
        url: '/lavic-core/validateData',
        method: 'post',
        params: data
    })
}

//获取到运行记录数量情况
export function getRecordCount (data) {
    return axios ({
        url: '/lavic-core/getRecordCount',
        method: 'get',
        params: data
    })
}

//修改动作顺序
export function setActionOrder (data) {
    return axios ({
        url: '/lavic-core/setActionOrder',
        method: 'post',
        data: data
    })
}

//修改参数顺序
export function setVariableOrder (data) {
    return axios ({
        url: '/lavic-core/setVariableOrder',
        method: 'post',
        data: data
    })
}

//修改OODA顺序
export function setOODAOrder (data) {
    return axios ({
        url: '/lavic-core/setOODAOrder',
        method: 'post',
        data: data
    })
}

//获取微信登录二维码链接
export function wechatLoginUrl (data) {
    return axios ({
        url: '/lavic-user/wechat/login-url',
        method: 'get',
        params: data
    })
}

//根据token判断用户是否为超级管理员
export function isSuperAdmin (data) {
    return axios({
        url: '/lavic-user/isSuperAdmin',
        method: 'get',
        params: data,
    })
}

//重置密码
export function resetPassword (data) {
    return axios({
        url: '/lavic-user/resetPassword',
        method: 'post',
        params: data
    })
}

//获取到所有用户
export function getAllUser (data) {
    return axios({
        url: '/lavic-user/getAllUser',
        method: 'get',
        params: data
    })
}

//激活用户
export function activateUser (data) {
    return axios({
        url: '/lavic-user/activateUser',
        method: 'post',
        params: data
    })
}

//修改用户密码
export function updatePassword (data) {
    return axios({
        url: '/lavic-user/updatePassword',
        method: 'post',
        data: data
    })
}

// 创建用户的gitlab账号
export function createGitLabUser (data) {
    return axios({
        url: '/lavic-user/createGitLabUser',
        method: 'post',
        params: data
    })
}

//获取到所有的租户
export function findAllTenant (data) {
    return axios({
        url: '/lavic-user/findAllTenant',
        method: 'get',
        params: data
    })
}

//修改用户
export function editUserDetail (data) {
    return axios({
        url: '/lavic-user/updateUser',
        method: 'post',
        data: data,
    })
}

//删除用户
export function deleteUserManage (data) {
    return axios({
        url: '/lavic-user/deleteUser',
        method: 'post',
        params: data,
    })
}

//添加用户
export function addANewUser (data) {
    return axios({
        url: '/lavic-user/saveUser',
        method: 'post',
        data: data,
    })
}

//获取所有的角色
export function getAllRole (data) {
    return axios({
        url: '/lavic-user/getAllRole',
        method: 'get',
        params: data,
    })
}

//用户管理根据租户查找所有用户
export function getUserByTendId (data) {
    return axios({
        url: '/lavic-user/findUserByTenant',
        method: 'get',
        params: data,
    })
}

//添加业务类型
export function saveBusinessType (data) {
    return axios({
        url: '/lavic-core/saveBusinessType',
        method: 'post',
        data: data,
    })
}

//删除业务类型
export function deleteBusinessType (data) {
    return axios({
        url: '/lavic-core/deleteBusinessType',
        method: 'post',
        params: data,
    })
}

//查询业务类型
export function queryBusinessType (data) {
    return axios({
        url: '/lavic-core/queryBusinessType',
        method: 'get',
        params: data,
    })
}


//回放
//获取到回放状态
export function getSimReviewParamCtrl (data) {
    return axios({
        url: '/lavic-core/getSimReviewParamCtrl',
        method: 'get',
        params: data,
    })
}

//获取回放的进度
export function getSimulationReviewRange (data) {
    return axios ({
        url: '/lavic-core/getSimulationReviewRange',
        method: 'get',
        params: data,
    })
}

//修改回放启停 //修改回放进度或者速度
export function progressReviewCtrl (data) {
    return axios ({
        url: '/lavic-core/progressReviewCtrl',
        method: 'post',
        data: data
    })
}

//动作版情报版

//获取到目标列表
export function SensingAgentQueryRunning (data) {
    return gaeactorReadRequest('/lavic-core/SensingAgentQueryRunning', data)
}

//获取到指派列表
export function AttachAgentQueryRunning (data) {
    return gaeactorReadRequest('/lavic-core/AttachAgentQueryRunning', data)
}

//挂载接口
export function TargetAgentQueryRunning (data) {
    return gaeactorReadRequest('/lavic-core/TargetAgentQueryRunning', data)
}

//子级或协作的挂载
export function setHandleAgents (data) {
    return axios ({
        url: '/lavic-core/setHandleAgents',
        method: 'post',
        data: data
    })
}

//重置数据接口，以及启停继续，修改倍速的接口
export function progressCtrlRest (data) {
    return axios ({
        url: '/lavic-core/progressCtrl',
        method: 'post',
        data: data
    })
}

//获取到倍速
export function getPrgCtrl (data) {
    return axios ({
        url: '/lavic-core/getPrgCtrl',
        method: 'get',
        params: data
    })
}

// 航路冲突检查
export function checkRoutePath (data) {
    return axios ({
        url: '/lavic-core/checkRoutePath',
        method: 'post',
        data: data
    })
}


//通过agentsId查看感知域id
export function AgentQueryRunning (data) {
    return gaeactorReadRequest('/lavic-core/AgentQueryRunning', data)
}

//点击调用指令
export function PoiCmd (data) {
    return axios({
        url: '/lavic-core/PoiCmd',
        method: 'post',
        data: data
    })
}

//甘特图数据
export function EventsPageQuery (data) {
    return axios({
        url: '/lavic-core/EventsPageQuery',
        method: 'post',
        data: data
    })
}

//通过id查询航班信息
export function FlightQuery (data) {
    return axios({
        url: '/lavic-core/FlightQuery',
        method: 'post',
        data: data
    })
}

//编队部分
//根据实例id查询编队信息
export function AgentFormationsQuery (data) {
    return axios({
        url: '/lavic-core/AgentFormationsQuery',
        method: 'post',
        data: data
    })
}

//查询指定的编队下的Agent信息
export function FormationsAgentsQuery (data) {
    return axios({
        url: '/lavic-core/FormationsAgentsQuery',
        method: 'post',
        data: data
    })
}

//获取到边数据（编队组网）
export function getEdgeInfos (data) {
    return axios({
        url: '/lavic-core/getEdgeInfos',
        method: 'get',
        params: data
    })
}

//选择实例发送实例id以及感知域id获取到websocket的时域与频域数据
export function AgentInfoTrans (data) {
    return axios({
        url: '/lavic-core/AgentInfoTrans',
        method: 'post',
        data: data,
    })
}

//设置感知域对应的某个目标
export function AgentInfoTransTarget (data) {
    return axios({
        url: '/lavic-core/AgentInfoTransTarget',
        method: 'post',
        data: data
    })
}

//输入agent dt设置操作获取coordinateFreqs
export function requestAgentSensingmediaInfo (data) {
    return axios({
        url: '/lavic-core/requestAgentSensingmediaInfo',
        method: 'post',
        data: data
    })
}

//动作脚本语法检查
export function checkActionScript (data) {
    return axios({
        url: '/lavic-core/checkActionScript',
        method: 'post',
        data: data
    })
}

//OODA脚本语法检查
export function checkOODAScript (data) {
    return axios({
        url: '/lavic-core/checkOODAScript',
        method: 'post',
        data: data
    })
}

//强化学习获取所有配置
export function getAllRlConfig (data) {
    return axios({
        url: '/lavic-core/getAllRlConfig',
        method: 'get',
        params: data
    })
}

//根据id获取强化学习配置详情
export function getRlConfigById (data) {
    return axios({
        url: '/lavic-core/getRlConfigById',
        method: 'get',
        params: data
    })
}

//获取强化学习统计信息
export function getRlConfigCount (data) {
    return axios({
        url: '/lavic-core/getRlConfigCount',
        method: 'get',
        params: data
    })
}

//添加强化学习配置
export function saveRlConfig (data) {
    return axios({
        url: '/lavic-core/saveRlConfig',
        method: 'post',
        data: data
    })
}

//修改强化学习配置
export function updateRlConfig (data) {
    return axios({
        url: '/lavic-core/updateRlConfig',
        method: 'post',
        data: data
    })
}

//删除强化学习配置
export function deleteRlConfig (data) {
    return axios({
        url: '/lavic-core/deleteRlConfig',
        method: 'post',
        params: data
    })
}

//获取强化学习中所有实例参数
export function getAllProtoField (data) {
    return axios({
        url: '/lavic-core/getAllProtoField',
        method: 'get',
        params: data
    })
}

//强化学习执行训练
export function runRlConfig (data) {
    return axios({
        url: '/lavic-core/runRlConfig',
        method: 'post',
        params: data
    })
}

//停止强化学习训练
export function stopRlConfig (data) {
    return axios({
        url: '/lavic-core/stopRlConfig',
        method: 'post',
        params: data
    })
}


//气象模型
//向想定中添加气象模型配置
export function saveWeatherModel (data) {
    return axios({
        url: '/lavic-core/saveWeatherModel?simulationSig=' + data.simulationSig,
        method: 'post',
        data: data
    })
}

//从想定中删除气象模型
export function deleteWeatherModel (data) {
    return axios({
        url: '/lavic-core/deleteWeatherModel',
        method: 'post',
        params: data
    })
}

//修改气象模型
export function updateWeatherModel (data) {
    return axios({
        url: '/lavic-core/updateWeatherModel?simulationSig=' + data.simulationSig,
        method: 'post',
        data: data
    })
}

//建筑模型

//删除建筑模型
export function deleteBuildById (data) {
    return axios({
        url: '/lavic-core/deleteBuildById',
        method: 'post',
        params: data
    })
}

//导出建筑模型
export function exportBuild (data) {
    const isQueryString = typeof data === 'string'
    return axios({
        url: isQueryString ? `/lavic-core/exportBuild?${data}` : '/lavic-core/exportBuild',
        method: 'post',
        params: isQueryString ? undefined : data,
        responseType: 'blob'
    })
}

//查询建筑模型列表
export function getAllBuild (data) {
    return axios({
        url: '/lavic-core/getAllBuild',
        method: 'get',
        params: data
    })
}

//根据id获取建筑模型详情
export function getBuildById (data) {
    return axios({
        url: '/lavic-core/getBuildById',
        method: 'get',
        params: data
    })
}

//获取建筑模型缩略图
export function getBuildThumbnail (data) {
    return axios({
        url: '/lavic-core/getBuildThumbnail',
        method: 'get',
        params: data
    })
}

//导入LaViC环境模型
export function importBuild (data) {
    return axios({
        url: '/lavic-core/importBuild',
        method: 'post',
        data: data
    })
}

//导入外部GIS模型
export function importGeoJsonBuild (data) {
    return axios({
        url: '/lavic-core/importGeoJsonBuild',
        method: 'post',
        data: data
    })
}

//新建建筑模型
export function saveBuild (data) {
    return axios({
        url: '/lavic-core/saveBuild',
        method: 'post',
        data: data
    })
}

//更新建筑模型
export function updateBuild (data) {
    return axios({
        url: '/lavic-core/updateBuild',
        method: 'post',
        data: data
    })
}

// 高程数据资产
const getElevationAssetUserHeaders = () => {
    const userId = sessionStorage.getItem('userId')
    return userId ? { 'X-UserId': userId } : {}
}

// 删除高程资产
export function deleteElevationAssetById (data) {
    return axios({
        url: '/lavic-core/elevationAsset/deleteElevationAssetById',
        method: 'post',
        params: data,
        headers: getElevationAssetUserHeaders()
    })
}

// 查询高程资产列表
export function getAllElevationAsset (data) {
    return axios({
        url: '/lavic-core/elevationAsset/getAllElevationAsset',
        method: 'get',
        params: data
    })
}

// 查询高程资产详情
export function getElevationAssetById (data) {
    return axios({
        url: '/lavic-core/elevationAsset/getElevationAssetById',
        method: 'get',
        params: data
    })
}

// 新增 HGT 高程资产
export function saveElevationAsset (data) {
    return axios({
        url: '/lavic-core/elevationAsset/saveElevationAsset',
        method: 'post',
        data: data,
        headers: getElevationAssetUserHeaders()
    })
}

// 修改高程资产元数据
export function updateElevationAsset (data) {
    return axios({
        url: '/lavic-core/elevationAsset/updateElevationAsset',
        method: 'post',
        data: data,
        headers: getElevationAssetUserHeaders()
    })
}

// 向想定中添加已有高程资产
export function saveSimulationElevationAsset (data) {
    return axios({
        url: '/lavic-core/saveSimulationElevationAsset',
        method: 'post',
        params: data,
        headers: getElevationAssetUserHeaders()
    })
}

// 查询想定中的全部高程资产
export function getAllSimulationElevationAsset (data) {
    return axios({
        url: '/lavic-core/getAllSimulationElevationAsset',
        method: 'get',
        params: data
    })
}

// 从想定中移除高程资产
export function deleteSimulationElevationAsset (data) {
    return axios({
        url: '/lavic-core/deleteSimulationElevationAsset',
        method: 'post',
        params: data,
        headers: getElevationAssetUserHeaders()
    })
}

//向想定中添加建筑
export function saveSimulationBuild (data) {
    return axios({
        url: '/lavic-core/saveSimulationBuild',
        method: 'post',
        params: data
    })
}

//从想定中删除建筑
export function deleteSimulationBuild (data) {
    return axios({
        url: '/lavic-core/deleteSimulationBuild',
        method: 'post',
        params: data
    })
}

//更新想定下的建筑
export function updateSimulationBuild (data) {
    return axios({
        url: '/lavic-core/updateSimulationBuild',
        method: 'post',
        data: data
    })
}
