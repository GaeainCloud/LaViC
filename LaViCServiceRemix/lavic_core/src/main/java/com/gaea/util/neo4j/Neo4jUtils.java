package com.gaea.util.neo4j;

import com.alibaba.fastjson2.JSONObject;
import com.fasterxml.jackson.core.JsonProcessingException;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.agentinst.dto.AgentInstanceDto;
import com.gaea.agentinst.pojo.NeoRelation;
import com.gaea.doe.neo4j.*;
import org.neo4j.driver.*;
import org.neo4j.driver.Record;
import org.neo4j.driver.types.Node;
import org.neo4j.driver.types.Relationship;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

import javax.annotation.PostConstruct;
import java.util.*;
import java.util.Map.Entry;
import java.util.stream.Collectors;

/**
 * The type Neo 4 j utils.
 *
 * @author 李白
 * @since 2023/8/3 14 :45
 */
@Component
public class Neo4jUtils {

    private static String uri;
    private static String username;
    private static String password;

    @Value("${spring.data.neo4j.uri}")
    private String uriConfig;
    @Value("${spring.data.neo4j.username}")
    private String usernameConfig;
    @Value("${spring.data.neo4j.password}")
    private String passwordConfig;


    @PostConstruct
    private void init() {
        uri = uriConfig;
        username = usernameConfig;
        password = passwordConfig;
    }

    /**
     * 增删改接口调用（create/delete/set）
     *
     * @param cql the cql
     */
    public static void cds(String cql) {
        Driver d = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
        Session s = d.session();
        s.run(cql);
        s.close();
        d.close();
    }

    /**
     * 查询接口调用(match)
     *
     * @param cql the cql
     * @return list list
     */
    public static List match(String cql) {
        Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
        Session s = driver.session();
        Result result = s.run(cql);
        List list = new ArrayList();
        //获取每一个节点
        while (result.hasNext()) {
            Record record = result.next();
            Map<String, Object> map = record.get("n").asMap();
            Set<Entry<String, Object>> set = map.entrySet();
            JSONObject nodeProperties = new JSONObject();
            //遍历每个节点中的信息，都是key-value形式的
            for (Entry one : set) {
                nodeProperties.put(one.getKey().toString(), one.getValue());
                System.out.print(one.getKey() + "=" + one.getValue() + ";");
            }
            list.add(nodeProperties);
        }
        list.stream().sorted();
        s.close();
        driver.close();
        return list;
    }


