import axios from './http.js'
// 注意：所有 API 调用都会通过 http.js 中的请求拦截器自动处理服务映射
// 在统一服务模式下，服务前缀会被映射如下：
// - blade-user -> /lavic-user
// - lavic_agent, lavic_model, lavic-upload 等 -> /lavic-core
// 登录
export function login (data) {
    return axios({
        url: '/blade-user/login',
        method: 'post',
        params: data
    })
}
// 新增租户对应的gitlab用户组
export function createGitGroup (data) {
    return axios({
        url: '/blade-user/createGitGroup',
        method: 'post',
        params: data
    })
}
// 创建用户的gitlab账号
export function createGitLabUser (data) {
    return axios({
        url: '/blade-user/createGitLabUser',
        method: 'post',
        params: data
    })
}

//修改用户密码
export function updatePassword (data) {
    return axios({
        url: '/blade-user/updatePassword',
        method: 'post',
        data: data
    })
}

// 查询所有实例
export function getInstance() {
    return axios({
        url: '/lavic-docker/getInstance',
        method: 'get'
    })
}

// 根据想定实例指纹查询通用信息
export function getGeneralData(data) {
    return axios({
        url: '/lavic-docker/getGeneralData',
        method: 'get',
        params: data
    })
}

//根据想定实例指纹查询参与方设置
export function getCampSettings(data) {
    return axios({
        url: '/lavic-docker/getCampSettings',
        method: 'get',
        params: data
    })
}

// 根据想定实例指纹查询实体设置信息
export function getEntitySettings(data) {
    return axios({
        url: '/lavic-docker/getEntitySettings',
        method: 'get',
        params: data
    })
}

// 根据想定实例指纹启动对应的容器
export function startContainerByInstanceId(data) {
    return axios({
        url: '/lavic-docker/startContainerByInstanceId',
        method: 'post',
        params: data
    })
}

//根据想定实例指纹停止实体
export function stopEntityByInstance(data) {
    return axios({
        url: '/lavic-docker/stopEntityByInstance',
        method: 'post',
        params: data
    })
}

// 根据实例指纹查询实体
export function getEntityByInstance(data) {
    return axios({
        url: '/lavic-docker/getEntityByInstance',
        method: 'get',
        params: data
    })
}

// 删除实体
export function removeEntity(data) {
    return axios({
        url: '/lavic-docker/removeEntity',
        method: 'post',
        params: data
    })
}

// 为某一个想定实例添加实体
export function addEntityOfInstance(data) {
    return axios({
        url: '/lavic-docker/addEntityOfInstance',
        method: 'post',
        data: data
    })
}

// 查询实体中的数据模型服务
export function getEntityStats(data) {
    return axios({
        url: '/lavic-docker/getEntityStats',
        method: 'get',
        params: data
    })
}

// 查询数理模型服务列表
export function getAllEntityStats(data) {
    return axios({
        url: '/lavic-docker/getAllServer',
        method: 'get',
        data: data
    })
}

// 数据模型服务列表新增服务器
export function entityAddServer(data) {
    return axios({
        url: '/lavic-docker/saveServer',
        method: 'post',
        data: data
    })
}

// 数理模型列表点击列表的查看按钮
export function checkServerDetail(data) {
    return axios({
        url: '/lavic-docker/getServerById',
        method: 'get',
        params: data
    })
}

// 数据模型服务列表删除服务器
export function deleteServer(data) {
    return axios({
        url: '/lavic-docker/deleteServer',
        method: 'post',
        params: data
    })
}

// 删除实例
export function deleteInstance(data) {
    return axios({
        url: '/lavic-docker/deleteInstance',
        method: 'post',
        params: data
    })
}

// 查询所有模板
export function getTemplates() {
    return axios({
        url: '/lavic-docker/getTemplates',
        method: 'get'
    })
}

// 删除模板
export function deleteTemplate(data) {
    return axios({
        url: '/lavic-docker/deleteTemplate',
        method: 'post',
        params: data
    })
}

// 添加实例，上传一个实例对象
export function saveInstance(data) {
    return axios({
        url: '/lavic-docker/saveInstance',
        method: 'post',
        data: data
    })
}

// 修改实例
export function updateInstance(data) {
    return axios({
        url: '/lavic-docker/updateInstance',
        method: 'post',
        data: data
    })
}


// 修改模板
export function updateTemplate(data) {
    return axios({
        url: '/lavic-docker/updateTemplate',
        method: 'post',
        data: data
    })
}


// 修改参与方信息
export function updateCamp(data) {
    return axios({
        url: '/lavic-docker/updateCamp',
        method: 'post',
        data: data
    })
}


// 编辑实体
export function updateEntity(data) {
    return axios({
        url: '/lavic-docker/updateEntity',
        method: 'post',
        data: data
    })
}

// 添加想定模板
export function saveTemplate(data) {
    return axios({
        url: '/lavic-docker/saveTemplate',
        method: 'post',
        data: data
    })
}

// 向模板中添加参与方
export function saveCamp(data) {
    return axios({
        url: '/lavic-docker/saveCamp',
        method: 'post',
        data: data
    })
}

//根据唯一指纹查询模板 
export function getById(data) {
    return axios({
        url: '/lavic-docker/getById',
        method: 'get',
        params: data
    })
}

