package com.gaea.util.redis;


import com.gaea.doe.redis.OODAStatus;
import com.gaea.service.doe.PortService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;
import redis.clients.jedis.Jedis;
import redis.clients.jedis.JedisPool;
import redis.clients.jedis.JedisPoolConfig;

import javax.annotation.PostConstruct;
import java.util.List;
import java.util.concurrent.CopyOnWriteArrayList;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.logging.Logger;

/**
 * The type Redis util.
 */
@Component
public class RedisUtil {

    @Autowired
    private PortService portService;


    private static final Logger logger = Logger.getLogger(RedisUtil.class.getName());

    //Redis服务器IP
//
//    private static String ADDR = "192.168.31.213";
//
//    //Redis的端口号
//    private static int PORT = 16379;

    @Value("${Gaeactor.redis.authentication:${Gaeactor.redisPwd:}}")
    private String redisAuth;

    //访问密码
    private static String AUTH = "";

    //可用连接实例的最大数目，默认值为8；
    //如果赋值为-1，则表示不限制；如果pool已经分配了maxActive个jedis实例，则此时pool的状态为exhausted(耗尽)。
    private static int MAX_ACTIVE = 1024;

    //控制一个pool最多有多少个状态为idle(空闲的)的jedis实例，默认值也是8。
    private static int MAX_IDLE = 200;

    //等待可用连接的最大时间，单位毫秒，默认值为-1，表示永不超时 。如果超过等待时间，则直接抛出JedisConnectionException；
    private static int MAX_WAIT = 10000;

    private static int TIMEOUT = 10000;

    //在borrow一个jedis实例时，是否提前进行validate操作；如果为true，则得到的jedis实例均是可用的；
    private static boolean TEST_ON_BORROW = true;

    private static JedisPool jedisPool = null;
    private static String currentIp;
    private static int currentPort = -1;


    /**
     * The Executor service.
     */
// 创建一个线程池
    ExecutorService executorService = Executors.newFixedThreadPool(20);

    //定时更新列表
    private static List<OODAStatus> updateOODAList = new CopyOnWriteArrayList<OODAStatus>();

//    private static Timer timer = new Timer(); // 定时器对象

    // 在类级别定义一个标志，用于跟踪代码是否已经执行过
    private static AtomicBoolean isFirstExecution = new AtomicBoolean(true);

    @PostConstruct
    private void initRedisAuth() {
        AUTH = redisAuth == null ? "" : redisAuth;
    }

    /**
     * Gets jedis.
     *
     * @param ip   the ip
     * @param port the port
     * @return the jedis
     */
// 获取Jedis实例
    public synchronized static Jedis getJedis(String ip, int port) {
        initializeJedisPool(ip, port);
        return jedisPool.getResource();
    }

    // 初始化JedisPool
    private static void initializeJedisPool(String ip, int port) {
        if (jedisPool != null && ip.equals(currentIp) && port == currentPort) {
            return;
        }
        if (jedisPool != null) {
            try {
                jedisPool.close();
            } catch (Exception ignored) {
            }
        }
        JedisPoolConfig jedisPoolConfig = new JedisPoolConfig();
        jedisPoolConfig.setMaxTotal(MAX_ACTIVE);
        jedisPoolConfig.setMaxIdle(MAX_IDLE);
        jedisPoolConfig.setMaxWaitMillis(MAX_WAIT);
        jedisPoolConfig.setTestOnBorrow(TEST_ON_BORROW);

        jedisPool = new JedisPool(jedisPoolConfig, ip, port, TIMEOUT, AUTH);
        currentIp = ip;
        currentPort = port;
    }

    public synchronized static Jedis createSubscriptionJedis(String ip, int port) {
        Jedis jedis = new Jedis(ip, port, TIMEOUT);
        if (AUTH != null && !AUTH.isEmpty()) {
            jedis.auth(AUTH);
        }
        return jedis;
    }


