package com.gaea.util.redis;

import com.fasterxml.jackson.core.JsonProcessingException;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.doe.neo4j.NeoData;
import com.gaea.doe.neo4j.NeoNodeProperty;
import com.gaea.doe.neo4j.NeoRelationshipProperty;
import com.gaea.doe.neo4j.OODATriangle;
import com.gaea.doe.redis.OODAContent;
import com.gaea.doe.redis.OODAData;
import com.gaea.doe.redis.OODAStatus;
import com.gaea.service.doe.OODAService;
import com.gaea.util.neo4j.Neo4jUtils;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.UncategorizedMongoDbException;
import com.mongodb.MongoInterruptedException;
import org.neo4j.driver.exceptions.ServiceUnavailableException;
import redis.clients.jedis.Jedis;
import redis.clients.jedis.JedisPubSub;
import redis.clients.jedis.exceptions.JedisConnectionException;


import java.util.*;
import java.util.concurrent.CopyOnWriteArrayList;
import java.util.concurrent.atomic.AtomicBoolean;

/**
 * The type Redis thread.
 */
public class RedisThread extends Thread {

    private String ip;
    private int port;
    private MongoTemplate mongoTemplate;
    private String recordSig;
    private OODAService oodaService;
    private volatile JedisPubSub jedisPubSub;
    private volatile Jedis jedis;
    private volatile Jedis jedis1;

    /**
     * Instantiates a new Redis thread.
     *
     * @param ip             the ip
     * @param port           the port
     * @param mongoTemplate         the client
     * @param recordSig     the copy file no
     * @param oodaService    the ooda service
     */
    public RedisThread(String ip, int port, MongoTemplate mongoTemplate, String recordSig, OODAService oodaService) {
        this.ip = ip;
        this.port = port;
        this.mongoTemplate = mongoTemplate;
        this.recordSig = recordSig;
        this.oodaService = oodaService;
    }