// 从模板中假删除参与方
export function deleteCamp(data) {
    return axios({
        url: '/lavic-docker/deleteCamp',
        method: 'post',
        params: data
    })
}

// 增加任务区域
export function postAddArea(data) {
    return axios({
        url: '/lavic-docker/saveArea',
        method: 'post',
        data: data
    })
}

// 获取任务区域列表
export function getAreaList(data) {
    return axios({
        url: '/lavic-docker/getAllArea',
        method: 'get',
        params: data
    })
}

// 删除任务区域
export function delArea(data) {
    return axios({
        url: '/lavic-docker/deleteAreaById',
        method: 'post',
        params: data
    })
}

// 新增实体时获取区域列表
export function getEntityAreaList(data) {
    return axios({
        url: '/lavic-docker/getAreaByScenario',
        method: 'get',
        params: data
    })
}

// 点击地图根据经纬度获取高程数据的高度
export function getEveationHeight(data) {
    return axios({
        url: '/lavic_GIS/getHeight',
        method: 'get',
        params: data
    })
}


//获取到版本
export function getVersion() {
    return axios({
        url: '/lavic-core/getVersion',
        method: 'get',
    })
}

// 点击获取通量测试
export function lavicDocker(data) {
    return axios({
        url: '/lavic-docker/getBps',
        method: 'get',
        params: data
    })
}

// 点击批量获取通量测试
export function lavicMultDocker(data) {
    return axios({
        url: '/lavic-docker/getMultiBps',
        method: 'get',
        params: data
    })
}


// 点击修改timer时间步长
export function updateTimeer(data) {
    return axios({
        url: '/lavic-docker/updateTimer',
        method: 'post',
        params: data
    })
}

// 获取实体定义列表
export function getEntityById(data, token) {
    return axios({
        url: '/aos-slabentities/findEntityByUserId',
        method: 'get',
        params: data,
        headers: {
            Authorization: 'admin-Token=' + token
        }
    })
}

// 新增实体定义中的实体
export function addEntityDefine(data) {
    return axios({
        url: '/aos-slabentities/saveEntityDefine',
        method: 'post',
        data: data
    })
}

// 修改实体定义中的实体
export function updateEntityDefine(data) {
    return axios({
        url: '/aos-slabentities/updateEntityDefine',
        method: 'post',
        data: data
    })
}

// 获取所有的载荷定义
export function getAllToGs() {
    return axios({
        url: '/aos-slabentities/findAllToGs',
        method: 'get',
    })
}

// 根据实体id获取实体详情
export function getEnDetailById(data) {
    return axios({
        url: '/aos-slabentities/getEntityById',
        method: 'get',
        params: data,
    })
}

// 根据实体id删除实体
export function delEnByID(data) {
    return axios({
        url: '/aos-slabentities/deleteEntityDefine',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'text/plain'
        }
    })
}


//agent配置页接口
export function addSettingAgent(data) {
    return axios({
        url: '/lavic_agent/saveSmdForAgent',
        method: 'post',
        data: data
    })
}

//添加配置
export function saveAgent(data) {
    return axios({
        url: '/lavic_agent/saveAgent' + '?isGitLab=' + data.gitLabStore,
        method: 'post',
        data: data
    })
}

//获取Agent配置
export function getAgentById(data) {
    return axios({
        url: '/lavic_agent/getAgentById',
        method: 'get',
        params: data
    })
}

//获取所有Agents
export function getAllAgents(data) {
    return axios({
        url: '/lavic_agent/getAllAgent',
        method: 'get',
        params: data,
    })
}

//上传模型接口
export function uploadModel(data) {
    return axios({
        url: '/lavic-upload/uploadModel',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'multipart/form-data',
        }
    })
}

//上传文件接口
export function uploadFile(data) {
    return axios({
        url: '/lavic-upload/uploadObject',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'multipart/form-data',
        }
    })
}

//删除代理
export function tableDeleteAgent(data) {
    return axios({
        url: '/lavic_agent/deleteAgent',
        method: 'post',
        params: data,
    })
}

//编辑代理数据
export function editAgentsData(data) {
    return axios({
        url: '/lavic_agent/updateAgent',
        method: 'post',
        data: data,
    })
}

//删除Agent中的poi点
export function deleteAgentPOIs(data) {
    return axios({
        url: '/lavic_agent/deletePoi',
        method: 'post',
        params: data,
    })
}

//保存Agent中的subAgent
export function saveSubAgent(data) {
    return axios({
        url: '/lavic_agent/saveSubAgent',
        method: 'post',
        data: data,
    })
}

//检查Agent之间的OODA闭环
export function getAgentOoda(data) {
    return axios({
        url: '/lavic_agent/getAgentOoda',
        method: 'get',
        params: data,
    })
}

//获取账户授权码
export function getAccountCode(data) {
    return axios({
        url: '/blade-user/getCode',
        method: 'get',
        params: data,
    })
}
//获取设备授权码
export function getDeviceActiveCode(data) {
    return axios({
        url: '/blade-user/getDeviceCode',
        method: 'get',
        params: data,
    })
}

//用户管理根据租户查找所有用户
export function getUserByTendId(data) {
    return axios({
        url: '/blade-user/findUserByTenant',
        method: 'get',
        params: data,
    })
}


