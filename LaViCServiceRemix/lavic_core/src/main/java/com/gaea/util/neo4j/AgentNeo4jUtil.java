package com.gaea.util.neo4j;

import com.alibaba.fastjson2.JSONObject;
import com.gaea.agentinst.dto.AgentInstanceDto;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.agentinst.pojo.NeoRelation;
import org.neo4j.driver.*;
import org.neo4j.driver.Record;
import org.neo4j.driver.types.Node;
import org.neo4j.driver.types.Relationship;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

import javax.annotation.PostConstruct;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.Set;

/**
 * AgentNeo4jUtil
 * <p>
 *
 * @author LRR
 * @since 2025/3/17
 */
@Component
public class AgentNeo4jUtil {
    private static String uri;
    private static String username;
    private static String password;

    @Value("${spring.data.neo4j.uri}")
    private  String uriConfig;
    @Value("${spring.data.neo4j.username}")
    private  String usernameConfig ;
    @Value("${spring.data.neo4j.password}")
    private  String passwordConfig;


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
     * @return list
     */
    public static List m(String cql) {
        Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
//        Driver d = GraphDatabase.driver(neo4jConfig.getUrl(), AuthTokens.basic(neo4jConfig.getUsername(), neo4jConfig.getPassword()));
        Session s = driver.session();
        Result result = s.run(cql);
        List list = new ArrayList();
        //获取每一个节点
        while (result.hasNext()) {
            Record record = result.next();
            Map<String, Object> map = record.get("n").asMap();
            Set<Map.Entry<String, Object>> set = map.entrySet();
            JSONObject nodeProperties = new JSONObject();
            //遍历每个节点中的信息，都是key-value形式的
            for (Map.Entry one : set) {
                nodeProperties.put(one.getKey().toString(), one.getValue());
                System.out.print(one.getKey() + "=" + one.getValue() + ";");
            }
            System.out.println();
            list.add(nodeProperties);
        }
        list.stream().sorted();
        System.out.println(list);
        s.close();
        driver.close();
        return list;
    }


    /**
     * Create nodes and relationships.
     *
     * @param nodeList the node list
     */
    public static void createNodesAndRelationships(List<AgentInstance> nodeList) {

        try (Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
             Session session = driver.session()) {

            try (Transaction tx = session.beginTransaction()) {
                // 创建节点并保存节点 ID
                for (AgentInstance agent : nodeList) {
//                    String createNodeQuery = "CREATE (a:Agent { agentId: $agentId, agentName: $agentName, agentType: $agentType, " +
//                            "agentNameI18n: $agentNameI18n, modelUrlSlim: $modelUrlSlim, modelUrlFat: $modelUrlFat, " +
//                            "modelUrlPAK: $modelUrlPAK, modelUrlMedium: $modelUrlMedium, agentKeyword: $agentKeyword, " +
//                            "asmKey: $asmKey, agentOffsetKey: $agentOffsetKey })";
                    String createNodeQuery = "CREATE (a:Agent { agentId: $agentId, agentName: $agentName, agentType: $agentType, " +
                            "agentNameI18n: $agentNameI18n, modelUrlSlim: $modelUrlSlim, modelUrlFat: $modelUrlFat, " +
                            "modelUrlPAK: $modelUrlPAK, modelUrlMedium: $modelUrlMedium, agentKeyword: $agentKeyword, " +
                            "asmKey: $asmKey, agentOffsetKey: $agentOffsetKey })";

                    // 构建参数集合
                    org.neo4j.driver.Value parameters = Values.parameters(
                            "agentId", agent.getAgentId(),
                            "agentName", agent.getAgentName(),
                            "agentType", agent.getAgentType(),
                            "agentNameI18n", agent.getAgentNameI18n(),
                            "modelUrlSlim", agent.getModelUrlSlim(),
                            "modelUrlFat", agent.getModelUrlFat(),
                            "modelUrlPAK", agent.getModelUrlPAK(),
                            "modelUrlMedium", agent.getModelUrlMedium(),
                            "agentKeyword", agent.getAgentKeyword(),
                            "asmKey", agent.getAsmKey(),
                            "agentOffsetKey", agent.getAgentOffsetKey()
                    );

                    // 执行创建节点的 Cypher 查询
                    tx.run(createNodeQuery, parameters);
                }

                // 建立节点之间的关系
                AgentInstance agent1 = nodeList.get(0);
                for (int i = 0; i < nodeList.size() - 1; i++) {
                    AgentInstance agent2 = nodeList.get(i + 1);

                    String createRelationQuery = "MATCH (a:Agent { agentId: $agentId1 }), (b:Agent { agentId: $agentId2 }) " +
                            "CREATE (a)-[:BelongsTo]->(b)";

                    // 构建关系创建的参数集合
                    org.neo4j.driver.Value relationParameters = Values.parameters(
                            "agentId1", agent2.getAgentId(),
                            "agentId2", agent1.getAgentId()
                    );

                    // 执行创建关系的 Cypher 查询
                    tx.run(createRelationQuery, relationParameters);
                }

                tx.commit();
                System.out.println("Nodes and relationships created successfully!");
            }
        } catch (Exception e) {
            System.err.println("Error occurred: " + e.getMessage());
        }

    }