    @Override
    public void run() {
        List<OODAStatus> updateOODAList = new CopyOnWriteArrayList<OODAStatus>();
        AtomicBoolean isFirstExecution = new AtomicBoolean(true);
        jedis = RedisUtil.createSubscriptionJedis(ip, port);
        jedis1 = RedisUtil.createSubscriptionJedis(ip, port);
        jedis1.select(9);

        try {
            // 创建一个订阅者对象
            final AtomicBoolean interruptedLogged = new AtomicBoolean(false);
            jedisPubSub = new JedisPubSub() {
                @Override
                public void onMessage(String channel, String message) {
                    // 在开始处理消息前检查是否被中断
                    if (Thread.currentThread().isInterrupted()) {
                        // 只在第一次检测到中断时打印一次，避免重复输出
                        if (interruptedLogged.compareAndSet(false, true)) {
                            System.out.println("线程已被中断，停止处理消息并取消订阅");
                            // 取消订阅，退出消息处理循环
                            try {
                                this.unsubscribe();
                            } catch (Exception e) {
                                // 忽略取消订阅时的异常
                            }
                        }
                        return;
                    }
                    
                    ObjectMapper mapper = new ObjectMapper();
                    try {
                        OODAStatus ooda = mapper.readValue(message, OODAStatus.class);
                        //获取状态
                        String oodaStatus = ooda.getOoda_status();
                        String key = ooda.getSrc_dst_hashkey();
                        String oodaType = ooda.getOoda_type_fieldkey();

//                        System.out.println(oodaType);

                        switch (oodaStatus) {
                            //新增单次触发的边信息  对应的ooda【单次触发的边信息，目前均为此，例如发射a_launch / 爆炸 a_explode / 生命周期结束 a_lifeend / 目标指派 d_handletarget 】
                            case "add_by_single_tirgger":
                                // 检查中断状态
                                if (Thread.currentThread().isInterrupted()) {
                                    return;
                                }
                                // 从Redis中获取数据
                                String hget = jedis1.hget(key, oodaType);
                                if (hget != null) {
                                    NeoData node = getNode(hget, mapper, mongoTemplate);
                                    if (node != null) {
                                        NeoRelationshipProperty relation = node.getRelation();
                                        List<NeoNodeProperty> nodes = node.getNodes();
                                        if (!Neo4jUtils.checkRelationshipExists(nodes.get(0).getId(), nodes.get(1).getId(),recordSig, relation.getOodaType())) {
                                            relation.setCount(1);
                                            relation.setActivate(true);
                                            node.setRelation(relation);
                                            Neo4jUtils.createNodesAndRelationships(node);
                                        }
                                    }
                                }
                                break;
                            //新增周期触发的边信息  对应的ooda【被感知 o1_senseby / 敌我识别请求 o2_iffrequest / 敌我识别响应 o2_iffresponse / 拦截 a_intercept / 压制 a_suppress / 干扰 a_interfere】
                            case "add_by_period_tirgger":
                                // 检查中断状态
                                if (Thread.currentThread().isInterrupted()) {
                                    return;
                                }
                                // 从Redis中获取数
                                String addPeriodData = jedis1.hget(key, oodaType);
                                if (addPeriodData != null) {
                                    NeoData addPeriodNode = getNode(addPeriodData, mapper, mongoTemplate);
                                    if (addPeriodNode != null) {
                                        List<NeoNodeProperty> nodes = addPeriodNode.getNodes();
                                        NeoRelationshipProperty addPeriodRelation = addPeriodNode.getRelation();
                                        if (!Neo4jUtils.checkRelationshipExists(nodes.get(0).getId(), nodes.get(1).getId(), recordSig, addPeriodRelation.getOodaType())) {
                                            addPeriodRelation.setCount(1);
                                            addPeriodRelation.setActivate(true);
                                            addPeriodNode.setRelation(addPeriodRelation);
                                            Neo4jUtils.createNodesAndRelationships(addPeriodNode);

                                            // 检查中断状态
                                            if (Thread.currentThread().isInterrupted()) {
                                                return;
                                            }
                                            //获取OODA环信息
                                            Set<OODATriangle> oodaRing = Neo4jUtils.getOODARing(recordSig);
                                            if(oodaRing!=null && oodaRing.size()>0) {
                                                oodaService.saveBatch(oodaRing);
                                            }
                                        }
                                    }
                                    updateOODAList.add(ooda);
                                }
                                if (updateOODAList != null & updateOODAList.size() != 0 && isFirstExecution.getAndSet(false)) {

                                    Date date = new Date(System.currentTimeMillis() + 5000);

                                    Timer timer = new Timer(false);
                                    timer.schedule(
                                            new TimerTask() {
                                                @Override
                                                public void run() {
                                                    try {
                                                        // 检查中断状态
                                                        if (Thread.currentThread().isInterrupted()) {
                                                            timer.cancel();
                                                            return;
                                                        }
                                                        for (OODAStatus status : updateOODAList) {
                                                            // 检查中断状态
                                                            if (Thread.currentThread().isInterrupted()) {
                                                                timer.cancel();
                                                                return;
                                                            }
                                                            //                                                                logger.info("--------------更新 " + status.getSrc_dst_hashkey() + "---" + status.getOoda_status() + "---" + status.getOoda_type_fieldkey() + "具体节点-----------------------");
                                                            String updateKey = status.getSrc_dst_hashkey();
                                                            String updateType = status.getOoda_type_fieldkey();
                                                            // 判断字段是否存在
                                                            String addPeriodData = jedis1.hget(updateKey, updateType);
                                                            //                                                                logger.info("redis中拿到的数据 --" + addPeriodData);
                                                            if (addPeriodData != null) {
                                                                if (isInactiveOodaData(addPeriodData, mapper)) {
                                                                    updateOODAList.removeIf(item -> isSameOodaEdge(item, updateKey, updateType));
                                                                    continue;
                                                                }
                                                                NeoData addPeriodNode = getNode(addPeriodData, mapper, mongoTemplate);
                                                                if (addPeriodNode != null) {
                                                                    NeoRelationshipProperty addPeriodRelation = addPeriodNode.getRelation();
                                                                    addPeriodRelation.setActivate(true);
                                                                    addPeriodNode.setRelation(addPeriodRelation);
                                                                    Neo4jUtils.updateNodeAndRelationship(addPeriodNode);
                                                                }
                                                            }
                                                        }

                                                        // 检查中断状态
                                                        if (Thread.currentThread().isInterrupted()) {
                                                            timer.cancel();
                                                            return;
                                                        }
                                                        //获取OODA环信息
                                                        Set<OODATriangle> oodaRing = Neo4jUtils.getOODARing(recordSig);
                                                        if(oodaRing!=null && oodaRing.size()>0) {
                                                            oodaService.updateBatch(oodaRing);
                                                        }
                                                    }  catch (Exception e) {
                                                        Thread.currentThread().interrupt();
                                                        timer.cancel();
                                                    }
                                                }
                                            }, date, 5000);
                                }
                                break;
                            //更新单次触发的边信息【暂无 不做更新】
                            case "update_by_single_tirgger":
                                //停止状态
                                break;
                            //更新周期触发的边信息
                            case "update_by_period_tirgger":
                            case "remove_by_single_tirgger":
                                //错误状态
                                break;
                            //移除周期触发的边信息
                            case "remove_by_period_tirgger":
//                                System.out.println("-------------------断开数据 " + ooda + "   " + doeInstanceSig + copyFileNo + "---------------------");
                                // 检查中断状态
                                if (Thread.currentThread().isInterrupted()) {
                                    return;
                                }
                                // 从Redis中获取数
                                String[] endpoints = parseOodaHashKey(key);
                                if (endpoints != null) {
                                    Neo4jUtils.updateRelationship(recordSig, oodaType, endpoints[0], endpoints[1]);
                                    updateOODAList.removeIf(status -> isSameOodaEdge(status, key, oodaType));
                                } else {
                                    System.out.println("无法解析OODA关系key，跳过remove: " + key);
                                }
                                // 检查中断状态
                                if (Thread.currentThread().isInterrupted()) {
                                    return;
                                }
                                //获取OODA环信息
                                Set<OODATriangle> oodaRing = Neo4jUtils.getOODARing(recordSig);
                                if(oodaRing!=null && oodaRing.size()>0) {
                                    oodaService.updateBatch(oodaRing);
                                }
                                break;
                            default:
                                break;

                        }
                    } catch (ServiceUnavailableException e) {
                        // 处理Neo4j连接中断异常
                        if (Thread.currentThread().isInterrupted() || 
                            e.getMessage() != null && e.getMessage().contains("Thread interrupted")) {
                            Thread.currentThread().interrupt();
                            System.out.println("Neo4j操作被中断，正常退出");
                        } else {
                            e.printStackTrace();
                            System.out.println("Neo4j连接异常: " + e.getMessage());
                        }
                    } catch (UncategorizedMongoDbException e) {
                        // 处理MongoDB中断异常
                        if (e.getCause() instanceof MongoInterruptedException || 
                            e.getCause() instanceof InterruptedException) {
                            Thread.currentThread().interrupt();
                            System.out.println("MongoDB操作被中断，正常退出");
                        } else {
                            e.printStackTrace();
                            System.out.println("MongoDB操作异常");
                        }
                    }  catch (Exception e) {
                        // 其他异常，检查是否是中断相关
                        if (e instanceof ServiceUnavailableException) {
                            if (Thread.currentThread().isInterrupted() || 
                                e.getMessage() != null && e.getMessage().contains("Thread interrupted")) {
                                Thread.currentThread().interrupt();
                                System.out.println("Neo4j操作被中断，正常退出");
                            } else {
                                e.printStackTrace();
                                System.out.println("Neo4j连接异常");
                            }
                        } else if (e.getCause() instanceof InterruptedException || 
                                   e.getCause() instanceof MongoInterruptedException ||
                                   (e.getCause() instanceof ServiceUnavailableException && 
                                    e.getCause().getMessage() != null && 
                                    e.getCause().getMessage().contains("Thread interrupted"))) {
                            Thread.currentThread().interrupt();
                            System.out.println("操作被中断，正常退出");
                        } else {
                            e.printStackTrace();
                            System.out.println("处理消息时发生异常");
                        }
                    }
                }

                private NeoData getNode(String message, ObjectMapper mapper, MongoTemplate mongoTemplate) throws JsonProcessingException {
                    // 在执行MongoDB操作前检查中断状态
                    if (Thread.currentThread().isInterrupted()) {
                        return null;
                    }
                    
                    OODAData oodaData = mapper.readValue(message, OODAData.class);
                    OODAContent oodaContent = oodaData.getOoda_content();

                    //创建起始点
                    NeoNodeProperty startNode = new NeoNodeProperty();
                    startNode.setId(oodaData.getSrc());
                    startNode.setHight(oodaContent.getSrc_hgt());
                    startNode.setLatitude(oodaContent.getSrc_lat());
                    startNode.setLongitude(oodaContent.getSrc_lon());
                    startNode.setSimTime(oodaContent.getSrc_sim_time());
                    startNode.setReference(oodaContent.getSrc_ref());
                    startNode.setStatus(oodaContent.getSrc_status());
                    startNode.setIffcode(oodaData.getSrc_iffcode());


                    if (!oodaData.getSrc().contains("tgtfsn_id_")) {
                        // 在执行MongoDB操作前再次检查中断状态
                        if (Thread.currentThread().isInterrupted()) {
                            return null;
                        }
                        //获取起始点实例信息
                        try {
                            AgentInstance startInstance = mongoTemplate.findById(oodaData.getSrc(), AgentInstance.class);
                            if (startInstance != null) {
                                if (startInstance.getModelUrlSymbols() != null && startInstance.getModelUrlSymbols().get(0) != null) {
                                    startNode.setIcon(startInstance.getModelUrlSymbols().get(0).getSymbolName());
                                }
                                startNode.setName(startInstance.getAgentName());
                            }
                        } catch (UncategorizedMongoDbException e) {
                            if (e.getCause() instanceof MongoInterruptedException || 
                                e.getCause() instanceof InterruptedException) {
                                Thread.currentThread().interrupt();
                                return null;
                            }
                            throw e;
                        }
                    } else {
                        startNode.setIcon("unknown");
                        startNode.setName("unknown");
                    }

                    //创建终止点
                    //获取终止点实例信息

                    NeoNodeProperty endNode = new NeoNodeProperty();
                    endNode.setId(oodaData.getDst());
                    endNode.setHight(oodaContent.getDst_hgt());
                    endNode.setLatitude(oodaContent.getDst_lat());
                    endNode.setLongitude(oodaContent.getDst_lon());
                    endNode.setSimTime(oodaContent.getDst_sim_time());
                    endNode.setReference(oodaContent.getDst_ref());
                    endNode.setStatus(oodaContent.getDst_status());
                    endNode.setIffcode(oodaData.getDst_iffcode());

                    if (!oodaData.getDst().contains("tgtfsn_id_")) {
                        // 在执行MongoDB操作前再次检查中断状态
                        if (Thread.currentThread().isInterrupted()) {
                            return null;
                        }
                        try {
                            AgentInstance endInstance = mongoTemplate.findById(oodaData.getDst(), AgentInstance.class);
                            if (endInstance != null) {
                                if (endInstance.getModelUrlSymbols() != null && endInstance.getModelUrlSymbols().get(0) != null) {
                                    endNode.setIcon(endInstance.getModelUrlSymbols().get(0).getSymbolName());
                                    endNode.setName(endInstance.getAgentName());
                                }
                            }
                        } catch (UncategorizedMongoDbException e) {
                            if (e.getCause() instanceof MongoInterruptedException || 
                                e.getCause() instanceof InterruptedException) {
                                Thread.currentThread().interrupt();
                                return null;
                            }
                            throw e;
                        }
                    } else {
                        endNode.setIcon("unknown");
                        endNode.setName("unknown");
                    }

                    List<NeoNodeProperty> nodes = new ArrayList<NeoNodeProperty>();
                    nodes.add(startNode);
                    nodes.add(endNode);

                    NeoRelationshipProperty relationship = new NeoRelationshipProperty();
                    relationship.setOodaType(oodaData.getOoda_type());
                    relationship.setUpdateTime(oodaContent.getUpdate_time());
                    relationship.setUpdateTime(oodaContent.getUpdate_sim_time());

                    NeoData data = new NeoData();
                    data.setNodes(nodes);
                    data.setRelation(relationship);
                    data.setRecordSig(recordSig);

                    return data;
                }
            };
            // 订阅一个或多个频道
            jedis.subscribe(jedisPubSub, "update_ooda");
        } catch (JedisConnectionException e) {
            if (isExpectedSocketCloseOnShutdown(e)) {
                System.out.println("Redis subscription stopped normally.");
            } else {
                e.printStackTrace();
            }
        }catch (UncategorizedMongoDbException e) {
            // 处理MongoDB中断异常
            if (e.getCause() instanceof MongoInterruptedException || 
                e.getCause() instanceof InterruptedException) {
                Thread.currentThread().interrupt();
                System.out.println("MongoDB操作被中断，正常退出");
            } else {
                e.printStackTrace();
            }
        } catch (Exception e) {
            // 其他异常
            if (e.getCause() instanceof InterruptedException || 
                e.getCause() instanceof MongoInterruptedException) {
                Thread.currentThread().interrupt();
                System.out.println("操作被中断，正常退出");
            } else {
                e.printStackTrace();
            }
        } finally {
            // 确保资源被正确释放
            try {
                if (jedisPubSub != null) {
                    jedisPubSub.unsubscribe();
                }
            } catch (Exception e) {
                // 忽略取消订阅时的异常
            }
            try {
                if (jedis != null) {
                    jedis.close();
                }
            } catch (Exception e) {
                // 忽略关闭时的异常
            }
            try {
                if (jedis1 != null) {
                    jedis1.close();
                }
            } catch (Exception e) {
                // 忽略关闭时的异常
            }
        }
    }