//获取所有的角色
export function getAllRole (data) {
    return axios({
        url: '/blade-user/getAllRole',
        method: 'get',
        params: data,
    })
}

//添加用户
export function addANewUser(data) {
    return axios({
        url: '/blade-user/saveUser',
        method: 'post',
        data: data,
    })
}
//添加用户
export function deleteUserManage(data) {
    return axios({
        url: '/blade-user/deleteUser',
        method: 'post',
        params: data,
    })
}

//修改用户
export function editUserDetail(data) {
    return axios({
        url: '/blade-user/updateUser',
        method: 'post',
        data: data,
    })
}

//根据token判断用户是否为超级管理员
export function isSuperAdmin(data) {
    return axios({
        url: '/blade-user/isSuperAdmin',
        method: 'get',
        params: data,
    })
}

//根据token解析用户id
export function decodeToken(data) {
    return axios({
        url: '/blade-user/decodeToken',
        method: 'get',
        params: data,
    })
}

//根据id名查询用户
export function findUserById(data) {
    return axios({
        url: '/blade-user/findUserById',
        method: 'get',
        params: data,
    })
}

//查询所有指令
export function getAllInstruct(data) {
    return axios({
        url: '/lavic_agent/getAllInstruct',
        method: 'get',
        params: data,
    })
}

//根据指令id查询指令
export function getInstructById(id) {
    return axios({
        url: '/lavic_agent/getInstructById?id=' + id,
        method: 'get',
        // params: id,
    })
}

//根据父节点查询子节点
export function getInstructByParentId(rootKey) {
    return axios({
        url: '/lavic_agent/getInstructByParentId',
        method: 'get',
        params: rootKey
    })
}

//根据子节点查询父节点
export function getInstructByChildId(childKey) {
    return axios({
        url: '/lavic_agent/getInstructByChildId',
        method: 'get',
        params: childKey
    })
}

//保存指令
export function saveInstruct(data) {
    return axios({
        url: '/lavic_agent/saveInstruct',
        method: 'post',
        data: data
    })
}

//删除指令
export function deleteInstruct(instructId) {
    return axios({
        url: '/lavic_agent/deleteInstruct?instructId=' + instructId,
        method: 'post'
    })
}


//查询根节点指令
export function getRootInstruct() {
    return axios({
        url: '/lavic_agent/getRootInstruct',
        method: 'get'
    })
}

// 指令调用
// 查询所有apicall
export function getAllCall() {
    return axios({
        url: '/lavic_agent/getAllCall',
        method: 'get'
    })
}
//根据id查询apicall
export function getCallById(callId) {
    return axios({
        url: '/lavic_agent/getCallById?callId=' + callId,
        method: 'get'
    })
}
//保存apicall
export function saveCall(data) {
    return axios({
        url: '/lavic_agent/saveCall',
        method: 'post',
        data: data
    })
}
//更新apicall
export function updateCall(data) {
    return axios({
        url: '/lavic_agent/updateCall',
        method: 'post',
        data: data
    })
}
//删除apicall
export function deleteCall(callId) {
    return axios({
        url: '/lavic_agent/deleteCall?callId=' + callId,
        method: 'post'
    })
}

//取消绑定
export function unbind(childId, parentId) {
    return axios({
        url: '/lavic_agent/unbind',
        method: 'post',
        params: { childId: childId, parentId: parentId }
    })
}

//修改动作参数
export function updateAction(data) {
    return axios({
        url: '/lavic_agent/updateAction',
        method: 'post',
        data: data
    })
}
//保存动作参数
export function saveAction(data) {
    return axios({
        url: '/lavic_agent/saveAction',
        method: 'post',
        data: data
    })
}

//加载参数配置列表
export function getAllVariable(agentKey) {
    return axios({
        url: '/lavic_agent/getAllVariable',
        method: 'get',
        params: { agentKey: agentKey }
    })
}

//根据id查询对应参数
export function getVariableById(data) {
    return axios({
        url: '/lavic_agent/getVariableById',
        method: 'get',
        params: data
    })
}

//删除参数配置
export function deleteVariable(data) {
    return axios({
        url: '/lavic_agent/deleteVariable',
        method: 'post',
        params: data
    })
}

//保存参数配置
export function saveVariable(data) {
    return axios({
        url: '/lavic_agent/saveVariable',
        method: 'post',
        data: data
    })
}

//编辑参数配置
export function updateVariable(data) {
    return axios({
        url: '/lavic_agent/updateVariable',
        method: 'post',
        data: data
    })
}

//三维模型库保存事件
export function saveModel(data) {
    return axios({
        url: '/lavic_model/saveModel',
        method: 'post',
        data: data
    })
}

//三维模型库列表
export function selectAllModel(data) {
    return axios({
        url: '/lavic_model/selectAllModel',
        method: 'get',
        params: data
    })
}

//三维模型详情获取
export function getModelById(data) {
    return axios({
        url: '/lavic_model/getModelById',
        method: 'get',
        params: data,
        // responseType: "blob"
    })
}

//删除三维模型的数据库的整体数据
export function deleteDimModelFromDB(data) {
    return axios({
        url: '/lavic_model/deleteDimModelFromDB',
        method: 'post',
        params: data
    })
}

//导入三维模型库
export function importModel(data) {
    return axios({
        url: '/lavic_model/importModel',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'multipart/form-data',
        }
    })
}