    //初始化redis连接池
//    static {
//        JedisPoolConfig config = new JedisPoolConfig();
//        config.setMaxIdle(MAX_IDLE);
//        config.setMaxWaitMillis(MAX_WAIT);
//        config.setTestOnBorrow(TEST_ON_BORROW);
//        //配置，IP，端口，超时时间，密码
//        jedisPool = new JedisPool(config, ADDR, PORT, TIMEOUT, AUTH);
//    }
//
//    //获取Jedis实例
//    public synchronized static Jedis getJedis(String ip, int port) {
//        JedisPoolConfig config = new JedisPoolConfig();
//        config.setMaxIdle(MAX_IDLE);
//        config.setMaxWaitMillis(MAX_WAIT);
//        config.setTestOnBorrow(TEST_ON_BORROW);
//        //配置，IP，端口，超时时间，密码
//        jedisPool = new JedisPool(config, ip, port, TIMEOUT, AUTH);
//        if (jedisPool != null) {
//            Jedis jedis = jedisPool.getResource();
//            return jedis;
//        } else {
//            return null;
//        }
//    }

    /**
     * Return resource.
     *
     * @param jedis the jedis
     */
//释放jedis资源
    public static void returnResource(Jedis jedis) {
        if (jedis != null) {
            jedisPool.returnResource(jedis);
        }
    }


//    public void subscribe(String ip, int port, AgentInstClient client, String doeInstanceSig, String copyFileNo) {
//
//        AtomicBoolean isRunning = new AtomicBoolean(true);
//
//        // 异步订阅任务
//        Callable<Void> subscribe = new Callable<Void>() {
//            @Override
//            public Void call() throws Exception {
//                Jedis jedis = RedisUtil.getJedis(ip, port);
//                Jedis jedis1 = RedisUtil.getJedis(ip, port);
//                jedis1.select(9);
//                logger.info(doeInstanceSig + "       订阅任务开始");
//
//                // 创建一个订阅者对象
//                JedisPubSub jedisPubSub = new JedisPubSub() {
//                    @Override
//                    public void onMessage(String channel, String message) {
//                        ObjectMapper mapper = new ObjectMapper();
//                        try {
//                            OODAStatus ooda = mapper.readValue(message, OODAStatus.class);
//                            //获取状态
//                            String oodaStatus = ooda.getOoda_status();
//                            String key = ooda.getSrc_dst_hashkey();
//                            String oodaType = ooda.getOoda_type_fieldkey();
//
//                            if(oodaStatus.equals("finished")) {
//                                System.out.println(doeInstanceSig + "    的" + oodaStatus);
//                                Thread.sleep(2000);
//                            }
//
////                            logger.info("订阅数据---------" + oodaStatus);
//
//                            switch (oodaStatus) {
//                                //新增单次触发的边信息  对应的ooda【单次触发的边信息，目前均为此，例如发射a_launch / 爆炸 a_explode / 生命周期结束 a_lifeend / 目标指派 d_handletarget 】
//                                case "add_by_single_tirgger":
//                                    // 从Redis中获取数据
////                                    logger.info("-------------------------新增单个节点------------------------------");
//                                    String hget = jedis1.hget(key, oodaType);
//                                    if (hget != null) {
//                                        NeoData node = getNode(hget, mapper, client);
//                                        NeoRelationshipProperty relation = node.getRelation();
//                                        List<NeoNodeProperty> nodes = node.getNodes();
//                                        if (!Neo4jUtils.checkRelationshipExists(nodes.get(0).getId(), nodes.get(1).getId(),nodes.get(0).getCopyNo(),nodes.get(1).getCopyNo(), nodes.get(0).getDoeInstanceSig(), nodes.get(1).getDoeInstanceSig(), relation.getOodaType())) {
//                                            relation.setCount(1);
//                                            node.setRelation(relation);
//                                            Neo4jUtils.createNodesAndRelationships(node);
//                                        }
//                                    }
//                                    break;
//                                //新增周期触发的边信息  对应的ooda【被感知 o1_senseby / 敌我识别请求 o2_iffrequest / 敌我识别响应 o2_iffresponse / 拦截 a_intercept / 压制 a_suppress / 干扰 a_interfere】
//                                case "add_by_period_tirgger":
////                                    logger.info("-------------------------新增周期节点------------------------------");
//                                    // 从Redis中获取数据
//                                    String addPeriodData = jedis1.hget(key, oodaType);
//                                    if (addPeriodData != null) {
//                                        NeoData addPeriodNode = getNode(addPeriodData, mapper, client);
//                                        List<NeoNodeProperty> nodes = addPeriodNode.getNodes();
//                                        NeoRelationshipProperty addPeriodRelation = addPeriodNode.getRelation();
//                                        if (!Neo4jUtils.checkRelationshipExists(nodes.get(0).getId(), nodes.get(1).getId(),nodes.get(0).getCopyNo(),nodes.get(1).getCopyNo(),  nodes.get(0).getDoeInstanceSig(), nodes.get(1).getDoeInstanceSig(), addPeriodRelation.getOodaType())) {
//                                            addPeriodRelation.setCount(1);
//                                            addPeriodNode.setRelation(addPeriodRelation);
//                                            Neo4jUtils.createNodesAndRelationships(addPeriodNode);
//
//                                        }
//                                        updateOODAList.add(ooda);
//                                    }
//                                    if (updateOODAList != null & updateOODAList.size() != 0 && isFirstExecution.getAndSet(false)) {
////                                        logger.info("--------只执行一次------------列表数量---" + updateOODAList.size());
//                                        //添加完之后创建定时器
//                                        Date date = new Date(System.currentTimeMillis() + 5000);
//
//                                        new Timer(false).schedule(
//                                                new TimerTask() {
//                                                    @Override
//                                                    public void run() {
//                                                        try {
////                                                            logger.info("----------------------------更新节点------------------------------------");
////                                                            logger.info(key + "   " + updateOODAList.size());
//                                                            for (OODAStatus status : updateOODAList) {
////                                                                logger.info("--------------更新 " + status.getSrc_dst_hashkey() + "---" + status.getOoda_status() + "---" + status.getOoda_type_fieldkey() + "具体节点-----------------------");
//                                                                String updateKey = status.getSrc_dst_hashkey();
//                                                                String updateType = status.getOoda_type_fieldkey();
//                                                                // 判断字段是否存在
//                                                                String addPeriodData = jedis1.hget(updateKey, updateType);
////                                                                logger.info("redis中拿到的数据 --" + addPeriodData);
//                                                                if (addPeriodData != null) {
//                                                                    NeoData addPeriodNode = getNode(addPeriodData, mapper, client);
//                                                                    List<NeoNodeProperty> nodes = addPeriodNode.getNodes();
//                                                                    NeoRelationshipProperty addPeriodRelation = addPeriodNode.getRelation();
////                                                                    if (!Neo4jUtils.checkRelationshipExists(nodes.get(0).getId(), nodes.get(1).getId(), addPeriodRelation.getOodaType())) {
//                                                                    addPeriodNode.setRelation(addPeriodRelation);
//                                                                    Neo4jUtils.updateNodeAndRelationship(addPeriodNode);
////                                                                    }
//                                                                }
//                                                            }
//                                                        } catch (Exception e) {
////                                                    e.printStackTrace();
//                                                            logger.info("判断数据是否存在出错");
//                                                        }
//                                                    }
//                                                }, date, 5000);
//                                    }
//                                    break;
//                                //更新单次触发的边信息【暂无 不做更新】
//                                case "update_by_single_tirgger":
//                                    //停止状态
//                                    break;
//                                //更新周期触发的边信息
//                                case "update_by_period_tirgger":
//                                case "remove_by_single_tirgger":
//                                    //错误状态
//                                    break;
//                                //移除周期触发的边信息
//                                case "remove_by_period_tirgger":
//                                    //错误状态
//////                                     从Redis中获取数据
////                                    logger.info("------------------------------删除节点----------------------------------");
//////                                    logger.info(updateOODAList.size());
////                                    logger.info(ooda.getSrc_dst_hashkey());
////                                    String src = "";
////                                    String dst = "";
////                                    String ref = "";
////                                    for (OODAStatus status : updateOODAList) {
////                                        if (status.getSrc_dst_hashkey().equals(ooda.getSrc_dst_hashkey())) {
////                                            String srcDst = ooda.getSrc_dst_hashkey();
////                                            String[] split = srcDst.split("/");
////                                            src = split[1];
////                                            dst = split[2];
////                                            ref = ooda.getOoda_type_fieldkey();
////                                        }
////                                    }
////                                    Neo4jUtils.deleteRelationship(src, dst, ref);
////
////
////                                    updateOODAList.removeIf(oodaData -> oodaData.getSrc_dst_hashkey().equals(ooda.getSrc_dst_hashkey()));
//////                                    logger.info(updateOODAList.size());
////                                    logger.info("关系删除  " + oodaStatus);
//                                    break;
//                                case "finished":
//                                    System.out.println("------------------------------结束 " + doeInstanceSig + "------------------------------");
//                                    isRunning.set(false);
//                                    Future future = CommonData.futureList.get(doeInstanceSig);
//                                    future.cancel(true);
//                                    if (future.isCancelled()) {
//                                        CommonData.futureList.remove(doeInstanceSig);
//                                    }
//                                    //关闭线程
//                                    CommonData.doeInstStatues.replace(doeInstanceSig, "exit");
//
//                                default:
//                                    //未定义状态
//                                    break;
//                            }
//
//                        } catch (Exception e) {
//                            e.printStackTrace();
//                            logger.info("未知错误");
//                        }
//                    }
//
//                    private NeoData getNode(String message, ObjectMapper mapper, AgentInstClient client) throws JsonProcessingException {
//                        OODAData oodaData = mapper.readValue(message, OODAData.class);
//                        OODAContent oodaContent = oodaData.getOoda_content();
//
//                        //创建起始点
//                        NeoNodeProperty startNode = new NeoNodeProperty();
//                        startNode.setId(oodaData.getSrc());
//                        startNode.setHight(oodaContent.getSrc_hgt());
//                        startNode.setLatitude(oodaContent.getSrc_lat());
//                        startNode.setLongitude(oodaContent.getSrc_lon());
//                        startNode.setSimTime(oodaContent.getSrc_sim_time());
//                        startNode.setReference(oodaContent.getSrc_ref());
//                        startNode.setDoeInstanceSig(doeInstanceSig);
//                        startNode.setCopyNo(copyFileNo);
//
//                        if (!oodaData.getSrc().contains("tgtfsn_id_")) {
//                            //获取起始点实例信息
//                            Map<Object, Object> start = (Map<Object, Object>) client.getInstanceByAgentId(oodaData.getSrc()).getData();
//                            AgentInstance startInstance = mapper.convertValue(start, AgentInstance.class);
//                            if (startInstance != null && startInstance.getModelUrlSymbols() != null && startInstance.getModelUrlSymbols().get(0) != null) {
//                                startNode.setIcon(startInstance.getModelUrlSymbols().get(0).getSymbolName());
//                            }
//                            startNode.setName(startInstance.getAgentName());
//                        } else {
//                            startNode.setIcon("unknown");
//                            startNode.setName("unknown");
//                        }
//
//                        //创建终止点
//                        //获取终止点实例信息
//
//                        NeoNodeProperty endNode = new NeoNodeProperty();
//                        endNode.setId(oodaData.getDst());
//                        endNode.setHight(oodaContent.getDst_hgt());
//                        endNode.setLatitude(oodaContent.getDst_lat());
//                        endNode.setLongitude(oodaContent.getDst_lon());
//                        endNode.setSimTime(oodaContent.getDst_sim_time());
//                        endNode.setReference(oodaContent.getDst_ref());
//                        endNode.setDoeInstanceSig(doeInstanceSig);
//                        endNode.setCopyNo(copyFileNo);
//
//                        if (!oodaData.getDst().contains("tgtfsn_id_")) {
//                            Map<Object, Object> end = (Map<Object, Object>) client.getInstanceByAgentId(oodaData.getDst()).getData();
//                            AgentInstance endInstance = mapper.convertValue(end, AgentInstance.class);
//                            if (endInstance != null && endInstance.getModelUrlSymbols() != null && endInstance.getModelUrlSymbols().get(0) != null) {
//                                endNode.setIcon(endInstance.getModelUrlSymbols().get(0).getSymbolName());
//                                endNode.setName(endInstance.getAgentName());
//                            }
//                        } else {
//                            endNode.setIcon("unknown");
//                            endNode.setName("unknown");
//                        }
//
//                        List<NeoNodeProperty> nodes = new ArrayList<NeoNodeProperty>();
//                        nodes.add(startNode);
//                        nodes.add(endNode);
//
//                        NeoRelationshipProperty relationship = new NeoRelationshipProperty();
//                        relationship.setOodaType(oodaData.getOoda_type());
//                        relationship.setUpdateTime(oodaContent.getUpdate_time());
//
//                        NeoData data = new NeoData();
//                        data.setNodes(nodes);
//                        data.setRelation(relationship);
//
//                        return data;
//                    }
//
//
//                    @Override
//                    public void onSubscribe(String channel, int subscribedChannels) {
//                        logger.info("Subscribed to channel: " + channel);
//                    }
//
//                    @Override
//                    public void onUnsubscribe(String channel, int subscribedChannels) {
//                        logger.info("Unsubscribed from channel: " + channel);
//                    }
//                };
//                // 订阅一个或多个频道
//                jedis.subscribe(jedisPubSub, "update_ooda");
//
//                // 在这里可以执行其他任务，程序会一直保持订阅状态
//
//                // 当需要取消订阅时，调用取消订阅方法
//                // jedisPubSub.unsubscribe("channel1", "channel2");
//
//                // 最后关闭Jedis连接
//                jedis.close();
//                jedis1.close();
//
//                return null;
//            }
//        };
//        // 提交任务到线程池
//        Future<Void> future = executorService.submit(subscribe);
//
//        CommonData.futureList.put(doeInstanceSig, future);
//    }


