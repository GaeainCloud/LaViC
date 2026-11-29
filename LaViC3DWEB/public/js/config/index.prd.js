(() => {
  const lavicDeploymentHost = window.location.hostname;
  const lavicHttpProtocol = window.location.protocol === 'https:' ? 'https:' : 'http:';
window.BaseUrl = `${lavicHttpProtocol}//${lavicDeploymentHost}:7980/api/v1`; //后台静态服务
window.wsUrl = `${lavicDeploymentHost}:7980/`; //后端接入gaeactor的接口
window.tacviewBridgeControlUrl = 'auto'; //Tacview桥接工具控制接口，auto表示使用当前网页主机的42673端口
window.tacviewListenAddress = '0.0.0.0:42674'; //Tacview实时遥测监听地址
window.tacviewAutoConnectEnabled = true; //想定启动或切换运行记录后自动尝试连接Tacview桥接工具
window.reviewUrl = `${lavicHttpProtocol}//${lavicDeploymentHost}:19088`;
window.chatUrl = 'http://127.0.0.1:7861'; //问答请求路径
window.GaeaFKFD = 'ws://127.0.0.1:38092' //gaeactorFDFD日志websocket
window.GaeaUrl = 'http://127.0.0.1:38087'; //gaeactor38087s
window.Gaea88Url = window.reviewUrl; //gaeactor38088接口，启动
window.Gaea89Url = 'http://127.0.0.1:38089'; //gaeactor38089
window.Gaea90 = 'ws://127.0.0.1:38090' //gaeactor日志websocket
window.Gaea = 'ws://127.0.0.1:31769'; //gaeactor仿真websocket接口
window.Gaea71 = 'ws://127.0.0.1:31771'; //回放接口，部署时，需要把ip改为部署的ip，端口不变！！！！！回放接口，部署时，需要把ip改为部署的ip，端口不变！！！！！回放接口，部署时，需要把ip改为部署的ip，端口不变！！！！！
window.offLineMap = 'http://127.0.0.1:8080'; //离线地图地址
window.d3Upload = '';//知识图谱
window.toMainUrl = 'http://127.0.0.1:5173/#/loginVaild';//跳转到208总集项目的主页
window.toOutherUrl = `${lavicHttpProtocol}//${lavicDeploymentHost}:7990`;
window.neo4jUrl = '';//neo4j数据库地址
window.oodaPage = 'http://127.0.0.1:7991/#/oodaShowPage';//OODA网页面，每次部署必改！！！！！！！！！改为部署的ip和端口 ！！！！OODA网页面，每次部署必改！！！！！！！！！改为部署的ip和端口OODA网页面，每次部署必改！！！！！！！！！改为部署的ip和端口
window.isDebugger = true;//是否为docker或本地的gaeactor启动想定
window.isShowDebugGetDataBtn = true;//是否显示doe批次中的获取数据按钮
window.isOutLine = false;//是否是离线地图模式
window.cesiumIonToken = '';
window.cesiumIonCommonMapToken = '';
window.cesiumIonGeoRegionToken = '';
window.mapboxAccessToken = '';
window.mapboxOodaAccessToken = '';
window.mine = false; //是否为矿大
window.titleLogo = false; // 是否显示公司logo
window.isShow3dTiles = false; //是否显示3dTiles建筑
window.sarRadaImgUrl = 'http://127.0.0.1:7989/data/tiles/'; //sar雷达的图片服务地址
window.requestType = 'unified'; // 请求类型,unified为统一服务模式，micro为微服务模式
window.isHttps = window.location.protocol === 'https:'; //是否为https模式
window.AI_BOT_ID_1 = '7476303504102408209'; // 编辑模式下AI助手的botId
window.AI_BOT_ID_2 = '7476303504102408208'; // 运行模式下AI助手的botId，决策助手
window.to939SimulationSig = 'sostep_229474738056458240'; // 939想定的simulationSig
window.boxAdminUserId = '229023529002975232';//想定案例页面查询管理员的用户ID
window.isShowLogo = false; // 是否显示logo
window.isShowlogoAI = window.isShowLogo; // 兼容旧版标题开关
window.isShowAI = false; // 是否显示AI助手
//重要的事情说三遍

})();