//删除mino中的文件资源
export function deleteDimModelFromMinio(data) {
    return axios({
        url: '/lavic_model/deleteDimModelFromMinio',
        method: 'post',
        params: data
    })
}

//添加poi
export function savePoi(data) {
    return axios({
        url: '/lavic_agent/savePoi',
        method: 'post',
        data: data
    })
}

//修改poi
export function updatePoi(data) {
    return axios({
        url: '/lavic_agent/updatePoi',
        method: 'post',
        data: data
    })
}

//上传模型后获取当前正在上传的文件进度
export function getUploadProgress(data) {
    return axios({
        url: '/lavic_model/getUploadProgress',
        method: 'get',
    })
}

//agentKey获取行为树
export function getBehaviorTree(agentKey) {
    return axios({
        url: '/lavic_agent/getBehaviorTree?agentKey=' + agentKey,
        method: 'get'
    })
}

//添加行为树
export function saveBehaviorTree(data) {
    return axios({
        url: '/lavic_agent/saveBehaviorTree',
        method: 'post',
        data: data
    })
}

//修改行为树
export function updateBehaviorTree(data) {
    return axios({
        url: '/lavic_agent/updateBehaviorTree',
        method: 'post',
        data: data
    })
}

//删除行为树
export function deleteBehaviorTree(agentKey, btKey) {
    return axios({
        url: '/lavic_agent/deleteBehaviorTree',
        method: 'post',
        params: {
            agentKey: agentKey,
            btKey: btKey
        }
    });
}

//获取行为树节点
export function selectTreeNode(agentKey, btKey, nodeKey) {
    return axios({
        url: '/lavic_agent/selectTreeNode',
        method: 'post',
        params: {
            agentKey: agentKey,
            btKey: btKey,
            nodeKey: nodeKey
        }
    });
}

//获取军标类型的列表
export function getIconTypeList(data) {
    return axios({
        url: '/lavic_model/getIconTypeList',
        method: 'get',
    })
}

//保存军标类型
export function addIconType(data) {
    return axios({
        url: '/lavic_model/addIconType',
        method: 'post',
        data: data
    })
}
//删除军标类型
export function deleteIconType(data) {
    return axios({
        url: '/lavic_model/deleteIconType',
        method: 'post',
        params: data
    })
}

//获取到所有的租户
export function findAllTenant(data) {
    return axios({
        url: '/blade-user/findAllTenant',
        method: 'get',
        params:data
    })
}

//删除租户
export function deleteTenant(data) {
    return axios({
        url: '/blade-user/deleteTenant',
        method: 'post',
        params: data
    })
}

//新增租户
export function saveTenant(data) {
    return axios({
        url: '/blade-user/saveTenant',
        method: 'post',
        data: data
    })
}

//编辑租户
export function updateTenant(data) {
    return axios({
        url: '/blade-user/updateTenant',
        method: 'post',
        data: data
    })
}
// 根据租户号查询租户
// export function getTenantByTenantNum(data) {
//     return axios({
//         url: '/blade-user/findTenantById',
//         method: 'get',
//         params: data
//     })
// }

//查询当前启用的租户
export function getTenantIsEnable() {
    return axios({
        url: '/blade-user/getTenantIsEnable',
        method: 'get'
    })
}


//根据租户名称查询租户
export function findTenantById(name) {
    return axios({
        url: '/blade-user/findTenantById',
        method: 'get',
        params: name
    })
}
//修改图标
export function updateIconStatus(name, status) {
    return axios({
        url: '/blade-user/updateIconStatus',
        method: 'post',
        params: {
            tenantId: name,
            status: status
        }
    })
}

//添加条令
export function saveDoctrine(data) {
    return axios({
        url: '/lavic_agent/saveDoctrine',
        method: 'post',
        data: data
    })
}

//删除条令
export function deleteDoctrine(data) {
    return axios({
        url: '/lavic_agent/deleteDoctrine',
        method: 'post',
        params: data
    })
}

//修改条令
export function updateDoctrine(data) {
    return axios({
        url: '/lavic_agent/updateDoctrine',
        method: 'post',
        data: data
    })
}
//获取条令
export function getAllDoctrine(data) {
    return axios({
        url: '/lavic_agent/getAllDoctrine',
        method: 'get',
        params: data
    })
}

//根据ID查询条令
export function getDoctrineById(data) {
    return axios({
        url: '/lavic_agent/getDoctrineById',
        method: 'get',
        params: data
    })
}

//获取agent下所有协议栈列表
export function getAllCommStack(agentKey) {
    return axios({
        url: '/lavic_agent/getAllCommStack',
        method: 'get',
        params: {
            agentKey: agentKey
        }
    })
}
//获取某一个agent的协议栈
export function getCommStackById(agentKey, commonStackKey) {
    return axios({
        url: '/lavic_agent/getCommStackById',
        method: 'get',
        params: {
            agentKey: agentKey,
            commonStackKey: commonStackKey
        }
    })
}

//添加通信栈配置
export function saveCommStackConfig(data) {
    return axios({
        url: '/lavic_agent/saveCommStackConfig',
        method: 'post',
        data
    })  
}

//添加通信栈
export function saveCommStack(data) {
    return axios({
        url: '/lavic_agent/saveCommStack',
        method: 'post',
        data
    })
}