    /**
     * *创建节点
     *
     * @param neoData the neo data
     */
    public static void createNodesAndRelationships(NeoData neoData) {
        // 在执行Neo4j操作前检查中断状态
        if (Thread.currentThread().isInterrupted()) {
            return;
        }
        
        List<NeoNodeProperty> node = neoData.getNodes();
        NeoRelationshipProperty relation = neoData.getRelation();

        try (Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
             Session session = driver.session()) {

            try (Transaction tx = session.beginTransaction()) {
                // 创建节点并保存节点 ID
                for (NeoNodeProperty startNode : node) {
                    //查询某个节点是否存在
                    String checkNodeQuery = "MATCH (n:OODA { oodaId: $oodaId, recordSig: $recordSig }) RETURN n";
                    org.neo4j.driver.Value checkNodeParameters = Values.parameters(
                            "oodaId", startNode.getId(),
                            "recordSig", neoData.getRecordSig()
                    );
                    Result result = tx.run(checkNodeQuery, checkNodeParameters);
                    boolean exists = result.hasNext();

                    if (exists) {
//                        System.out.println("节点 "+startNode.getId() +"已存在，不创建");
                        // 更新节点的属性
                        String updateNodeQuery = "MATCH (n:OODA { oodaId: $oodaId, recordSig: $recordSig  }) " +
                                "SET n.lat = $lat, " +
                                "n.lon = $lon, " +
                                "n.hgt = $hgt, " +
                                "n.ref = $ref, " +
                                "n.sim_time = $sim_time, " +
                                "n.name = $name, " +
                                "n.icon = $icon," +
                                "n.hp = $hp," +
                                "n.iffcode = $iffcode";

                        // 构建参数集合
                        org.neo4j.driver.Value nodeParameters = Values.parameters(
                                "oodaId", startNode.getId(),
                                "recordSig", neoData.getRecordSig(),
                                "lat", startNode.getLatitude(),
                                "lon", startNode.getLongitude(),
                                "hgt", startNode.getHight(),
                                "ref", startNode.getReference(),
                                "sim_time", startNode.getSimTime(),
                                "name", startNode.getName(),
                                "icon", startNode.getIcon(),
                                "hp",startNode.getStatus().getHealthPoints(),
                                "iffcode",startNode.getIffcode()
                        );

                        // 执行更新节点的 Cypher 查询
                        tx.run(updateNodeQuery, nodeParameters);
                        continue;
                    }


                    String createNodeQuery = "CREATE (a:OODA { oodaId: $oodaId, lat: $lat, lon: $lon, " +
                            "hgt: $hgt, ref: $ref, sim_time: $sim_time, name: $name, icon: $icon, recordSig: $recordSig, hp:$hp, iffcode:$iffcode})";

                    // 构建参数集合
                    org.neo4j.driver.Value parameters = Values.parameters(
                            "oodaId", startNode.getId(),
                            "lat", startNode.getLatitude(),
                            "lon", startNode.getLongitude(),
                            "hgt", startNode.getHight(),
                            "ref", startNode.getReference(),
                            "sim_time", startNode.getSimTime(),
                            "name", startNode.getName(),
                            "icon", startNode.getIcon(),
                            "recordSig", neoData.getRecordSig(),
                            "hp",startNode.getStatus().getHealthPoints(),
                            "iffcode",startNode.getIffcode()
                    );


                    // 执行创建节点的 Cypher 查询
                    tx.run(createNodeQuery, parameters);
                }


                // 建立节点之间的关系
//                String createRelationQuery = "MATCH (a:OODA { oodaId: $oodaId1 }), (b:OODA { oodaId: $oodaId2 }) " +
//                        "CREATE UNIQUE  (a)-[:"+relation.getOodaType()+" { update_time: $update_time, count: $count }]->(b)";

                String createRelationQuery = "MATCH (a:OODA { oodaId: $oodaId1, recordSig: $recordSig }), (b:OODA { oodaId: $oodaId2,recordSig: $recordSig }) " +
                        "MERGE (a)-[r:" + relation.getOodaType() + "]->(b) " +
                        "ON CREATE SET r.update_time = $update_time, r.count = $count, r.activate=$activate " +
                        "ON MATCH SET r.update_time = $update_time, r.count = $count, r.activate=$activate";
                // 构建关系创建的参数集合
                org.neo4j.driver.Value relationParameters = Values.parameters(
                        "oodaId1", node.get(0).getId(),
                        "recordSig", neoData.getRecordSig(),
                        "oodaId2", node.get(1).getId(),
                        "update_time", relation.getUpdateTime(),
                        "count", relation.getCount(),
                        "activate", relation.isActivate()
                );

                // 执行创建关系的 Cypher 查询
                tx.run(createRelationQuery, relationParameters);
//            }

                tx.commit();
//                System.out.println("Nodes and relationships created successfully!");

            } catch (org.neo4j.driver.exceptions.ServiceUnavailableException e) {
                // 处理Neo4j连接中断异常
                if (Thread.currentThread().isInterrupted() || 
                    (e.getMessage() != null && e.getMessage().contains("Thread interrupted"))) {
                    Thread.currentThread().interrupt();
                    System.out.println("Neo4j创建操作被中断，正常退出");
                } else {
                    System.err.println("Neo4j连接异常: " + e.getMessage());
                }
            }catch (Exception e) {
                // 检查是否是中断相关异常
                if (e.getCause() instanceof InterruptedException ||
                    (e.getCause() instanceof org.neo4j.driver.exceptions.ServiceUnavailableException &&
                     e.getCause().getMessage() != null &&
                     e.getCause().getMessage().contains("Thread interrupted"))) {
                    Thread.currentThread().interrupt();
                    System.out.println("Neo4j创建操作被中断，正常退出");
                } else {
                    System.err.println("Error occurred: " + e.getMessage());
                }
            }

        } catch (org.neo4j.driver.exceptions.ServiceUnavailableException e) {
            // 处理Neo4j连接异常
            if (Thread.currentThread().isInterrupted() || 
                (e.getMessage() != null && e.getMessage().contains("Thread interrupted"))) {
                Thread.currentThread().interrupt();
                System.out.println("Neo4j连接被中断，正常退出");
            } else {
                System.err.println("Neo4j连接异常: " + e.getMessage());
            }
        } catch (Exception e) {
            if (e.getCause() instanceof InterruptedException ||
                (e.getCause() instanceof org.neo4j.driver.exceptions.ServiceUnavailableException &&
                 e.getCause().getMessage() != null &&
                 e.getCause().getMessage().contains("Thread interrupted"))) {
                Thread.currentThread().interrupt();
                System.out.println("Neo4j连接被中断，正常退出");
            } else {
                System.err.println("连接Neo4j数据库时出错: " + e.getMessage());
            }
        }
    }


