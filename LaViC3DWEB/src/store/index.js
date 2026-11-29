import { createStore } from 'vuex';

const MAX_TERMINAL_DATA = 1200;

export default createStore ({
  state () {
    return {
      geojsonData: [],  //geojson数据
      debugData: false, //是否debug调试
      debugDataVis: false, //debug显示
      openScenarios: '',//想定列表选中的想定
      snrSinrMap: new Map (),//信噪比、信干比数组
      ferBerMap: new Map (),//误码率、误帧率、误比特率数组
      checkCommInsAgentId: '',//实例树中选中实实例存储选中的AgentId
      startSimlitionStatus: null,//启动状态
      operaFunCheckDoeInsId: '',//到选中的运行ID
      userCheckCampSig: '',//用户选中的参与方
      initInstance: new Map (),//选中的doe运行中的所有实例map
      mapViewer: null,//加载的地图对象
      showMJBIcon: '0',//是否显示军标的状态
      showColorCamp: false,//是否显示阵营颜色
      primitiveModel: new Map (),//存储的所有primitive加载的实例
      modelCampColor: new Map (),// 用于存储每个模型的颜色信息
      heartBeat: '',//心跳包
      pointPrimitiveColl: null,//primitive点集合
      linePrimitiveColl: null,//primitive线集合
      labelPrimitiveColl: null,//primitive标签集合
      billboardCollection: null,//primitive图标集合
      primitiveColl: null,//其他primitive集合，如面、模型
      reviewData: '', //是否为回放
      selectReviewDataId: '', //选中的回放数据ID
      updateSimlition: '', //是否打开想定
      commFERList: new Map (),//误码率、误帧率数组
      commVerList: new Map (),//信干比、信噪比数组
      modelUrlList: [],//三维模型库数组
      showEntityType: { type: 0, id: '' },//显示主页内容还是显示情报板或动作版
      runningTreeAgentData: [], //当前想定实例树的数据
      lineTypesShowList: [],//线型显示列表
      showStereoPerceptionDomain: true,
      subscribe: false,//是否订阅
      subscribeData: '',//订阅数据
      stepSizeTimeData: {},//步长时间数据
      allAgentPosition: [],//所有实例的位置信息
      separateInstanceList: [],//分离实例列表
      scenePhasedRadarData: [],//场景相控阵雷达数据
      checkSensorInfoData: {},//选中的感知域范围数据
      checkSensorId: '',//选中的感知域ID
      runningInsList: [],//实例树列表
      sarRadaImg: '',//sar雷达图片地址
      scoutData: {},//侦察数据
      updateInstanceTree: 0,//更新实例树
      doeChangeStatus: 1,//doe实例树变化状态
      simulationStatus: 'Unstart', //仿真状态
      oodaDebugListData: [], //选中uplot数据状态
      oodaTableList: [], //ooda处理table数据
      intervalvarData: null,//存储调试工具中OODA图表点击后要显示的另一个intervalvar表的数据
      isEditMode: false,//是否进入编辑模式
      editIsChangeWayPointPath: [],//存储编辑模式下改变路径的实例id
      entitiesToRemove: new Map(),//存储待删除的实体信息
      menuSelectedKeys: [],//存储菜单选中的key
      containerStatus: null,//存储容器状态数据
      exampleTreeDeleteData: '',//存储实例树删除数据
      terminalData: [],//存储终端数据
      terminalAppendChunk: [],//存储最近一次追加的终端数据批次
      terminalAppendVersion: 0,//终端数据追加版本号，用于增量消费
      customData: new Map(),//存储自定义参数
      instanceSelectCustomData: new Map(),//存储实例选中时自定义参数
      labelDisplayMap: new Map(),//存储标牌显示状态映射
      // 存储选中的实例信息，用于AI对话自动@
      selectedInstanceForMention: null,
      // AI刷新触发器，用于触发想定数据重新加载
      refreshTrigger: 0,
      userCurrentMode: '',//用户当前模式
      // AI聊天相关状态
      chatData: {
        files: [], // 存储上传的文件
        currentQuestion: '', // 当前问题
        chatHistory: [] // 聊天历史
      },
      //用户权限
      userPermission: null,
      // 每个想定对应的运行记录 recordSig 映射，避免使用 sessionStorage
      currentRecordSigMap: {},
      // 动作板临时路径草稿：仅前端/Vuex缓存，不落库
      // scopeKey: `${simulationSig}::${agentId}` -> { [wpsKey]: { wps, isTemp, updatedAt } }
      actionWaypointsDraft: {},
      // 页面缓存相关状态
      pageCache: {
        scenarioTable: {
          filterValue: {
            createdBy: '',
            simulationStatus: '',
            simulationName: ''
          },
          pageNum: 1,
          pageSize: 10,
          tableData: [],
          lastUpdateTime: null
        },
        doeDetails: {
          filterValue: {
            doe: '',
            status: '',
            simulationSig: '',
            timeValue: []
          },
          pageNum: 1,
          pageSize: 10,
          tableData: [],
          selectedRows: [],
          lastUpdateTime: null
        },
        scenarioCaseDetails: {
          userInput: '',
          uploadedFiles: [],
          selectedFunction: null,
          lastUpdateTime: null
        },
        mineModelList: {
          filterValue: {
            createdBy: '',
            participantFilter: '',
            searchQuery: ''
          },
          pageNum: 1,
          pageSize: 10,
          lastUpdateTime: null
        }
      },
      simulationServiceDown: false,
      simulationServiceDownMessage: '',
      allCampList: new Map(),//所有阵营列表
    }
  },
  mutations: {
    //同步操作
    // 用于更新state中的geojsonData
    SET_GEOJSON_DATA (state, data) {
      state.geojsonData = data;
    },
    //用户更新state中debugData
    SET_debugData (state, data) {
      state.debugData = data
    },
    //用户更新state中的debugDataVis
    SET_debugDataVis (state,data) {
      state.debugDataVis = data
    },
    //存储想定列表选中的想定
    SET_openScenarios (state, newData) {
      state.openScenarios = newData;
    },
    //SINR和SNR值的map
    SET_SNRSINRMap (state, newData) {
      state.snrSinrMap = newData;
    },
    //FER、FTR、BER值的map
    SET_FERBERMap (state, newData) {
      state.ferBerMap = newData;
    },    
    //选中实例存储选中的AgentId
    SET_checkCommInsAgentId (state, newData) {
      state.checkCommInsAgentId = newData;
    },
    //存储启动状态，实验设计中列表互斥，每次只能启动一个，实验设计启动与仿真启动互斥，每次只能启动一个
    SET_startSimlitionStatus (state, newData) {
      state.startSimlitionStatus = newData;
    },
    //存储选中的是哪个运行ID
    SET_operaFunCheckDoeInsId (state, newData) {
      state.operaFunCheckDoeInsId = newData;
    },
    //设置选中的参与方
    SET_userCheckCamp (state, newData) {
      state.userCheckCampSig = newData;
    },
    //切换doe时,以及初始加载时存储所有需要的实例 (不分阵营,后续会使用agentId来这个map中获取对应的iffcode)
    SET_initInstance (state, {key,value}) {
      state.initInstance.set (key, value); // 向Map中添加键值对
    },
    //加载地图后存储viewer对象
    SET_mapViewer (state, newData) {
      state.mapViewer = newData;
    },
    //清除加载的实例Map
    CLEAR_initInstance (state) {
      state.initInstance.clear ();
    },
    SET_reviewData (state,newData) {
      state.reviewData = newData;
    },
    SET_updateSimlition (state,newData) {
      state.updateSimlition = newData
    },
    //设置是否显示军标
    SET_showMJBIcon (state, newData) {
      state.showMJBIcon = newData;
    },
    //设置是否显示阵营颜色
    SET_showColorCamp (state,newData) {
      state.showColorCamp = newData;
    },
    //存储的所有primitive加载的模型
    SET_PrimitiveModel (state, {key,value}) {
      state.primitiveModel.set (key, value); // 向Map中添加键值对
    },
    //删除某一个primitive模型
    REMOVE_PrimitiveModel (state, key) {
      if  (state.primitiveModel.get(key)) {
        // let model = state.primitiveModel.get (key);
        state.primitiveModel.delete(key);
      }
    },
    //清除加载的primitive模型的Map
    CLEAR_PrimitiveModel (state) {
      state.primitiveModel.clear();
    },
    // 存储颜色信息
    SET_ModelCampColor (state, {key,value}) {
      state.modelCampColor.set (key,value);  
    },
     //删除某一个primitive模型颜色信息
     REMOVE_ModelCampColor (state, key) {
      if  (state.modelCampColor.get (key)) {
        // let model = state.primitiveModel.get (key);
        delete state.modelCampColor.get (key);
      }
    },
    //清除加载的primitive模型的Map颜色信息
    CLEAR_ModelCampColor (state) {
      state.modelCampColor.clear ();
    },
    //心跳包数据更新
    SET_heartBeat (state, newData) {
      state.heartBeat = newData;
    },
    // 设置primitive点集合
    SET_pointPrimitiveColl (state, newData) {
      state.pointPrimitiveColl = newData;
    },
    // 设置primitive线集合
    SET_linePrimitiveColl (state, newData) {
      state.linePrimitiveColl = newData;
    },
    // 设置primitive标签集合
    SET_labelPrimitiveColl (state, newData) {
      state.labelPrimitiveColl = newData;
    },
    // 设置primitive标签集合
    SET_BillboardCollection (state, newData) {
      state.billboardCollection = newData;
    },
    // 设置primitive集合
    SET_primitiveColl (state, newData) {
      state.primitiveColl = newData;
    },
    //存储信干比、信噪比
    SET_commVerList (state, {key,value}) {
      state.commVerList.set (key, value); // 向Map中添加键值对
    },
    //清除信干比、信噪比的Map
    CLEAR_commVerList (state) {
      state.commVerList.clear ();
    },
    //存储误码率、误帧率
    SET_commFERList (state, {key,value}) {
      state.commFERList.set (key, value); // 向Map中添加键值对
    },
    //清除误码率、误帧率的Map
    CLEAR_commFERList (state) {
      state.commFERList.clear ();
    },
    //存储三维模型库数组
    SET_modelUrlList (state, newData) {
      state.modelUrlList = newData;
    },
    //设置显示主页内容还是显示情报板或动作版
    SET_showEntityType (state, newData) {
      state.showEntityType = newData;
    },
    //设置当前想定实例树的数据
    SET_runningTreeAgentData (state, newData) {
      state.runningTreeAgentData = newData;
    },
    //设置线型显示列表
    SET_lineTypesShowList (state, newData) {
      state.lineTypesShowList = newData
    },
    SET_showStereoPerceptionDomain (state, newData) {
      state.showStereoPerceptionDomain = !!newData
    },
    //设置是否订阅
    SET_subscribe (state, newData) {
      state.subscribe = newData
    },
    //设置订阅数据
    SET_subscribeData (state, newData) {
      state.subscribeData = newData
    },
    //设置步长时间数据
    SET_stepSizeTimeData (state, newData) {
      state.stepSizeTimeData = newData
    },
    //设置所有实例的位置信息
    SET_allAgentPosition (state, newData) {
      state.allAgentPosition = newData
    },
    //设置分离实例列表
    SET_separateInstanceList (state, newData) {
      state.separateInstanceList = newData
    },
    //设置场景相控阵雷达数据
    SET_scenePhasedRadarData (state, newData) {
      state.scenePhasedRadarData = newData
    },
    //设置感知范围数据信息
    SET_sensorInfoData (state, newData) {
      state.checkSensorInfoData = newData
    },
    //设置选中的感知域ID
    SET_sensorId (state, newData) {
      state.checkSensorId = newData
    },
    //设置实例树列表
    SET_runningInsList (state, newData) {
      state.runningInsList = newData
    },
    //设置sar雷达图片地址
    SET_sarRadaImg (state, newData) {
      state.sarRadaImg = newData
    },
    //设置侦察数据
    SET_scoutData (state,newData) {
      state.scoutData = newData
    },
    //更新实例树
    SET_updateInstanceTree (state,newData) {
      state.updateInstanceTree = newData
    },
    //设置doe实例树变化状态
    SET_doeChangeStatus (state,newData) {
      state.doeChangeStatus = newData
    },
    //设置仿真状态
    SET_simulationStatus (state,newData) {
      state.simulationStatus = newData
    },
    //设置debug ooda数据状态
    SET_oodaDebugListData (state,newData) {
      state.oodaDebugListData = newData
    },
    //设置oodaTableList数据
    SET_oodaTableList (state,newData) {
      state.oodaTableList = newData
    },
    //设置选中的回放数据ID
    SET_selectReviewDataId (state,newData) {
      state.selectReviewDataId = newData
    },
    SET_intervalvarData (state, data) {
      state.intervalvarData = data;
    },
    //设置是否进入编辑模式
    SET_isEditMode (state, newData) {
      state.isEditMode = newData
    },
    //设置编辑模式下改变路径的实例id
    SET_editIsChangeWayPointPath (state, newData) {
      state.editIsChangeWayPointPath = newData
    },
    // 设置需要删除的实体信息
    SET_EntityToRemove (state, { key, type }) {
      state.entitiesToRemove.set(key, { type, timestamp: Date.now() });
    },
    // 更新需要删除的实体的Map
    UPDATE_EntitiesToRemove (state, entitiesToRemove) {
      state.entitiesToRemove = entitiesToRemove;
    },
    // 清空需要删除的实体Map
    CLEAR_EntitiesToRemove (state) {
      state.entitiesToRemove.clear();
    },
    // 设置菜单选中的key
    SET_menuSelectedKeys (state, newData) {
      state.menuSelectedKeys = newData
    },
    //设置容器状态数据
    SET_containerStatus (state, newData) {
      state.containerStatus = newData;
    },
    //设置实例树删除数据
    SET_exampleTreeDeleteData (state, newData) {
      state.exampleTreeDeleteData = newData;
    },
    //设置终端数据
    SET_terminalData (state, newData) {
      const normalized = Array.isArray(newData) ? newData : [];
      const next = normalized.length > MAX_TERMINAL_DATA
        ? normalized.slice(normalized.length - MAX_TERMINAL_DATA)
        : normalized;
      state.terminalData = next;
      state.terminalAppendChunk = next;
      state.terminalAppendVersion += 1;
    },
    // 追加终端数据（带长度上限，避免无限增长）
    APPEND_terminalData (state, payload) {
      const incoming = Array.isArray(payload) ? payload : [payload];
      if (incoming.length === 0) return;
      const base = Array.isArray(state.terminalData) ? state.terminalData : [];
      base.push(...incoming);
      if (base.length > MAX_TERMINAL_DATA) {
        base.splice(0, base.length - MAX_TERMINAL_DATA);
      }
      state.terminalData = base;
      state.terminalAppendChunk = incoming;
      state.terminalAppendVersion += 1;
    },
    //设置自定义参数
    SET_customData (state, newData) {
      state.customData = new Map(newData || []);
    },
    //设置实例选中时自定义参数
    SET_instanceSelectCustomData (state, newData) {
      state.instanceSelectCustomData = newData;
    },
    //清除感知域数据
    CLEAR_sensorInfoData (state) {
      state.checkSensorInfoData = null;
    },
    //清除步长时间数据
    CLEAR_stepSizeTimeData (state) {
      state.stepSizeTimeData = null;
    },
    //清除所有实例位置信息
    CLEAR_allAgentPosition (state) {
      state.allAgentPosition = [];
    },
    //清除自定义数据
    CLEAR_customData (state) {
      state.customData = new Map();
    },
    //清除终端数据
    CLEAR_terminalData (state) {
      state.terminalData = [];
      state.terminalAppendChunk = [];
      state.terminalAppendVersion += 1;
    },
    //清除侦察数据
    CLEAR_scoutData (state) {
      state.scoutData = null;
    },
    //清除场景相控阵雷达数据
    CLEAR_scenePhasedRadarData (state) {
      state.scenePhasedRadarData = [];
    },
    //清除sar雷达图片
    CLEAR_sarRadaImg (state) {
      state.sarRadaImg = '';
    },
    //清除SNR和SINR的map
    CLEAR_SNRSINRMap (state) {
      state.snrSinrMap.clear();
    },
    //清除FER和BER的map
    CLEAR_FERBERMap (state) {
      state.ferBerMap.clear();
    },
    //清除分离实例列表
    CLEAR_separateInstanceList (state) {
      state.separateInstanceList = [];
    },
    //清除实例选中时自定义参数
    CLEAR_instanceSelectCustomData (state) {
      state.instanceSelectCustomData.clear();
    },
    //存储标牌显示状态
    SET_labelDisplayMap (state, {key, value}) {
      state.labelDisplayMap.set(key, value);
    },
    //删除标牌显示状态
    REMOVE_labelDisplayMap (state, key) {
      if (state.labelDisplayMap.has(key)) {
        state.labelDisplayMap.delete(key);
      }
    },
    //清除所有标牌显示状态
    CLEAR_labelDisplayMap (state) {
      state.labelDisplayMap.clear();
    },
    //设置选中的实例信息用于AI对话自动@
    SET_selectedInstanceForMention (state, instanceData) {
      state.selectedInstanceForMention = instanceData;
    },
    //清除选中的实例信息
    CLEAR_selectedInstanceForMention (state) {
      state.selectedInstanceForMention = null;
    },
    // 触发刷新
    TRIGGER_refresh (state) {
      state.refreshTrigger = Date.now();
    },
    //设置用户权限
    SET_userPermission (state, newData) {
      state.userPermission = newData
    },
    // AI聊天相关mutations
    SET_chatFiles (state, files) {
      state.chatData.files = files;
    },
    ADD_chatFile (state, file) {
      state.chatData.files.push(file);
    },
    REMOVE_chatFile (state, index) {
      state.chatData.files.splice(index, 1);
    },
    SET_currentQuestion (state, question) {
      state.chatData.currentQuestion = question;
    },
    ADD_chatHistory (state, message) {
      state.chatData.chatHistory.push(message);
    },
    CLEAR_chatData (state) {
      state.chatData = {
        files: [],
        currentQuestion: '',
        chatHistory: []
      };
    },
    // 页面缓存相关 mutations
    SET_scenarioTableCache (state, cacheData) {
      state.pageCache.scenarioTable = {
        ...state.pageCache.scenarioTable,
        ...cacheData,
        lastUpdateTime: Date.now()
      };
    },
    CLEAR_scenarioTableCache (state) {
      state.pageCache.scenarioTable = {
        filterValue: {
          createdBy: '',
          simulationStatus: '',
          simulationName: ''
        },
        pageNum: 1,
        pageSize: 10,
        tableData: [],
        totalElements: 0,
        lastUpdateTime: null
      };
    },
    UPDATE_scenarioTableFilter (state, filterData) {
      state.pageCache.scenarioTable.filterValue = {
        ...state.pageCache.scenarioTable.filterValue,
        ...filterData
      };
      state.pageCache.scenarioTable.lastUpdateTime = Date.now();
    },
    UPDATE_scenarioTablePagination (state, paginationData) {
      state.pageCache.scenarioTable.pageNum = paginationData.pageNum || state.pageCache.scenarioTable.pageNum;
      state.pageCache.scenarioTable.pageSize = paginationData.pageSize || state.pageCache.scenarioTable.pageSize;
      state.pageCache.scenarioTable.lastUpdateTime = Date.now();
    },
    SET_scenarioTableData (state, tableData) {
      state.pageCache.scenarioTable.tableData = tableData;
      state.pageCache.scenarioTable.lastUpdateTime = Date.now();
    },
    SET_scenarioTableTotal (state, total) {
      state.pageCache.scenarioTable.totalElements = typeof total === 'number' ? total : 0;
      state.pageCache.scenarioTable.lastUpdateTime = Date.now();
    },
    // DoE详情页面缓存相关 mutations
    SET_doeDetailsCache (state, cacheData) {
      state.pageCache.doeDetails = {
        ...state.pageCache.doeDetails,
        ...cacheData,
        lastUpdateTime: Date.now()
      };
    },
    CLEAR_doeDetailsCache (state) {
      state.pageCache.doeDetails = {
        filterValue: {
          doe: '',
          status: '',
          simulationSig: '',
          timeValue: []
        },
        pageNum: 1,
        pageSize: 10,
        tableData: [],
        selectedRows: [],
        lastUpdateTime: null
      };
    },
    UPDATE_doeDetailsFilter (state, filterData) {
      state.pageCache.doeDetails.filterValue = {
        ...state.pageCache.doeDetails.filterValue,
        ...filterData
      };
      state.pageCache.doeDetails.lastUpdateTime = Date.now();
    },
    UPDATE_doeDetailsPagination (state, paginationData) {
      state.pageCache.doeDetails.pageNum = paginationData.pageNum || state.pageCache.doeDetails.pageNum;
      state.pageCache.doeDetails.pageSize = paginationData.pageSize || state.pageCache.doeDetails.pageSize;
      state.pageCache.doeDetails.lastUpdateTime = Date.now();
    },
    // scenarioCaseDetails 页面缓存相关 mutations
    SET_scenarioCaseDetailsCache (state, cacheData) {
      state.pageCache.scenarioCaseDetails = {
        ...state.pageCache.scenarioCaseDetails,
        ...cacheData,
        lastUpdateTime: Date.now()
      };
    },
    CLEAR_scenarioCaseDetailsCache (state) {
      state.pageCache.scenarioCaseDetails = {
        userInput: '',
        uploadedFiles: [],
        selectedFunction: null,
        lastUpdateTime: null
      };
    },
    // mineModelList 页面缓存相关 mutations
    SET_mineModelListCache (state, cacheData) {
      state.pageCache.mineModelList = {
        ...state.pageCache.mineModelList,
        ...cacheData,
        lastUpdateTime: Date.now()
      };
    },
    SET_mineModelListFilters (state, filterData) {
      state.pageCache.mineModelList.filterValue = {
        ...state.pageCache.mineModelList.filterValue,
        ...filterData
      };
      state.pageCache.mineModelList.lastUpdateTime = Date.now();
    },
    SET_mineModelListPagination (state, paginationData) {
      state.pageCache.mineModelList.pageNum = paginationData.pageNum || state.pageCache.mineModelList.pageNum;
      state.pageCache.mineModelList.pageSize = paginationData.pageSize || state.pageCache.mineModelList.pageSize;
      state.pageCache.mineModelList.lastUpdateTime = Date.now();
    },
    CLEAR_mineModelListCache (state) {
      state.pageCache.mineModelList = {
        filterValue: {
          createdBy: '',
          participantFilter: '',
          searchQuery: ''
        },
        pageNum: 1,
        pageSize: 10,
        lastUpdateTime: null
      };
    },
    SET_doeDetailsData (state, tableData) {
      state.pageCache.doeDetails.tableData = tableData;
      state.pageCache.doeDetails.lastUpdateTime = Date.now();
    },
    SET_doeDetailsSelectedRows (state, selectedRows) {
      state.pageCache.doeDetails.selectedRows = selectedRows;
      state.pageCache.doeDetails.lastUpdateTime = Date.now();
    },
    //设置用户当前模式
    SET_userCurrentMode (state, newData) {
      state.userCurrentMode = newData;
    },
    // 记录每个想定的当前 recordSig（运行名称），用于跨组件共享
    SET_currentRecordSig (state, payload) {
      const { simulationSig, recordSig } = payload || {};
      if (!simulationSig) return;
      state.currentRecordSigMap[simulationSig] = recordSig || '';
    },
    // 清空 recordSig 映射
    CLEAR_currentRecordSigMap (state) {
      state.currentRecordSigMap = {};
    },
    UPSERT_actionWaypointsDraft (state, payload) {
      const { scopeKey, wpsKey, wps, isTemp } = payload || {};
      if (!scopeKey || !wpsKey || !Array.isArray(wps)) return;
      if (!state.actionWaypointsDraft[scopeKey]) {
        state.actionWaypointsDraft[scopeKey] = {};
      }
      state.actionWaypointsDraft[scopeKey][wpsKey] = {
        wps,
        isTemp: !!isTemp,
        updatedAt: Date.now()
      };
    },
    REMOVE_actionWaypointsDraft (state, payload) {
      const { scopeKey, wpsKey } = payload || {};
      if (!scopeKey || !wpsKey) return;
      if (!state.actionWaypointsDraft[scopeKey]) return;
      delete state.actionWaypointsDraft[scopeKey][wpsKey];
    },
    CLEAR_actionWaypointsDraftScope (state, scopeKey) {
      if (!scopeKey) return;
      delete state.actionWaypointsDraft[scopeKey];
    },
    SET_simulationServiceDown (state, newData) {
      state.simulationServiceDown = !!newData;
    },
    SET_simulationServiceDownMessage (state, newData) {
      state.simulationServiceDownMessage = typeof newData === 'string' ? newData : '';
    },
    //设置所有阵营列表
    SET_allCampList (state, newData) {
      state.allCampList = newData || new Map();
    },

  },
  
  actions: {
    // 可以在这里定义异步操作或复杂的同步操作

  },
  getters: {
    // 获取到设置中加载的下拉面板数组
    getGeojsonData: state => state.geojsonData,
    //获取debug是否加载
    getdebugData: state => state.debugData,
    //获取debuger实现显示
    getdebugDataVis: state => state.debugDataVis,
    // 获取到存储的选中的想定id
    getopenScenarios: state => state.openScenarios,
    // 获取SNR和SINR的map
    getSnrSinrMap: state => state.snrSinrMap,
    // 获取FER、BER、FTR的map
    getFerBerMap: state => state.ferBerMap,
    // 选中实例存储选中的AgentId
    getCheckCommInsAgentId: state => state.checkCommInsAgentId,
    // 获取到启动状态，是未启动状态还是启动的仿真或者启动的实验设计
    getStartSimlitionStatus: state => state.startSimlitionStatus,
    //获取到选中的运行ID
    getOperaFunCheckDoeInsId: state => state.operaFunCheckDoeInsId,
    //获取到选中的参与方
    getUserCheckCampSig: state => state.userCheckCampSig,
    //获取到页面中的所有实例
    getInitInstance: state => state.initInstance,
    //获取到页面中的所有primitive加载的模型
    getPrimitiveModel: state => state.primitiveModel,
    // 获取模型颜色
    getModelCampColor: (state) => state.modelCampColor,
    //获取到地图对象
    getMapViewer: state => state.mapViewer,
    //获取到是否显示军标
    getshowMJBIcon: state => state.showMJBIcon,
    //获取到是否显示阵营
    getshowColorCamp: state =>state.showColorCamp,
    //获取到心跳数据
    getheartBeat: state => state.heartBeat,
    //获取到primitive点集合
    getPointPrimitiveColl: state => state.pointPrimitiveColl,
    //获取到primitive线集合
    getLinePrimitiveColl: state => state.linePrimitiveColl,
    //获取到primitive标签集合
    getLabelPrimitiveColl: state => state.labelPrimitiveColl,
    //获取到primitive图标集合
    getBillboardCollection: state => state.billboardCollection,
    //获取到primitive集合
    getPrimitiveColl: state => state.primitiveColl,
    //获取回放状态
    getReviewData: state => state.reviewData,
    //获取打开想定状态
    getUpdateSimlition: state => state.updateSimlition,
    //获取到误码率、误帧率
    getCommFERList: state => state.commFERList,
    //获取到信干比、信噪比
    getCommVerList: state => state.commVerList,
    // 获取到三维模型库数组
    getModelUrlList: state => state.modelUrlList,
    //获取显示主页内容还是显示情报板或动作版
    getShowEntityType: state => state.showEntityType,
    //获取当前想定实例树的数据
    getRunningTreeAgentData: state => state.runningTreeAgentData,
    //获取线型显示列表
    getLineTypesShowList: state => state.lineTypesShowList,
    getShowStereoPerceptionDomain: state => state.showStereoPerceptionDomain,
    //获取是否订阅
    getIsSubscribe: state => state.subscribe,
    //获取订阅数据  
    getSubscribeData: state => state.subscribeData,
    //获取步长时间数据
    getStepSizeTimeData: state => state.stepSizeTimeData,
    //获取所有实例的位置信息
    getAllAgentPosition: state => state.allAgentPosition,
    //获取分离实例列表
    getSeparateInstanceList: state => state.separateInstanceList,
    //获取场景相控阵雷达数据
    getScenePhasedRadarData: state => state.scenePhasedRadarData,
    //获取感知范围数据信息
    getCheckSensorInfoData: state => state.checkSensorInfoData,
    //获取选中的感知域ID
    getCheckSensorId: state => state.checkSensorId,
    //获取实例树列表
    getRunningInsList: state => state.runningInsList,
    //获取sar雷达图片地址
    getSarRadaImg: state => state.sarRadaImg,
    //获取侦察数据
    getScoutData: state => state.scoutData,
    //获取更新实例树
    getUpdateInstanceTree: state => state.updateInstanceTree,
    //获取doe实例树变化状态
    getDoeChangeStatus: state => state.doeChangeStatus,
    //获取仿真状态
    getSimulationStatus: state => state.simulationStatus,
    //获取debugger状态
    getOodaDebugListData: state=> state.oodaDebugListData,
    //获取oodaTable数据
    getOodaTableList: state => state.oodaTableList,
    //获取选中的回放数据ID
    getSelectReviewDataId: state => state.selectReviewDataId,
    //获取OODA图表点击后要显示的另一个intervalvar表的数据
    getIntervalvarData: state => state.intervalvarData,
    //获取是否进入编辑模式
    getIsEditMode: state => state.isEditMode,
    //获取编辑模式下改变路径的实例id
    getEditIsChangeWayPointPath: state => state.editIsChangeWayPointPath,
    // 获取需要删除的实体Map
    getEntitiesToRemove: state => state.entitiesToRemove,
    // 获取菜单选中的key
    getMenuSelectedKeys: state => state.menuSelectedKeys,
    //获取容器状态数据
    getContainerStatus: state => state.containerStatus,
    //获取实例树删除数据
    getExampleTreeDeleteData: state => state.exampleTreeDeleteData,
    //获取终端数据
    getTerminalData: state => state.terminalData,
    //获取最近一次追加的终端数据批次
    getTerminalAppendChunk: state => state.terminalAppendChunk,
    //获取终端数据追加版本号
    getTerminalAppendVersion: state => state.terminalAppendVersion,
    //获取自定义参数
    getCustomData: state => state.customData,
    //获取实例选中时自定义参数
    getInstanceSelectCustomData: state => state.instanceSelectCustomData,
    //获取标牌显示状态映射
    getLabelDisplayMap: state => state.labelDisplayMap,
    //获取选中的实例信息用于AI对话自动@
    getSelectedInstanceForMention: state => state.selectedInstanceForMention,
    // 获取刷新触发器
    getRefreshTrigger: state => state.refreshTrigger,
    // 页面缓存相关 getters
    getScenarioTableCache: state => state.pageCache.scenarioTable,
    getScenarioTableFilter: state => state.pageCache.scenarioTable.filterValue,
    getScenarioTablePagination: state => ({
      pageNum: state.pageCache.scenarioTable.pageNum,
      pageSize: state.pageCache.scenarioTable.pageSize
    }),
    getScenarioTableData: state => state.pageCache.scenarioTable.tableData,
    getScenarioTableLastUpdateTime: state => state.pageCache.scenarioTable.lastUpdateTime,
    // DoE详情页面缓存相关 getters
    getDoeDetailsCache: state => state.pageCache.doeDetails,
    getDoeDetailsFilter: state => state.pageCache.doeDetails.filterValue,
    getDoeDetailsPagination: state => ({
      pageNum: state.pageCache.doeDetails.pageNum,
      pageSize: state.pageCache.doeDetails.pageSize
    }),
    getDoeDetailsData: state => state.pageCache.doeDetails.tableData,
    getDoeDetailsSelectedRows: state => state.pageCache.doeDetails.selectedRows,
    getDoeDetailsLastUpdateTime: state => state.pageCache.doeDetails.lastUpdateTime,
    // scenarioCaseDetails 页面缓存相关 getters
    getScenarioCaseDetailsCache: state => state.pageCache.scenarioCaseDetails,
    getScenarioCaseDetailsUserInput: state => state.pageCache.scenarioCaseDetails.userInput,
    getScenarioCaseDetailsUploadedFiles: state => state.pageCache.scenarioCaseDetails.uploadedFiles,
    getScenarioCaseDetailsSelectedFunction: state => state.pageCache.scenarioCaseDetails.selectedFunction,
    getScenarioCaseDetailsLastUpdateTime: state => state.pageCache.scenarioCaseDetails.lastUpdateTime,
    // mineModelList 页面缓存相关 getters
    getMineModelListCache: state => state.pageCache.mineModelList,
    getMineModelListFilters: state => state.pageCache.mineModelList.filterValue,
    getMineModelListPagination: state => ({
      pageNum: state.pageCache.mineModelList.pageNum,
      pageSize: state.pageCache.mineModelList.pageSize
    }),
    getMineModelListLastUpdateTime: state => state.pageCache.mineModelList.lastUpdateTime,
    // 获取用户当前模式
    getUserCurrentMode: state => state.userCurrentMode,
    // 获取每个想定的 recordSig 映射
    getCurrentRecordSigMap: state => state.currentRecordSigMap,
    //获取用户权限
    getUserPermission: state => state.userPermission,
    getActionWaypointsDraft: state => state.actionWaypointsDraft,
    getSimulationServiceDown: state => state.simulationServiceDown,
    getSimulationServiceDownMessage: state => state.simulationServiceDownMessage,
    //获取所有阵营列表
    getAllCampList: state => state.allCampList,
  }
});