//修改通信展
export function updateCommStack(data) {
    return axios({
        url: '/lavic_agent/updateCommStack',
        method: 'post',
        data
    })
}

//删除通信栈
export function deleteCommStack(agentKey) {
    return axios({
        url: '/lavic_agent/deleteCommStack',
        method: 'post',
        params: {
            agentKey: agentKey
        }
    })
}

//从列表中删除某一个协议栈列表
export function deleteCommStackById(agentKey, commonStackKey) {
    return axios({
        url: '/lavic_agent/deleteCommStackById',
        method: 'post',
        params: {
            agentKey: agentKey,
            commonStackKey: commonStackKey
        }
    })
}

//获取所有Frame   definitions
export function getAllFrame(pageNum, pageSize) {
    return axios({
        url: '/lavic-core/getAllFrame',
        method: 'get',
        params: {
            pageNum: pageNum,
            pageSize: pageSize
        }
    })
}
//上传inputFrame  definitions文件
export function inputFrame(data) {
    return axios({
        url: '/lavic-core/inputFrame',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'multipart/form-data',
        }
    })
}
//通信协议
//导入通信协议文件
export function inputEngine(data) {
    return axios({
        url: '/lavic-core/inputEngine',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'multipart/form-data',
        }
    })
}
//获取所有Engine   Engine
export function getAllEngine(pageNum, pageSize) {
    return axios({
        url: '/lavic-core/getAllEngine',
        method: 'get',
        params: {
            pageNum: pageNum,
            pageSize: pageSize
        }
    })
}

//根据关键字名称获取协议栈
export function getProtocolByKey(keyedName) {
    return axios({
        url: '/lavic-core/getProtocolByKey',
        method: 'get',
        params: {
            keyedName: keyedName
        }
    })
}
//根据关键字名称获取参数列表
export function getEngineParamByKey(keyedName, msgKey) {
    return axios({
        url: '/lavic-core/getEngineParamByKey',
        method: 'get',
        params: {
            keyedName: keyedName,
            msgKey: msgKey
        }
    })
}
//根据关键字名称获取模板列表
export function getEngineTemplateByKey(keyedName) {
    return axios({
        url: '/lavic-core/getEngineTemplateByKey',
        method: 'get',
        params: {
            keyedName: keyedName
        }
    })
}
//根据前端传来的pluginType查询到对应的pluginInstances返回给前端
export function getPluginByType(data) {
    return axios({
        url: '/lavic_agent/getPluginByType',
        method: 'get',
        params: data
    })
}

//根据pluginType和PluginName查询到对应的pluginInstances返回给前端
export function getPluginByTypeAndName(data) {
    return axios({
        url: '/lavic_agent/getPluginByTypeAndName',
        method: 'get',
        params: data
    })
}
//导入插件
export function inputDLL(data) {
    return axios({
        url: '/lavic_agent/inputPlugin',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'multipart/form-data',
        }
    })
}

//获取到参与方列表
export function getAllCamp(data) {
    return axios({
        url: '/lavic_agent/getAllCamp',
        method: 'get',
        params: data
    })
}

//根据阵营标识查询阵营信息
export function getCampByCampId(data) {
    return axios({
        url: '/lavic_agent/getCampByCampId',
        method: 'get',
        params: data,
        headers: {
            'Content-Type': 'application/json'
        },
    })
}


//新增参与方（阵营）
export function saveCampAgent(data) {
    return axios({
        url: '/lavic_agent/saveCamp',
        method: 'post',
        data: data
    })
}

//修改参与方（阵营）
export function updateCampAgent(data) {
    return axios({
        url: '/lavic_agent/updateCamp',
        method: 'post',
        data: data
    })
}


//导入agentdata数据
export function inputAgent(data) {
    return axios({
        url: '/lavic_agent/inputAgent',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'multipart/form-data',
        }
    })
}

//导出Agent数据
// export function inputAgent(data) {
//     return axios({
//         url: '/lavic_agent/inputAgent',
//         method: 'post',
//         data: data,
//         headers: {
//             'Content-Type': 'multipart/form-data',
//         }
//     })
// }

//判断是否重复
export function isAgentExist(data) {
    return axios({
        url: '/lavic_agent/isAgentExist',
        method: 'post',
        data: data,
        headers: {
            'Content-Type': 'multipart/form-data',
        }
    })
}
//查看认知域
export function getAllCognitive(data) {
    return axios({
        url: '/lavic_agent/getAllCognitive',
        method: 'get',
        params: data
    })
}
//byid认知域
// export function getAllCognitive(data) {
//     return axios({
//         url: '/lavic_agent/getAllCognitive',
//         method: 'get',
//         data: data
//     })
// }
//添加认知域
export function saveCognitive(data) {
    return axios({
        url: '/lavic_agent/saveCognitive',
        method: 'post',
        data: data
    })
}
//修改认知域
export function updateCognitive(data) {
    return axios({
        url: '/lavic_agent/updateCognitive',
        method: 'post',
        data: data
    })
}
//删除认知域
export function deleteCognitive(data) {
    return axios({
        url: '/lavic_agent/deleteCognitive',
        method: 'post',
        data: data
    })
}