    /**
     * Update node and relationship.
     *
     * @param neoData the neo data
     */
    public static void updateNodeAndRelationship(NeoData neoData) {
        // 在执行Neo4j操作前检查中断状态
        if (Thread.currentThread().isInterrupted()) {
            return;
        }
        
        List<NeoNodeProperty> node = neoData.getNodes();
        NeoRelationshipProperty relation = neoData.getRelation();

        try (Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
             Session session = driver.session()) {
            try (Transaction tx = session.beginTransaction()) {
                for (NeoNodeProperty node1 : node) {
//                    System.out.println("------------------修改节点信息----------------------------------");
                    // 更新节点的属性
                    String updateNodeQuery = "MATCH (n:OODA {oodaId: $oodaId, recordSig: $recordSig}) " +
                            "SET n.lat = $lat, " +
                            "n.lon = $lon, " +
                            "n.hgt = $hgt, " +
                            "n.ref = $ref, " +
                            "n.sim_time = $sim_time, " +
                            "n.name = $name, " +
                            "n.icon = $icon," +
                            "n.hp = $hp," +
                            "n.iffcode = $iffcode";

                    // 构建参数集合
                    org.neo4j.driver.Value nodeParameters = Values.parameters(
                            "oodaId", node1.getId(),
                            "recordSig", neoData.getRecordSig(),
                            "lat", node1.getLatitude(),
                            "lon", node1.getLongitude(),
                            "hgt", node1.getHight(),
                            "ref", node1.getReference(),
                            "sim_time", node1.getSimTime(),
                            "name", node1.getName(),
                            "icon", node1.getIcon(),
                            "hp", node1.getStatus().getHealthPoints(),
                            "iffcode",node1.getIffcode()
                    );

                    // 执行更新节点的 Cypher 查询
                    tx.run(updateNodeQuery, nodeParameters);
                }

                // 查询当前关系的 count 属性值
                String getCurrentCountQuery = "MATCH (a:OODA { oodaId: $startNodeId, recordSig: $recordSig })-[r:" + relation.getOodaType() + "]->(b:OODA { oodaId: $endNodeId, recordSig: $recordSig }) " +
                        "RETURN r.count AS currentCount";

                // 设置查询参数
                org.neo4j.driver.Value parameters = Values.parameters(
                        "startNodeId", node.get(0).getId(),
                        "recordSig", neoData.getRecordSig(),
                        "endNodeId", node.get(1).getId()
                );

                // 执行查询获取当前 count 值
                Result result = tx.run(getCurrentCountQuery, parameters);

                int currentCount = 1;
                if (result.hasNext()) {
                    Record record = result.next();
                    currentCount = record.get("currentCount").asInt();
                }

                // 更新关系的属性
                String updateRelationQuery = "MATCH (a:OODA {oodaId: $oodaId1, recordSig: $recordSig })-[r:" + relation.getOodaType() + "]->(b:OODA { oodaId: $oodaId2, recordSig: $recordSig }) " +
                        "SET r.update_time = $newUpdateTime, r.count = $count, r.activate = $activate";

                // 设置更新关系的参数
                org.neo4j.driver.Value relationParameters = Values.parameters(
                        "oodaId1", node.get(0).getId(),
                        "recordSig", neoData.getRecordSig(),
                        "oodaId2", node.get(1).getId(),
                        "newUpdateTime", relation.getUpdateTime(),
                        "count", currentCount + 1,
                        "activate", relation.isActivate()
                );

                // 执行更新关系的 Cypher 查询
                tx.run(updateRelationQuery, relationParameters);
                tx.commit();


            } catch (org.neo4j.driver.exceptions.ServiceUnavailableException e) {
                // 处理Neo4j连接中断异常
                if (Thread.currentThread().isInterrupted() || 
                    (e.getMessage() != null && e.getMessage().contains("Thread interrupted"))) {
                    Thread.currentThread().interrupt();
                    System.out.println("Neo4j更新操作被中断，正常退出");
                } else {
                    System.err.println("Neo4j连接异常: " + e.getMessage());
                }
            } catch (Exception e) {
                // 检查是否是中断相关异常
                if (e.getCause() instanceof InterruptedException ||
                    (e.getCause() instanceof org.neo4j.driver.exceptions.ServiceUnavailableException &&
                     e.getCause().getMessage() != null &&
                     e.getCause().getMessage().contains("Thread interrupted"))) {
                    Thread.currentThread().interrupt();
                    System.out.println("Neo4j更新操作被中断，正常退出");
                } else {
                    System.err.println("更新节点属性和关系属性时出错: " + e.getMessage());
                }
            }

        } catch (org.neo4j.driver.exceptions.ServiceUnavailableException e) {
            // 处理Neo4j连接异常
            if (Thread.currentThread().isInterrupted() || 
                (e.getMessage() != null && e.getMessage().contains("Thread interrupted"))) {
                Thread.currentThread().interrupt();
                System.out.println("Neo4j连接被中断，正常退出");
            } else {
                System.err.println("Neo4j连接异常: " + e.getMessage());
            }
        } catch (Exception e) {
            if (e.getCause() instanceof InterruptedException ||
                (e.getCause() instanceof org.neo4j.driver.exceptions.ServiceUnavailableException &&
                 e.getCause().getMessage() != null &&
                 e.getCause().getMessage().contains("Thread interrupted"))) {
                Thread.currentThread().interrupt();
                System.out.println("Neo4j连接被中断，正常退出");
            } else {
                System.err.println("连接Neo4j数据库时出错: " + e.getMessage());
            }
        }
    }