    /**
     * The entry point of application.
     *
     * @param args the input arguments
     */
    public static void main(String[] args) {
        Jedis jedis = RedisUtil.getJedis("192.168.31.213", 16379);
        Jedis jedis1 = RedisUtil.getJedis("192.168.31.213", 16379);

        RedisUtil redisUtil = new RedisUtil();
//        redisUtil.subscribe("192.168.31.213", 16379, redisUtil.agentInstClient);

//        // 创建一个订阅者对象
//        JedisPubSub jedisPubSub = new JedisPubSub() {
//            @Override
//            public void onMessage(String channel, String message) {
//                ObjectMapper mapper = new ObjectMapper();
//                try {
//                    OODAStatus ooda = mapper.readValue(message, OODAStatus.class);
//                    //获取状态
//                    String oodaStatus = ooda.getOoda_status();
//                    String key = ooda.getSrc_dst_hashkey();
//                    String oodaType = ooda.getOoda_type_fieldkey();
//                    logger.info("订阅数据---------" + oodaStatus);
//
//                    jedis1.select(9);
//
//                    switch (oodaStatus) {
//                        //新增单次触发的边信息  对应的ooda【单次触发的边信息，目前均为此，例如发射a_launch / 爆炸 a_explode / 生命周期结束 a_lifeend / 目标指派 d_handletarget 】
//                        case "add_by_single_tirgger":
//                            // 从Redis中获取数据
//                            logger.info("-------------------------新增单个节点------------------------------");
//                            String hget = jedis1.hget(key, oodaType);
//                            if (hget != null) {
//                                NeoData node = getNode(hget, mapper);
//                                NeoRelationshipProperty relation = node.getRelation();
//                                List<NeoNodeProperty> nodes = node.getNodes();
//                                if (!Neo4jUtils.checkRelationshipExists(nodes.get(0).getId(), nodes.get(1).getId(), relation.getOodaType())) {
//                                    relation.setCount(1);
//                                    node.setRelation(relation);
//                                    Neo4jUtils.createNodesAndRelationships(node);
//                                }
//                            }
//                            break;
//                        //新增周期触发的边信息  对应的ooda【被感知 o1_senseby / 敌我识别请求 o2_iffrequest / 敌我识别响应 o2_iffresponse / 拦截 a_intercept / 压制 a_suppress / 干扰 a_interfere】
//                        case "add_by_period_tirgger":
//                            logger.info("-------------------------新增周期节点------------------------------");
//                            // 从Redis中获取数据
//                            String addPeriodData = jedis1.hget(key, oodaType);
//                            if (addPeriodData != null) {
//                                NeoData addPeriodNode = getNode(addPeriodData, mapper);
//                                List<NeoNodeProperty> nodes = addPeriodNode.getNodes();
//                                NeoRelationshipProperty addPeriodRelation = addPeriodNode.getRelation();
//                                if (!Neo4jUtils.checkRelationshipExists(nodes.get(0).getId(), nodes.get(1).getId(), addPeriodRelation.getOodaType())) {
//                                    addPeriodRelation.setCount(1);
//                                    addPeriodNode.setRelation(addPeriodRelation);
//                                    Neo4jUtils.createNodesAndRelationships(addPeriodNode);
//
//                                }
//                                updateOODAList.add(ooda);
//                            }
//                            if (updateOODAList != null & updateOODAList.size() != 0 && isFirstExecution.getAndSet(false)) {
//                                logger.info("--------只执行一次------------列表数量---" + updateOODAList.size());
//                                //添加完之后创建定时器
////                                ExecutorService executorService = Executors.newFixedThreadPool(1);
////                                // 异步执行
////                                Callable<Void> downloadTask = new Callable<Void>() {
////
////                                    @Override
////                                    public Void call() throws Exception {
//                                Date date = new Date(System.currentTimeMillis() + 30000);
//
//                                new Timer(false).schedule(
//                                        new TimerTask() {
//                                            @Override
//                                            public void run() {
//                                                try {
//                                                    logger.info("----------------------------更新节点------------------------------------");
//                                                    logger.info(key + "   " + updateOODAList.size());
//                                                    for (OODAStatus status : updateOODAList) {
//                                                        logger.info("--------------更新 " + status.getSrc_dst_hashkey() + "---" + status.getOoda_status() + "---" + status.getOoda_type_fieldkey() + "具体节点-----------------------");
//                                                        String updateKey = status.getSrc_dst_hashkey();
//                                                        String updateType = status.getOoda_type_fieldkey();
//                                                        // 判断字段是否存在
//                                                        boolean fieldExists = jedis1.hexists(updateKey, updateType);
//                                                        if (fieldExists) {
//                                                            String addPeriodData = jedis1.hget(updateKey, updateType);
////                                                            logger.info("redis中拿到的数据 --" + addPeriodData);
//                                                            if (addPeriodData != null) {
//                                                                NeoData addPeriodNode = getNode(addPeriodData, mapper);
//                                                                List<NeoNodeProperty> nodes = addPeriodNode.getNodes();
//                                                                NeoRelationshipProperty addPeriodRelation = addPeriodNode.getRelation();
//                                                                if (!Neo4jUtils.checkRelationshipExists(nodes.get(0).getId(), nodes.get(1).getId(), addPeriodRelation.getOodaType())) {
//                                                                    addPeriodRelation.setCount(1);
//                                                                    addPeriodNode.setRelation(addPeriodRelation);
//                                                                    Neo4jUtils.updateNodeAndRelationship(addPeriodNode);
//                                                                }
//                                                            }
//                                                        }
//                                                    }
//                                                } catch (Exception e) {
////                                                    e.printStackTrace();
//                                                    logger.info("判断数据是否存在出错");
//                                                }
//                                            }
//                                        }, date, 30000);
////                                        return null;
////                                    }
////                                };
//
//
//                                // 提交下载任务到线程池
////                                Future<Void> future = executorService.submit(downloadTask);
//                            }
//                            break;
//                        //更新单次触发的边信息【暂无 不做更新】
//                        case "update_by_single_tirgger":
//                            //停止状态
//                            break;
//                        //更新周期触发的边信息
//                        case "update_by_period_tirgger":
//                            // 从Redis中获取数据
//                            //错误状态
//                            break;
//                        //移除单次触发的边信息【暂无 不做清理】
//                        case "remove_by_single_tirgger":
//                            //错误状态
//                            break;
//                        //移除周期触发的边信息
//                        case "remove_by_period_tirgger":
//                            //错误状态
//                            // 从Redis中获取数据
//                            logger.info("------------------------------删除节点----------------------------------");
//                            logger.info(updateOODAList.size());
//                            logger.info(ooda.getSrc_dst_hashkey());
//                            String src = "";
//                            String dst = "";
//                            String ref = "";
//                            for (OODAStatus status : updateOODAList) {
//                                if (status.getSrc_dst_hashkey().equals(ooda.getSrc_dst_hashkey())) {
//                                    String srcDst = ooda.getSrc_dst_hashkey();
//                                    String[] split = srcDst.split("/");
//                                    src = split[1];
//                                    dst = split[2];
//                                    ref = ooda.getOoda_type_fieldkey();
//                                }
//                            }
//                            Neo4jUtils.deleteRelationship(src, dst, ref);
//
//
//                            updateOODAList.removeIf(oodaData -> oodaData.getSrc_dst_hashkey().equals(ooda.getSrc_dst_hashkey()));
//                            logger.info(updateOODAList.size());
//                            logger.info("关系删除  " + oodaStatus);
//
//                            break;
//                        default:
//                            //未定义状态
//                            break;
//                    }
//
//
////            @Override
////            public void onMessage(String channel, String message) {
//////                logger.info("收到消息: " + message + " 从频道: " + channel);
////                //将收到的消息转为java对象
////                ObjectMapper mapper = new ObjectMapper();
////                try {
////                    OODAData oodaData = mapper.readValue(message, OODAData.class);
//////                    logger.info(oodaData);
////
////
//
//
////                    List<Map<Object,Object>> start = (List<Map<Object, Object>>) agentInstClient.getInstanceByAgentId(startNode.getId()).getData();
////                    AgentInstance startInstance = mapper.convertValue(start, AgentInstance.class);
////                    startNode.setName(startInstance.getAgentName());
//
//
////
//////                    List<Map<Object,Object>> end = (List<Map<Object, Object>>) agentInstClient.getInstanceByAgentId(startNode.getId()).getData();
//////
//////                    AgentInstance endInstance = mapper.convertValue(end, AgentInstance.class);
//////                    endNode.setName(endInstance.getAgentName());
////
////                    //创建关系
//
////                    // 填充OODAData属性到NeoData中
////                    List<NeoNodeProperty> nodes = new ArrayList<NeoNodeProperty>();
////                    nodes.add(startNode);
////                    nodes.add(endNode);
////
////                    //判断节点是否存在，已经存在修改，没存在新增
////                    if(Neo4jUtils.checkRelationshipExists(startNode.getId(),endNode.getId(),relationship.getOodaType())){
////                        Neo4jUtils.updateNodeAndRelationship(nodes,relationship);
////                    }else{
////
////                    }
//
//                } catch (Exception e) {
//                    logger.info("未知错误");
//                }
//
//            }
//
//            private NeoData getNode(String message, ObjectMapper mapper) throws JsonProcessingException {
//                OODAData oodaData = mapper.readValue(message, OODAData.class);
//                OODAContent oodaContent = oodaData.getOoda_content();
//
//                //创建起始点
//                NeoNodeProperty startNode = new NeoNodeProperty();
//                startNode.setId(oodaData.getSrc());
//                startNode.setHight(oodaContent.getSrc_hgt());
//                startNode.setLatitude(oodaContent.getSrc_lat());
//                startNode.setLongitude(oodaContent.getSrc_lon());
//                startNode.setSimTime(oodaContent.getSrc_sim_time());
//                startNode.setReference(oodaContent.getSrc_ref());
//
//                //创建终止点
//                NeoNodeProperty endNode = new NeoNodeProperty();
//                endNode.setId(oodaData.getDst());
//                endNode.setHight(oodaContent.getDst_hgt());
//                endNode.setLatitude(oodaContent.getDst_lat());
//                endNode.setLongitude(oodaContent.getDst_lon());
//                endNode.setSimTime(oodaContent.getDst_sim_time());
//                endNode.setReference(oodaContent.getDst_ref());
//                List<NeoNodeProperty> nodes = new ArrayList<NeoNodeProperty>();
//                nodes.add(startNode);
//                nodes.add(endNode);
//
//                NeoRelationshipProperty relationship = new NeoRelationshipProperty();
//                relationship.setOodaType(oodaData.getOoda_type());
//                relationship.setUpdateTime(oodaContent.getUpdate_time());
//
//                NeoData data = new NeoData();
//                data.setNodes(nodes);
//                data.setRelation(relationship);
//
//                return data;
//            }
//
//
//            @Override
//            public void onSubscribe(String channel, int subscribedChannels) {
//                logger.info("Subscribed to channel: " + channel);
//            }
//
//            @Override
//            public void onUnsubscribe(String channel, int subscribedChannels) {
//                logger.info("Unsubscribed from channel: " + channel);
//            }
//        };
//
//        // 订阅一个或多个频道
//        jedis.subscribe(jedisPubSub, "update_ooda");
//
//        // 在这里可以执行其他任务，程序会一直保持订阅状态
//
//        // 当需要取消订阅时，调用取消订阅方法
//        // jedisPubSub.unsubscribe("channel1", "channel2");
//
//        // 最后关闭Jedis连接
//        jedis.close();
    }

}