//装备分类
//获取到安装位置的数据
export function getAllInstallPosition(data) {
    return axios({
        url: '/lavic_agent/getAllInstallPosition',
        method: 'get',
        params: data
    })
}
//获取到装备类型的数据
export function getAllEquipType(data) {
    return axios({
        url: '/lavic_agent/getAllEquipType',
        method: 'get',
        params: data
    })
}
//获取到装备用途的数据
export function getAllEquipUsage(data) {
    return axios({
        url: '/lavic_agent/getAllEquipUsage',
        method: 'get',
        params: data
    })
}
//添加安装位置的数据
export function saveInstallPosition(data) {
    return axios({
        url: '/lavic_agent/saveInstallPosition',
        method: 'post',
        data: data
    })
}
//编辑安装位置的数据
export function updateInstallPosition(data) {
    return axios({
        url: '/lavic_agent/updateInstallPosition',
        method: 'post',
        data: data
    })
}

//添加装备类型的数据
export function saveEquipType(data) {
    return axios({
        url: '/lavic_agent/saveEquipType',
        method: 'post',
        data: data
    })
}
//编辑装备类型的数据
export function updateEquipType(data) {
    return axios({
        url: '/lavic_agent/updateEquipType',
        method: 'post',
        data: data
    })
}
//添加装备用途的数据
export function saveEquipUsage(data) {
    return axios({
        url: '/lavic_agent/saveEquipUsage',
        method: 'post',
        data: data
    })
}
//编辑装备用途的数据
export function updateEquipUsage(data) {
    return axios({
        url: '/lavic_agent/updateEquipUsage',
        method: 'post',
        data: data
    })
}

//删除安装位置
export function deleteInstallPositionById(data) {
    return axios({
        url: '/lavic_agent/deleteInstallPositionById',
        method: 'post',
        params: data
    })
}
//删除装备类型
export function deleteEquipTypeById(data) {
    return axios({
        url: '/lavic_agent/deleteEquipTypeById',
        method: 'post',
        params: data
    })
}
//删除装备用途
export function deleteEquipUsageById(data) {
    return axios({
        url: '/lavic_agent/deleteEquipUsageById',
        method: 'post',
        params: data
    })
}

//根据agentKey查询到动作
export function getAction(data) {
    return axios({
        url: '/lavic_agent/getAction',
        method: 'get',
        params: data
    })
}

//根据Id查询Action
export function getActionById(data) {
    return axios({
        url: '/lavic_agent/getActionById',
        method: 'get',
        params: data
    })
}


//根据用户获取到参与方
export function getCampByUser(data) {
    return axios({
        url: '/lavic_agent/getCampByUser',
        method: 'get',
        params: data
    })
}

//根据id查询Agent并校验
export function checkAgent(data) {
    return axios({
        url: '/lavic_agent/checkAgent?'+ data,
        method: 'get',
        // params: data
    })
}


//添加agent运行样式
export function saveAgentPattern(data) {
    return axios({
        url: '/lavic_agent/saveAgentPattern',
        method: 'post',
        data: data
    })
}

//查询agent样式byid
export function getAgentPatternById(data) {
    return axios({
        url: '/lavic_agent/getAgentPatternById',
        method: 'get',
        params: data
    })
}
//查询agent样式
export function getAllAgentPattern() {
    return axios({
        url: '/lavic_agent/getAllAgentPattern',
        method: 'get'
    })
}

//保存ooda数据
export function saveOODAData(data) {
    return axios({
        url: '/lavic_agent/saveOODAData',
        method: 'post',
        data:data
    })
}
// 修改ooda
export function updateOODAData(data) {
    return axios({
        url: '/lavic_agent/updateOODAData',
        method: 'post',
        data:data
    })
}
//查询ooda
export function getAllOODAData(data) {
    return axios({
        url: '/lavic_agent/getAllOODAData',
        method: 'get',
        params:data
    })
}
//删除ooda
export function deleteOODAData(data) {
    return axios({
        url: '/lavic_agent/deleteOODAData',
        method: 'post',
        params:data
    })
}

//根据Id查询OODA
export function getOODAById(data) {
    return axios({
        url: '/lavic_agent/getOODAById',
        method: 'get',
        params:data
    })
}

//fixAgent  修正Agent数据
export function fixAgent(data) {
    return axios({
        url: '/lavic_agent/fixAgent',
        method: 'post',
        data:data
    })
}

// 查询TimeSpaceMark
export function getTimeSpaceMark(data) {
    return axios({
        url: '/lavic_agent/getTimeSpaceMark',
        method: 'get',
        params:data
    })
}
//根据id查询TimeSpaceMark
export function getTimeSpaceMarkById(data) {
    return axios({
        url: '/lavic_agent/getTimeSpaceMarkById',
        method: 'get',
        params:data
    })
}

//添加时空标注
export function saveTimeSpaceMark(data) {
    return axios({
        url: '/lavic_agent/saveTimeSpaceMark',
        method: 'post',
        data:data
    })
}
//修改时空标注
export function updateTimeSpaceMark(data) {
    return axios({
        url: '/lavic_agent/updateTimeSpaceMark',
        method: 'post',
        data:data
    })
}
//删除时空标注
export function deleteTimeSpaceMark(data) {
    return axios({
        url: '/lavic_agent/deleteTimeSpaceMark',
        method: 'post',
        params:data
    })
}
//删除动作action
export function deleteAction(data) {
    return axios({
        url: '/lavic_agent/deleteAction',
        method: 'post',
        params:data
    })
}
//删除任务路径
export function deleteWps(data) {
    return axios({
        url: '/lavic_agent/deleteWps',
        method: 'post',
        params:data
    })
}