    /**
     * Update relationship.
     *
     * @param oodaType       the ooda type
     * @param startId        the start id
     * @param endId          the end id
     */
    public static void updateRelationship(String recordSig, String oodaType,String startId,String endId) {
        // 在执行Neo4j操作前检查中断状态
        if (Thread.currentThread().isInterrupted()) {
            return;
        }

        System.out.println("断开数据");
        try (Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
             Session session = driver.session()) {
            try (Transaction tx = session.beginTransaction()) {

                // 查询当前关系的 count 属性值
                String getCurrentCountQuery = "MATCH (a:OODA { oodaId: $startNodeId, recordSig: $recordSig })-[r:" + oodaType + "]->(b:OODA { oodaId: $endNodeId,  recordSig: $recordSig  }) " +
                        "RETURN r.count AS currentCount";

                // 设置查询参数
                org.neo4j.driver.Value parameters = Values.parameters(
                        "startNodeId", startId,
                        "recordSig", recordSig,
                        "endNodeId", endId
                );

                // 执行查询获取当前 count 值
                Result result = tx.run(getCurrentCountQuery, parameters);

                int currentCount = 1;
                if (result.hasNext()) {
                    Record record = result.next();
                    currentCount = record.get("currentCount").asInt();
                }

                // 更新关系的属性
                String updateRelationQuery = "MATCH (a:OODA {oodaId: $oodaId1, recordSig: $recordSig })-[r:" + oodaType + "]->(b:OODA { oodaId: $oodaId2, recordSig: $recordSig }) " +
                        "SET r.count = $count, r.activate = $activate";


                // 设置更新关系的参数
                org.neo4j.driver.Value relationParameters = Values.parameters(
                        "oodaId1", startId,
                        "recordSig", recordSig,
                        "oodaId2", endId,
                        "count", currentCount + 1,
                        "activate", false
                );
                System.out.println("断开完成");

                // 执行更新关系的 Cypher 查询
                tx.run(updateRelationQuery, relationParameters);
                tx.commit();


            } catch (org.neo4j.driver.exceptions.ServiceUnavailableException e) {
                // 处理Neo4j连接中断异常
                if (Thread.currentThread().isInterrupted() ||
                    (e.getMessage() != null && e.getMessage().contains("Thread interrupted"))) {
                    Thread.currentThread().interrupt();
                    System.out.println("Neo4j更新关系操作被中断，正常退出");
                } else {
                    System.err.println("Neo4j连接异常: " + e.getMessage());
                }
            } catch (Exception e) {
                // 检查是否是中断相关异常
                if (e.getCause() instanceof InterruptedException ||
                    (e.getCause() instanceof org.neo4j.driver.exceptions.ServiceUnavailableException &&
                     e.getCause().getMessage() != null &&
                     e.getCause().getMessage().contains("Thread interrupted"))) {
                    Thread.currentThread().interrupt();
                    System.out.println("Neo4j更新关系操作被中断，正常退出");
                } else {
                    e.printStackTrace();
//                System.err.println("更新节点属性和关系属性时出错: " + e.getMessage());
                }
            }

        } catch (org.neo4j.driver.exceptions.ServiceUnavailableException e) {
            // 处理Neo4j连接异常
            if (Thread.currentThread().isInterrupted() ||
                (e.getMessage() != null && e.getMessage().contains("Thread interrupted"))) {
                Thread.currentThread().interrupt();
                System.out.println("Neo4j连接被中断，正常退出");
            } else {
                System.err.println("Neo4j连接异常: " + e.getMessage());
            }
        } catch (Exception e) {
            if (e.getCause() instanceof InterruptedException ||
                (e.getCause() instanceof org.neo4j.driver.exceptions.ServiceUnavailableException &&
                 e.getCause().getMessage() != null &&
                 e.getCause().getMessage().contains("Thread interrupted"))) {
                Thread.currentThread().interrupt();
                System.out.println("Neo4j连接被中断，正常退出");
            } else {
                System.err.println("连接Neo4j数据库时出错: " + e.getMessage());
            }
        }
    }