    /**
     * Update node.
     *
     * @param nodeList the node list
     */
    public static void updateNode(List<AgentInstance> nodeList) {
        try (Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
             Session session = driver.session()) {

            try (Transaction tx = session.beginTransaction()) {
                // 创建节点并保存节点 ID
                for (AgentInstance agent : nodeList) {
//                    String createNodeQuery = "CREATE (a:Agent { agentId: $agentId, agentName: $agentName, agentType: $agentType, " +
//                            "agentNameI18n: $agentNameI18n, modelUrlSlim: $modelUrlSlim, modelUrlFat: $modelUrlFat, " +
//                            "modelUrlPAK: $modelUrlPAK, modelUrlMedium: $modelUrlMedium, agentKeyword: $agentKeyword, " +
//                            "asmKey: $asmKey, agentOffsetKey: $agentOffsetKey })";
                    // 构建 Cypher 查询语句
                    String updateNodeQuery = "MATCH (a:Agent { agentId: $agentId }) SET " +
                            "a.agentName = $agentName, " +
                            "a.agentType = $agentType, " +
                            "a.agentNameI18n = $agentNameI18n, " +
                            "a.modelUrlSlim = $modelUrlSlim, " +
                            "a.modelUrlFat = $modelUrlFat, " +
                            "a.modelUrlPAK = $modelUrlPAK, " +
                            "a.modelUrlMedium = $modelUrlMedium, " +
                            "a.agentKeyword = $agentKeyword, " +
                            "a.asmKey = $asmKey, " +
                            "a.agentOffsetKey = $agentOffsetKey";

                    // 构建参数集合
                    org.neo4j.driver.Value parameters = Values.parameters(
                            "agentId", agent.getAgentId(),
                            "agentName", agent.getAgentName(),
                            "agentType", agent.getAgentType(),
                            "agentNameI18n", agent.getAgentNameI18n(),
                            "modelUrlSlim", agent.getModelUrlSlim(),
                            "modelUrlFat", agent.getModelUrlFat(),
                            "modelUrlPAK", agent.getModelUrlPAK(),
                            "modelUrlMedium", agent.getModelUrlMedium(),
                            "agentKeyword", agent.getAgentKeyword(),
                            "asmKey", agent.getAsmKey(),
                            "agentOffsetKey", agent.getAgentOffsetKey()
                    );

                    // 执行创建节点的 Cypher 查询
                    // 执行 Cypher 查询
                    session.run(updateNodeQuery, parameters);
                    System.out.println("Node updated successfully.");
                }
            }
        } catch (Exception e) {
            System.err.println("Error occurred: " + e.getMessage());
        }
    }


    // 获取所有 BelongsTo 关系的根节点
    private static List<Node> getBelongsToRootNodes(Session session) {
        List<Node> rootNodes = new ArrayList<>();
        String cypherQuery = "MATCH (root:Agent) WHERE NOT (root)<-[:BelongsTo]-(:Agent) RETURN root";
        Result result = session.run(cypherQuery);

        while (result.hasNext()) {
            Record record = result.next();
            Node rootNode = record.get("root").asNode();
            rootNodes.add(rootNode);
        }

        return rootNodes;
    }


    // 根据节点查询其所有子节点
    private static List<AgentInstanceDto> getChildren(Session session, Node parentNode) {
        List<AgentInstanceDto> children = new ArrayList<>();
        org.neo4j.driver.Value agentId = parentNode.get("agentId"); // 获取父节点的 agentId

        // 使用参数化的 Cypher 查询
        String cypherQuery = "MATCH (parentAgent:Agent {agentId: $agentId})-[:BelongsTo]->(agent:Agent) RETURN agent";
        Result result = session.run(cypherQuery, Values.parameters("agentId", agentId.asString()));

        while (result.hasNext()) {
            Record record = result.next();
            Node childNode = record.get("agent").asNode(); // 提取名为 "agent" 的节点
            AgentInstanceDto agentInstanceDto = new AgentInstanceDto();
            AgentInstanceDto agentInstance = agentInstanceDto.getAgentInstance(childNode.asMap());
            List<AgentInstanceDto> childrenAgent = getChildren(session, childNode);
            agentInstance.setSubAgentInstances(childrenAgent);
            children.add(agentInstance);
        }

        return children;
    }

    /**
     * 查询建制
     *
     * @return all children
     */
    public static List<AgentInstanceDto> getAllChildren() {
        try (Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password));
             Session session = driver.session()) {

            List<Node> rootNodes = getBelongsToRootNodes(session);

            // 输出所有根节点
            List<AgentInstanceDto> parentAgentInstanceList = new ArrayList<>();
            for (Node rootNode : rootNodes) {
                AgentInstanceDto agentInstanceDto = new AgentInstanceDto();
                agentInstanceDto = agentInstanceDto.getAgentInstance(rootNode.asMap());

                List<AgentInstanceDto> children = getChildren(session, rootNode);

//                List<AgentInstanceDto> agentInstanceList = null;
//                for (AgentInstanceDto child : children) {
//                    agentInstanceList = new ArrayList<>();
//                    agentInstanceList.add(child);
//                }

                agentInstanceDto.setSubAgentInstances(children);
                parentAgentInstanceList.add(agentInstanceDto);
            }
            return parentAgentInstanceList;
        } catch (Exception e) {
            e.printStackTrace();
        }
        return null;
    }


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

            return  node;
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

            return  neoRelations;

        }
    }


    /**
     * 清空所有实例节点
     */
    public static void  removeAllNode(){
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
     * 根据AgentId删除节点
     *
     * @param instId the inst id
     */
    public void removeOneNode(String instId) {
        // 创建驱动程序对象
        try (Driver driver = GraphDatabase.driver(uri, AuthTokens.basic(username, password))) {
            // 创建一个Session
            try (Session session = driver.session()) {
                // 运行Cypher查询以删除所有节点
                String command = "MATCH (n) WHERE n.agentId = $instId DETACH DELETE n";
                org.neo4j.driver.Value parameters = Values.parameters(
                        "instId", instId
                );
                session.run(command,parameters);
                System.out.println(instId + "成功删除。");
            }
        } catch (Exception e) {
            System.err.println("清空节点时出现错误: " + e.getMessage());
        }
    }
}