//发布agent
export function pushAgent(data) {
    return axios({
        url: '/lavic_agent/pushAgent',
        method: 'post',
        params:data
    })
}

//订阅/同步agent
export function pullAgent(data) {
    return axios({
        url: '/lavic_agent/pullAgent',
        method: 'post',
        params:data
    })
}

//复制Agent
export function copyAgent(data) {
    return axios({
        url: '/lavic_agent/copyAgent',
        method: 'post',
        params:data
    })
}

//发布装备分类
export function publishEquipInfo(data) {
    return axios({
        url: '/lavic_agent/publishEquipInfo',
        method: 'post',
        params:data
    })
}

//同步装备分类
export function subscribeEquipInfo(data) {
    return axios({
        url: '/lavic_agent/subscribeEquipInfo',
        method: 'post',
        params:data
    })
}

//agent添加评估指标
export function saveEval(data) {
    return axios({
        url: '/lavic_agent/saveEval',
        method: 'post',
        data:data
    })
}

//agent修改评估指标
export function updateEval(data) {
    return axios({
        url: '/lavic_agent/updateEval',
        method: 'post',
        data:data
    })
}

//agent获取评估指标
export function getAllEval(data) {
    return axios({
        url: '/lavic_agent/getAllEval',
        method: 'get',
        params:data
    })
}

//根据ID查询评估指标
export function getEvalById(data) {
    return axios({
        url: '/lavic_agent/getEvalById',
        method: 'get',
        params:data
    })
}

//agent删除评估指标
export function deleteEval(data) {
    return axios({
        url: '/lavic_agent/deleteEval',
        method: 'post',
        params:data
    })
}

//获取到评估体系
export function getAllEvalSys(data) {
    return axios({
        url: '/lavic_agent/getAllEvalSys',
        method: 'get',
        params:data
    })
}

//删除参与方
export function deleteCampByCampId(data) {
    return axios({
        url: '/lavic_agent/deleteCampByCampId',
        method: 'post',
        params:data
    })
}

//获取到中央服务器的Agent数据
export function getRemoteAgent(data) {
    return axios({
        url: '/lavic_agent/getRemoteAgent',
        method: 'get',
        params:data
    })
}

//拉取中央服务器数据到本地
export function cloneAgent(data) {
    return axios({
        url: '/lavic_agent/cloneAgent',
        method: 'post',
        data:data
    })
}

//查询到同阵营的动作
export function getActionByCampAndJetd(data) {
    return axios({
        url: '/lavic_agent/getActionByCampAndJetd',
        method: 'get',
        params:data
    })
}

//查询到回收站列表
export function getDeleteAgent(data) {
    return axios({
        url: '/lavic_agent/getDeleteAgent',
        method: 'get',
        params:data
    })
}

//彻底删除回收站列表中的某个实体
export function clearAgent(data) {
    return axios({
        url: '/lavic_agent/clearAgent',
        method: 'post',
        data:data
    })
}

//评估体系

//新增评估指标
export function saveEvalIndexSys(data) {
    return axios({
        url: '/lavic_agent/saveEvalIndexSys',
        method: 'post',
        data:data
    })
}

//修改评估指标
export function updateEvalIndexSys(data) {
    return axios({
        url: '/lavic_agent/updateEvalIndexSys',
        method: 'post',
        data:data
    })
}

//新增评估指标体系
export function saveEvalSys(data) {
    return axios({
        url: '/lavic_agent/saveEvalSys',
        method: 'post',
        data: data
    })
}

//根据体系id获取评估体系
export function getEvalSysById(data) {
    return axios({
        url: '/lavic_agent/getEvalSysById',
        method: 'get',
        params: data
    })
}

//根据体系id获取到评估指标
export function getEvalInfoBySys(data) {
    return axios({
        url: '/lavic_agent/getEvalInfoBySys',
        method: 'get',
        params: data
    })
}

//删除评估指标
export function deleteEvalIndexSys(data) {
    return axios({
        url: '/lavic_agent/deleteEvalIndexSys',
        method: 'post',
        params: data
    })
}

//根据id查询评估指标
export function getEvalIndexSysById(data) {
    return axios({
        url: '/lavic_agent/getEvalIndexSysById',
        method: 'get',
        params: data
    })
}

//删除评估体系
export function deleteEvalSys(data) {
    return axios({
        url: '/lavic_agent/deleteEvalSys',
        method: 'post',
        params: data
    })
}

//查询到共识参数列表
export function getCsParam(data) {
    return axios({
        url: '/lavic_agent/getCsParam',
        method: 'get',
        params: data
    })
}

//新增共识参数
export function saveCsParam(data) {
    return axios({
        url: '/lavic_agent/saveCsParam',
        method: 'post',
        data: data
    })
}

//修改共识参数
export function updateCsParam(data) {
    return axios({
        url: '/lavic_agent/updateCsParam',
        method: 'post',
        data: data
    })
}

//删除共识参数
export function deleteCsParam(data) {
    return axios({
        url: '/lavic_agent/deleteCsParam',
        method: 'post',
        params: data
    })
}