    /**
     * Gets node exists.
     *
     * @param oodaId the ooda id
     * @return the node exists
     */
    public static boolean getNodeExists(String oodaId) {
        try (Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
             Session session = driver.session()) {
            String nodeExistsQuery = "MATCH (a:OODA { oodaId: $oodaId }) " +
                    "RETURN count(a) > 0 as nodeExists";

            org.neo4j.driver.Value reParameters = Values.parameters("oodaId", oodaId);

            Result result = session.run(nodeExistsQuery, reParameters);


            // 提取布尔结果
            Boolean nodeExists = false;
            if (result.hasNext()) {
                Record record = result.next();
                nodeExists = record.get("nodeExists").asBoolean();
            }
            // 没有找到节点
            return nodeExists;
        } catch (Exception e) {
            System.out.println("查询节点是否存在出错");

        }
        return false;
    }

    /**
     * Check relationship exists boolean.
     *
     * @param startNodeId    the start node id
     * @param endNodeId      the end node id
     * @param recordSig recordSig
     * @param oodaType       the ooda type
     * @return the boolean
     */
// 查询起始节点到终止节点的关系是否存在
    public static boolean checkRelationshipExists(String startNodeId, String endNodeId, String recordSig, String oodaType) {
        // 在执行Neo4j操作前检查中断状态
        if (Thread.currentThread().isInterrupted()) {
            return false;
        }
        
        // Neo4j数据库连接信息
//        String uri = "bolt://192.168.31.218:7687";
//        String user = "neo4j";
//        String password = "REPLACE_WITH_NEO4J_PASSWORD";

        try (Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
             Session session = driver.session()) {

            // 查询关系是否存在
            String relationshipExistsQuery = "MATCH (a:OODA { oodaId: $startNodeId, recordSig: $recordSig  })-[r:" + oodaType + "]->(b:OODA { oodaId: $endNodeId, recordSig: $recordSig  }) " +
                    "WHERE coalesce(r.activate, true) = true " +
                    "RETURN count(r) > 0 as relationshipExists";

            // 设置查询参数
            org.neo4j.driver.Value parameters = Values.parameters(
                    "startNodeId", startNodeId,
                    "recordSig", recordSig,
                    "endNodeId", endNodeId
            );

            // 执行查询
            Result result = session.run(relationshipExistsQuery, parameters);

            // 处理查询结果
            if (result.hasNext()) {
                Record record = result.next();
                return record.get("relationshipExists").asBoolean();
            } else {
                return false; // 没有找到关系
            }

        } catch (org.neo4j.driver.exceptions.ServiceUnavailableException e) {
            // 处理Neo4j连接中断异常
            if (Thread.currentThread().isInterrupted() || 
                (e.getMessage() != null && e.getMessage().contains("Thread interrupted"))) {
                Thread.currentThread().interrupt();
                System.out.println("Neo4j查询操作被中断，正常退出");
            } else {
                System.err.println("Neo4j连接异常: " + e.getMessage());
            }
            return false;
        } catch (Exception e) {
            // 检查是否是中断相关异常
            if (e.getCause() instanceof InterruptedException ||
                (e.getCause() instanceof org.neo4j.driver.exceptions.ServiceUnavailableException &&
                 e.getCause().getMessage() != null &&
                 e.getCause().getMessage().contains("Thread interrupted"))) {
                Thread.currentThread().interrupt();
                System.out.println("Neo4j查询操作被中断，正常退出");
            } else {
                System.err.println("查询关系是否存在时出错: " + e.getMessage());
            }
            return false;
        }
    }

//    // 获取所有 BelongsTo 关系的根节点
//    private static List<Node> getBelongsToRootNodes(Session session) {
//        List<Node> rootNodes = new ArrayList<>();
//        String cypherQuery = "MATCH (root:Agent) WHERE NOT (root)<-[:BelongsTo]-(:Agent) RETURN root";
//        Result result = session.run(cypherQuery);
//
//        while (result.hasNext()) {
//            Record record = result.next();
//            Node rootNode = record.get("root").asNode();
//            rootNodes.add(rootNode);
//        }
//
//        return rootNodes;
//    }

//
//    // 根据节点查询其所有子节点
//    private static List<AgentInstanceDto> getChildren(Session session, Node parentNode) {
//        List<AgentInstanceDto> children = new ArrayList<>();
//        org.neo4j.driver.Value agentId = parentNode.get("agentId"); // 获取父节点的 agentId
//
//        // 使用参数化的 Cypher 查询
//        String cypherQuery = "MATCH (parentAgent:Agent {agentId: $agentId})-[:BelongsTo]->(agent:Agent) RETURN agent";
//        Result result = session.run(cypherQuery, Values.parameters("agentId", agentId.asString()));
//
//        while (result.hasNext()) {
//            Record record = result.next();
//            Node childNode = record.get("agent").asNode(); // 提取名为 "agent" 的节点
//            AgentInstanceDto agentInstanceDto = new AgentInstanceDto();
//            AgentInstanceDto agentInstance = agentInstanceDto.getAgentInstance(childNode.asMap());
//            List<AgentInstanceDto> childrenAgent = getChildren(session, childNode);
//            agentInstance.setSubAgentInstances(childrenAgent);
//            children.add(agentInstance);
//        }
//
//        return children;
//    }
//
//    /**
//     * 查询建制
//     *
//     * @return
//     */
//    public static List<AgentInstanceDto> getAllChildren() {
//        try (Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
//             Session session = driver.session()) {
//
//            List<Node> rootNodes = getBelongsToRootNodes(session);
//
//            // 输出所有根节点
//            List<AgentInstanceDto> parentAgentInstanceList = new ArrayList<>();
//            for (Node rootNode : rootNodes) {
//                AgentInstanceDto agentInstanceDto = new AgentInstanceDto();
//                agentInstanceDto = agentInstanceDto.getAgentInstance(rootNode.asMap());
//
//                List<AgentInstanceDto> children = getChildren(session, rootNode);
//
////                List<AgentInstanceDto> agentInstanceList = null;
////                for (AgentInstanceDto child : children) {
////                    agentInstanceList = new ArrayList<>();
////                    agentInstanceList.add(child);
////                }
//
//                agentInstanceDto.setSubAgentInstances(children);
//                parentAgentInstanceList.add(agentInstanceDto);
//            }
//            return parentAgentInstanceList;
//        } catch (Exception e) {
//            e.printStackTrace();
//        }
//        return null;
//    }