    /**
     * 停止Redis订阅并关闭连接
     * 这个方法应该从另一个线程调用，因为Jedis.subscribe()是阻塞的
     * 通过关闭Jedis连接来使subscribe()方法退出
     */
    public void stopSubscription() {
        try {
            // 中断线程
            this.interrupt();
            if (jedisPubSub != null) {
                try {
                    jedisPubSub.unsubscribe();
                } catch (Exception e) {
                    // ignore
                }
            }
            
            // 关闭Jedis连接，这会使subscribe()方法退出
            // 注意：这需要在另一个线程中执行，因为subscribe()是阻塞的
            if (jedis != null) {
                try {
                    jedis.close();
                } catch (Exception e) {
                    // 忽略关闭时的异常
                }
            }
            if (jedis1 != null) {
                try {
                    jedis1.close();
                } catch (Exception e) {
                    // 忽略关闭时的异常
                }
            }
        } catch (Exception e) {
            // 忽略停止订阅时的异常
            System.out.println("停止订阅时发生异常: " + e.getMessage());
        }
    }

    static String[] parseOodaHashKey(String key) {
        if (key == null) {
            return null;
        }

        String normalized = key.trim();
        int headIndex = normalized.indexOf("ooda_/");
        if (headIndex >= 0) {
            normalized = normalized.substring(headIndex);
        }

        int suffixIndex = normalized.indexOf("]_[");
        if (suffixIndex >= 0) {
            normalized = normalized.substring(0, suffixIndex);
        }

        if (normalized.startsWith("[")) {
            normalized = normalized.substring(1);
        }
        if (normalized.endsWith("]")) {
            normalized = normalized.substring(0, normalized.length() - 1);
        }

        String[] split = normalized.split("/", 3);
        if (split.length != 3 || !"ooda_".equals(split[0]) || split[1].isEmpty() || split[2].isEmpty()) {
            return null;
        }
        return new String[]{split[1], split[2]};
    }

    static boolean isSameOodaEdge(OODAStatus status, String key, String oodaType) {
        if (status == null) {
            return false;
        }
        return Objects.equals(status.getSrc_dst_hashkey(), key)
                && Objects.equals(status.getOoda_type_fieldkey(), oodaType);
    }

    static boolean isInactiveOodaData(String message, ObjectMapper mapper) throws JsonProcessingException {
        OODAData oodaData = mapper.readValue(message, OODAData.class);
        String status = oodaData.getOoda_status();
        return "remove".equals(status) || "clear".equals(status);
    }

    private boolean isExpectedSocketCloseOnShutdown(Throwable throwable) {
        if (Thread.currentThread().isInterrupted()) {
            return true;
        }
        Throwable current = throwable;
        while (current != null) {
            String message = current.getMessage();
            if (message != null && message.contains("Socket is closed")) {
                return true;
            }
            current = current.getCause();
        }
        return false;
    }

}