//获取到同阵营下的装备分类
export function getJetdsCodeByCamp(data) {
    return axios({
        url: '/lavic_agent/getJetdsCodeByCamp',
        method: 'get',
        params: data
    })
}

//感知组件
//分页获取感知组件
export function getAllSmdComponent(data) {
    return axios({
        url: '/lavic_agent/getAllSmdComponent',
        method: 'get',
        params: data
    })
}

//删除感知组件
export function deleteSmdComponentByAgentKey(data) {
    return axios({
        url: '/lavic_agent/deleteSmdComponentByAgentKey',
        method: 'post',
        params: data
    })
}

//新增感知组件
export function saveSmdComponent(data) {
    return axios({
        url: '/lavic_agent/saveSmdComponent',
        method: 'post',
        data: data
    })
}

//修改感知组件
export function updateSmdComponent(data) {
    return axios({
        url: '/lavic_agent/updateSmdComponent',
        method: 'post',
        data: data
    })
}

//根据id获取到感知组件详情
export function getSmdComponentByAgentKey(data) {
    return axios({
        url: '/lavic_agent/getSmdComponentByAgentKey',
        method: 'get',
        params: data
    })
}

//保存感知组件下的OODA
export function saveSCOODA(data) {
    return axios({
        url: '/lavic_agent/saveSCOODA',
        method: 'post',
        data: data
    })
}

//修改感知组件下的OODA
export function updateSCOODAData(data) {
    return axios({
        url: '/lavic_agent/updateSCOODAData',
        method: 'post',
        data: data
    })
}

//删除感知组件下的OODA
export function deleteSCOODAData(data) {
    return axios({
        url: '/lavic_agent/deleteSCOODAData',
        method: 'post',
        params: data
    })
}

//根据id查询感知组件下的OODA
export function getSCOODAById(data) {
    return axios({
        url: '/lavic_agent/getSCOODAById',
        method: 'get',
        params: data
    })
}

//保存感知组件下的参数定义
export function saveSCVariable(data) {
    return axios({
        url: '/lavic_agent/saveSCVariable',
        method: 'post',
        data: data
    })
}

//修改感知组件下的参数定义
export function updateSCVariable(data) {
    return axios({
        url: '/lavic_agent/updateSCVariable',
        method: 'post',
        data: data
    })
}

//根据id查询感知组件下的参数定义
export function getSCVariableById(data) {
    return axios({
        url: '/lavic_agent/getSCVariableById',
        method: 'get',
        params: data
    })
}

//删除感知组件下的参数定义
export function deleteSCVariable(data) {
    return axios({
        url: '/lavic_agent/deleteSCVariable',
        method: 'post',
        params: data
    })
}

//添加感知组件下的感知范围集合
export function saveFldmdForSC(data) {
    return axios({
        url: '/lavic_agent/saveFldmdForSC',
        method: 'post',
        data: data
    })
}

//修改感知组件下的感知范围集合
export function updateFldmdforSC(data) {
    return axios({
        url: '/lavic_agent/updateFldmdforSC',
        method: 'post',
        data: data
    })
}

//删除感知组件下的感知范围集合
export function deleteFldmdforSC(data) {
    return axios({
        url: '/lavic_agent/deleteFldmdforSC',
        method: 'post',
        params: data
    })
}

//保存感知组件下感知范围集合下的感知范围
export function saveSCSmdforFldmd(data) {
    return axios({
        url: '/lavic_agent/saveSCSmdforFldmd',
        method: 'post',
        data: data
    })
}

//修改感知组件下感知范围集合下的感知范围
export function updateSCSmd(data) {
    return axios({
        url: '/lavic_agent/updateSCSmd',
        method: 'post',
        data: data
    })
}

//删除感知组件下感知范围集合下的感知范围
export function deleteSCSmd(data) {
    return axios({
        url: '/lavic_agent/deleteSCSmd',
        method: 'post',
        params: data
    })
}

//向某个agent中添加感知组件
export function saveScForAgent(data) {
    return axios({
        url: '/lavic_agent/saveScForAgent',
        method: 'post',
        params: data
    })
}

//通信协议栈获取到引擎的详情
export function getEngineByKey(data) {
    return axios({
        url: '/lavic-core/getEngineByKey',
        method: 'get',
        params: data
    })
}

//评估指标添加边
export function saveEdge(data) {
    return axios({
        url: '/lavic_agent/saveEdge',
        method: 'post',
        data: data
    })
}

//修改边
export function updateEdge(data) {
    return axios({
        url: '/lavic_agent/updateEdge',
        method: 'post',
        data: data
    })
}

//删除边
export function deleteEdge(data) {
    return axios({
        url: '/lavic_agent/deleteEdge',
        method: 'post',
        params: data
    })
}

//激活用户
export function activateUser(data) {
    return axios({
        url: '/lavic-user/activateUser',
        method: 'post',
        params: data
    })
}

//激活租户
export function activateTenant(data) {
    return axios({
        url: '/lavic-user/activateTenant',
        method: 'post',
        params: data
    })
}

//获取到所有用户
export function getAllUser(data) {
    return axios({
        url: '/lavic-user/getAllUser',
        method: 'get',
        params: data
    })
}


//重置密码
export function resetPassword(data) {
    return axios({
        url: '/lavic-user/resetPassword',
        method: 'post',
        params: data
    })
}