    /**
     * 查询其所有节点
     *
     * @return the all node
     */
    public static List<AgentInstanceDto> getAllNode() {

        try (Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
             Session session = driver.session()) {
            List<AgentInstanceDto> node = new ArrayList<>();// 获取父节点的 agentId

            // 使用参数化的 Cypher 查询
            String cypherQuery = "MATCH (n) RETURN n";
            Result result = session.run(cypherQuery);

            while (result.hasNext()) {
                Record record = result.next();
                Node rootNode = record.get("n").asNode(); // 提取名为 "agent" 的节点
                AgentInstanceDto agentInstanceDto = new AgentInstanceDto();
                AgentInstanceDto agentInstance = agentInstanceDto.getAgentInstance(rootNode.asMap());
                node.add(agentInstance);
            }

            return node;
        }
    }


    /**
     * 获取节点与节点之间的关系列表
     *
     * @param
     * @return the all node with relationship
     */
    public static List<NeoRelation> getAllNodeWithRelationship() {

        try (Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
             Session session = driver.session()) {
            // 查询节点及其关系
            String query = "MATCH (n)-[r]->(m) RETURN n, r, m"; // 查询语句

            // 执行查询
            Result result = session.run(query);

            List<NeoRelation> neoRelations = new ArrayList<>();

            // 处理查询结果
            while (result.hasNext()) {
                Record record = result.next();

                // 获取节点和关系
                Node node1 = record.get("n").asNode(); // 第一个节点
                Relationship relationship = record.get("r").asRelationship(); // 关系
                Node node2 = record.get("m").asNode(); // 第二个节点

                NeoRelation ship = new NeoRelation();

                ship.setStartNodeId(node1.asMap().get("agentId").toString());
                ship.setEndNodeId(node2.asMap().get("agentId").toString());
                ship.setType(relationship.type());

                neoRelations.add(ship);
            }

            return neoRelations;

        }
    }


    /**
     * 清空所有实例节点
     */
    public static void removeAllNode() {

        // 创建驱动程序对象
        try (Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password))) {
            // 创建一个Session
            try (Session session = driver.session()) {
                // 运行Cypher查询以删除所有节点
                session.run("MATCH (n) DETACH DELETE n");
                System.out.println("所有节点已成功删除。");
            }
        } catch (Exception e) {
            System.err.println("清空节点时出现错误: " + e.getMessage());
        }
    }

    /**
     * Delete relationship.
     *
     * @param oodaId1  the ooda id 1
     * @param oodaId2  the ooda id 2
     * @param oodaType the ooda type
     */
    public static void deleteRelationship(String oodaId1, String oodaId2, String oodaType) {
//        System.out.println("删除节点");
        // Neo4j数据库连接信息
//        String uri = "bolt://192.168.31.218:7687";
//        String user = "neo4j";
//        String password = "REPLACE_WITH_NEO4J_PASSWORD";
        // Neo4j 驱动配置
        Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));

        try (Session session = driver.session()) {
            String cypherQuery = "MATCH (n1 {oodaId: $oodaId1})-[r:" + oodaType + "]-(n2 {oodaId: $oodaId2}) " +
                    "DELETE r";

            session.writeTransaction(tx -> tx.run(cypherQuery, Values.parameters(
                    "oodaId1", oodaId1,
                    "oodaId2", oodaId2
            )));

            System.out.println("关系  '" + oodaType + "' 在 " + oodaId1 + " 和 " + oodaId2 + " 删除成功");
        } catch (Exception e) {
            System.err.println("Error deleting relationship from Neo4j: " + e.getMessage());
//            e.printStackTrace();
        } finally {
            // 关闭 Neo4j 驱动
            driver.close();
        }
    }


    /**
     * Gets ooda ring.
     *
     * @param recordSig
     * @return the ooda ring
     */
    public static Set<OODATriangle> getOODARing(String recordSig) {
        // 在执行Neo4j操作前检查中断状态
        if (Thread.currentThread().isInterrupted()) {
            return new HashSet<>();
        }
        
        // Neo4j connection details
//        String uri = "neo4j://192.168.31.218:7687";  // Replace with your Neo4j URI
//        String user = "neo4j";                   // Replace with your Neo4j username
//        String password = "REPLACE_WITH_NEO4J_PASSWORD";            // Replace with your Neo4j password

        try (
                // Create Neo4j driver and session
                Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
                Session session = driver.session()
        ) {

            ObjectMapper mapper = new ObjectMapper();
            // Cypher query
            String query = "MATCH (a {recordSig: $recordSig})-[r1:o1_senseby|o1_sampleby]->(b {recordSig: $recordSig}) " +
                    "MATCH (c {recordSig: $recordSig})-[r3:a_suppress|a_intercept|a_launch|a_lifeend|a_explode|a_interfere]->(a {recordSig: $recordSig}) " +
                    "MATCH (b)-[r2:o2_iffrequest|o2_commstacktargeting|o2_iffresponse|o2_iffgeneral]->(c) " +
                    "MATCH (c)-[r4:d_handletarget]->(a) " +
                    "WHERE coalesce(r1.activate, true) = true " +
                    "AND coalesce(r2.activate, true) = true " +
                    "AND coalesce(r3.activate, true) = true " +
                    "AND coalesce(r4.activate, true) = true " +
                    "RETURN b, c, a, r1, r2, r3, r4";

            // 构建关系创建的参数集合
            org.neo4j.driver.Value parameters = Values.parameters(
                    "recordSig", recordSig
            );

            // 执行查询
            Result result = session.run(query, parameters);

            Set<OODASnapshot> set = new HashSet<>();

            Set<Neo4jRelationShip> relationShips = new HashSet<>();

            Double simTime = 0.0;

            // Process the result
            while (result.hasNext()) {
                // 在循环中检查中断状态
                if (Thread.currentThread().isInterrupted()) {
                    Thread.currentThread().interrupt();
                    return new HashSet<>();
                }
                Record record = result.next();
                // Access nodes and relationships from the record
                Node a = record.get("a").asNode();
                NeoNodeProperty neoNode1Property = mapper.convertValue(a.asMap(), NeoNodeProperty.class);
                Neo4jNode node1 = new Neo4jNode(a.id(),neoNode1Property);

                Node b = record.get("b").asNode();
                NeoNodeProperty neoNode2Property = mapper.convertValue(b.asMap(), NeoNodeProperty.class);
                Neo4jNode node2 = new Neo4jNode(b.id(),neoNode2Property);

                Node c = record.get("c").asNode();
                NeoNodeProperty neoNode3Property = mapper.convertValue(c.asMap(), NeoNodeProperty.class);
                Neo4jNode node3 = new Neo4jNode(c.id(),neoNode3Property);

                Relationship r1 = record.get("r1").asRelationship();
                NeoRelationshipProperty neoRelationship1Property = mapper.convertValue(r1.asMap(), NeoRelationshipProperty.class);
                Neo4jRelationShip relationShip1 =  new Neo4jRelationShip(r1.id(),r1.startNodeId(),r1.endNodeId(),neoRelationship1Property,r1.type());

                Relationship r2 = record.get("r2").asRelationship();
                NeoRelationshipProperty neoRelationship2Property = mapper.convertValue(r2.asMap(), NeoRelationshipProperty.class);
                Neo4jRelationShip relationShip2 =  new Neo4jRelationShip(r2.id(),r2.startNodeId(),r2.endNodeId(),neoRelationship2Property,r2.type());

                Relationship r3 = record.get("r3").asRelationship();
                NeoRelationshipProperty neoRelationship3Property = mapper.convertValue(r3.asMap(), NeoRelationshipProperty.class);
                Neo4jRelationShip relationShip3 =  new Neo4jRelationShip(r3.id(),r3.startNodeId(),r3.endNodeId(),neoRelationship3Property,r3.type());

                Relationship r4 = record.get("r4").asRelationship();
                NeoRelationshipProperty neoRelationship4Property = mapper.convertValue(r4.asMap(), NeoRelationshipProperty.class);
                Neo4jRelationShip relationShip4 =  new Neo4jRelationShip(r4.id(),r4.startNodeId(),r4.endNodeId(),neoRelationship4Property,r4.type());

                Set<Neo4jNode> nodes = new HashSet<>();
                nodes.add(node1);
                nodes.add(node2);
                nodes.add(node3);

                OODASnapshot shot = new OODASnapshot(nodes);

                set.add(shot);

                relationShips.add(relationShip1);
                relationShips.add(relationShip2);
                relationShips.add(relationShip3);
                relationShips.add(relationShip4);

                simTime = node1.getProperties().getSimTime();
            }

            Set<OODATriangle> oodaTriangles = new HashSet<>();

            for (OODASnapshot elem : set) {
                OODATriangle oodaTriangle = new OODATriangle();
                Set<Neo4jNode> nodes = elem.getNodes();
                List<Long> nodeIds = nodes.stream()
                        .map(Neo4jNode::getIdentity)
                        .collect(Collectors.toList());
                Set<Neo4jRelationShip> relations = new HashSet<>();
                for (Neo4jRelationShip relation:relationShips){
                    Long start = relation.getStart();
                    Long end = relation.getEnd();
                    if(nodeIds.contains(start) || nodeIds.contains(end)){
                        relations.add(relation);
                    }
                }
                elem.setRelationShips(relationShips);
                elem.setSimTime(simTime);

                oodaTriangle.setNodeIds(nodeIds);
                oodaTriangle.setRecordSig(recordSig);
                Map<String,String> snap = new HashMap<>();
                snap.put(simTime.toString().replace(".","/"),mapper.writeValueAsString(elem));

//                oodaTriangle.setSnapshot(hashSet);
                oodaTriangle.setSnapshot(snap);
                oodaTriangles.add(oodaTriangle);
            }
            return oodaTriangles;
        } catch (org.neo4j.driver.exceptions.ServiceUnavailableException e) {
            // 处理Neo4j连接中断异常
            if (Thread.currentThread().isInterrupted() || 
                (e.getMessage() != null && e.getMessage().contains("Thread interrupted"))) {
                Thread.currentThread().interrupt();
                System.out.println("Neo4j查询被中断，正常退出");
                return new HashSet<>();
            } else {
                System.out.println("Neo4j连接异常: " + e.getMessage());
                e.printStackTrace();
            }
        } catch (JsonProcessingException e) {
//            throw new RuntimeException(e);
            System.out.println("查询关系是否存在时出错");
        } catch (Exception e) {
            // 其他异常，检查是否是中断相关
            if (e instanceof org.neo4j.driver.exceptions.ServiceUnavailableException) {
                if (Thread.currentThread().isInterrupted() || 
                    (e.getMessage() != null && e.getMessage().contains("Thread interrupted"))) {
                    Thread.currentThread().interrupt();
                    System.out.println("Neo4j操作被中断，正常退出");
                    return new HashSet<>();
                }
            } else if (e.getCause() instanceof InterruptedException ||
                       (e.getCause() instanceof org.neo4j.driver.exceptions.ServiceUnavailableException &&
                        e.getCause().getMessage() != null &&
                        e.getCause().getMessage().contains("Thread interrupted"))) {
                Thread.currentThread().interrupt();
                System.out.println("Neo4j操作被中断，正常退出");
                return new HashSet<>();
            } else {
                System.out.println("Neo4j查询时发生异常: " + e.getMessage());
                e.printStackTrace();
            }
        }
        return new HashSet<>();
    }


    /**
     * Gets nodes.
     *
     * @param recordSig
     * @return nodes nodes
     */
    public static List<Neo4jNode> getNodes(String recordSig) {
        try (Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
             Session session = driver.session()) {
            // Construct the Cypher query with parameters
            String query = "MATCH (n:NodeLabel {recordSig: $recordSig}) RETURN n";


            // 构建关系创建的参数集合
            org.neo4j.driver.Value parameters = Values.parameters(
                    "recordSig", recordSig
            );


            // Execute the query with parameters
            Result result = session.run(query, parameters);

            List<Neo4jNode> nodes = new ArrayList<>();

            ObjectMapper mapper = new ObjectMapper();

            // Iterate over the result and map Neo4jNode objects
            while (result.hasNext()) {
                Record record = result.next();
                // Access nodes and relationships from the record
                Node a = record.get("a").asNode();
                NeoNodeProperty neoNode1Property = mapper.convertValue(a.asMap(), NeoNodeProperty.class);
                Neo4jNode neo4jNode = new Neo4jNode(a.id(),neoNode1Property);
                nodes.add(neo4jNode);
            }

            return nodes;
        }
    }

}
