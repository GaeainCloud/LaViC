package com.gaea.aop;

import com.gaea.agent.pojo.Agent;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.doe.pojo.DoEConfig;
import com.gaea.doe.pojo.DoeResult;
import com.gaea.simulation.pojo.Simulation;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Component;
import com.gaea.log.Module;

import java.util.List;
import java.util.Set;

/**
 * FieldChange
 * <p>
 *
 * @author LRR
 * @since 2025/4/9
 */
@Component
public class FieldChange {
    @Autowired
    private ObjectDiffUtil objectDiffUtil;

    @Autowired
    private JsonCompareUtil jsonCompareUtil;

    public void saveFieldChange(Object originalObj, Object modifiedObj) {
        if (originalObj instanceof List) {
            // 处理List类型
            List<?> originalList = (List<?>) originalObj;
            List<?> modifiedList = (List<?>) modifiedObj;

            if (!originalList.isEmpty()) {
                // 获取List中第一个元素的类型
                Object firstElement = originalList.get(0);
                Class<?> elementClass = firstElement.getClass();

                // 根据元素类型处理
                switch (elementClass.getSimpleName()) {
                    case "Agent":
                        @SuppressWarnings("unchecked")
                        List<Agent> agentList = (List<Agent>) originalList;
                        @SuppressWarnings("unchecked")
                        List<Agent> modifiedAgentList = (List<Agent>) modifiedList;
                        objectDiffUtil.compareObjectLists(agentList, modifiedAgentList, Module.AGENT.getDescription(), "agentKey", "agentName");
                        break;
                    case "AgentInstance":
                        @SuppressWarnings("unchecked")
                        List<AgentInstance> agentInstanceList = (List<AgentInstance>) originalList;
                        @SuppressWarnings("unchecked")
                        List<AgentInstance> modifiedAgentInstanceList = (List<AgentInstance>) modifiedList;
                        objectDiffUtil.compareObjectLists(agentInstanceList, modifiedAgentInstanceList, Module.AGENTINST.getDescription(), "agentId", "agentName");
                        break;
                    case "AgentRunningPattern":
                        @SuppressWarnings("unchecked")
                        List<AgentRunningPattern> patternList = (List<AgentRunningPattern>) originalList;
                        @SuppressWarnings("unchecked")
                        List<AgentRunningPattern> modifiedPatternList = (List<AgentRunningPattern>) modifiedList;
                        objectDiffUtil.compareObjectLists(patternList, modifiedPatternList, Module.AGENTRUNPATTERN.getDescription(), "patternSig", "patternName");
                        break;
                    case "Simulation":
                        @SuppressWarnings("unchecked")
                        List<Simulation> simulationList = (List<Simulation>) originalList;
                        @SuppressWarnings("unchecked")
                        List<Simulation> modifiedSimulationList = (List<Simulation>) modifiedList;
                        objectDiffUtil.compareObjectLists(simulationList, modifiedSimulationList, Module.SIMULATION.getDescription(), "simulationSig", "simulationName");
                        break;
                    case "DoEConfig":
                        @SuppressWarnings("unchecked")
                        List<DoEConfig> doeConfigList = (List<DoEConfig>) originalList;
                        @SuppressWarnings("unchecked")
                        List<DoEConfig> modifiedDoeConfigList = (List<DoEConfig>) modifiedList;
                        objectDiffUtil.compareObjectLists(doeConfigList, modifiedDoeConfigList, Module.DOE.getDescription(), "doeConfigSig", "topic");
                        break;
                    case "DoeResult":
                        @SuppressWarnings("unchecked")
                        List<DoeResult> doeResultList = (List<DoeResult>) originalList;
                        @SuppressWarnings("unchecked")
                        List<DoeResult> modifiedDoeResultList = (List<DoeResult>) modifiedList;
                        objectDiffUtil.compareObjectLists(doeResultList, modifiedDoeResultList, Module.DOE.getDescription(), "doeInstSignature", null);
                        break;
                    default:
                        System.out.println("未识别的List元素类型: " + elementClass.getSimpleName());
                }
            }
        } else if (originalObj instanceof Set) {
            // 处理Set类型
            Set<?> originalSet = (Set<?>) originalObj;
            Set<?> modifiedSet = (Set<?>) modifiedObj;

            if (!originalSet.isEmpty()) {
                // 获取Set中第一个元素的类型
                Object firstElement = originalSet.iterator().next();
                Class<?> elementClass = firstElement.getClass();

                // 根据元素类型处理
                switch (elementClass.getSimpleName()) {
                    case "Agent":
                        @SuppressWarnings("unchecked")
                        Set<Agent> agentSet = (Set<Agent>) originalSet;
                        @SuppressWarnings("unchecked")
                        Set<Agent> modifiedAgentSet = (Set<Agent>) modifiedSet;
                        objectDiffUtil.compareObjectSets(agentSet, modifiedAgentSet, Module.AGENT.getDescription(), "agentKey", "agentName");
                        break;
                    case "AgentInstance":

                        @SuppressWarnings("unchecked")
                        Set<AgentInstance> agentInstanceSet = (Set<AgentInstance>) originalSet;
                        @SuppressWarnings("unchecked")
                        Set<AgentInstance> modifiedAgentInstanceSet = (Set<AgentInstance>) modifiedSet;
                        objectDiffUtil.compareObjectSets(agentInstanceSet, modifiedAgentInstanceSet, Module.AGENTINST.getDescription(), "agentId", "agentName");
                        break;
                    case "AgentRunningPattern":

                        @SuppressWarnings("unchecked")
                        Set<AgentRunningPattern> patternSet = (Set<AgentRunningPattern>) originalSet;
                        @SuppressWarnings("unchecked")
                        Set<AgentRunningPattern> modifiedPatternSet = (Set<AgentRunningPattern>) modifiedSet;
                        objectDiffUtil.compareObjectSets(patternSet, modifiedPatternSet, Module.AGENTRUNPATTERN.getDescription(), "patternSig", "patternName");
                        break;
                    case "Simulation":

                        @SuppressWarnings("unchecked")
                        Set<Simulation> simulationSet = (Set<Simulation>) originalSet;
                        @SuppressWarnings("unchecked")
                        Set<Simulation> modifiedSimulationSet = (Set<Simulation>) modifiedSet;
                        objectDiffUtil.compareObjectSets(simulationSet, modifiedSimulationSet, Module.SIMULATION.getDescription(), "simulationSig", "simulationName");
                        break;
                    case "DoEConfig":

                        @SuppressWarnings("unchecked")
                        Set<DoEConfig> doeConfigSet = (Set<DoEConfig>) originalSet;
                        @SuppressWarnings("unchecked")
                        Set<DoEConfig> modifiedDoeConfigSet = (Set<DoEConfig>) modifiedSet;
                        objectDiffUtil.compareObjectSets(doeConfigSet, modifiedDoeConfigSet, Module.DOE.getDescription(), "doeConfigSig", "topic");
                        break;
                    case "DoeResult":

                        @SuppressWarnings("unchecked")
                        Set<DoeResult> doeResultSet = (Set<DoeResult>) originalSet;
                        @SuppressWarnings("unchecked")
                        Set<DoeResult> modifiedDoeResultSet = (Set<DoeResult>) modifiedSet;
                        objectDiffUtil.compareObjectSets(doeResultSet, modifiedDoeResultSet, Module.DOE.getDescription(), "doeInstSignature", null);
                        break;
                    default:
                        System.out.println("未识别的Set元素类型: " + elementClass.getSimpleName());
                }
            }
        } else {
            // 处理非集合类型
            Class<?> clazz = originalObj.getClass();

            switch (clazz.getSimpleName()) {
                case "Tenant":
                    objectDiffUtil.compareObjects(originalObj, modifiedObj, Module.Tenant.getDescription(), "tenantId", "tenantName");
                    break;
                case "Agent":
                    objectDiffUtil.compareObjects(originalObj, modifiedObj, Module.AGENT.getDescription(), "agentKey", "agentName");
                    break;
                case "AgentInstance":
                    objectDiffUtil.compareObjects(originalObj, modifiedObj, Module.AGENTINST.getDescription(), "agentId", "agentName");
                    break;
                case "AgentRunningPattern":
                    objectDiffUtil.compareObjects(originalObj, modifiedObj, Module.AGENTRUNPATTERN.getDescription(), "patternSig", "patternName");
                    break;
                case "Simulation":
                    objectDiffUtil.compareObjects(originalObj, modifiedObj, Module.SIMULATION.getDescription(), "simulationSig", "simulationName");
                    break;
                case "DoEConfig":
                    objectDiffUtil.compareObjects(originalObj, modifiedObj, Module.DOE.getDescription(), "doeConfigSig", "topic");
                    break;
                case "DoeResult":
                    objectDiffUtil.compareObjects(originalObj, modifiedObj, Module.DOE.getDescription(), "doeInstSignature", null);
                    break;
                default:
                    System.out.println("未识别的对象类型: " + clazz.getSimpleName());
            }
        }
    }

    public void saveJsonFieldChange(String originalJson, Object modifiedObj) {
        if (modifiedObj instanceof List) {

            // 处理List类型
            List<?> modifiedList = (List<?>) modifiedObj;

            if (!modifiedList.isEmpty()) {
                // 获取List中第一个元素的类型
                Object firstElement = modifiedList.get(0);
                Class<?> elementClass = firstElement.getClass();


                // 根据元素类型处理
                switch (elementClass.getSimpleName()) {
                    case "Agent":
                        @SuppressWarnings("unchecked")
                        List<Agent> agentList = (List<Agent>) modifiedList;
                        jsonCompareUtil.findIgnoredFields(originalJson, agentList, Module.AGENT.getDescription(), "agentKey", "agentName");
                        break;
                    case "AgentInstance":
                        @SuppressWarnings("unchecked")
                        List<AgentInstance> agentInstanceList = (List<AgentInstance>) modifiedList;
                        jsonCompareUtil.findIgnoredFields(originalJson, agentInstanceList, Module.AGENTINST.getDescription(), "agentId", "agentName");
                        break;
                    case "AgentRunningPattern":
                        @SuppressWarnings("unchecked")
                        List<AgentRunningPattern> patternList = (List<AgentRunningPattern>) modifiedList;
                        jsonCompareUtil.findIgnoredFields(originalJson, patternList, Module.AGENTRUNPATTERN.getDescription(), "patternSig", "patternName");
                        break;
                    case "Simulation":
                        @SuppressWarnings("unchecked")
                        List<Simulation> simulationList = (List<Simulation>) modifiedList;
                        jsonCompareUtil.findIgnoredFields(originalJson, simulationList, Module.SIMULATION.getDescription(), "simulationSig", "simulationName");
                        break;
                    case "DoEConfig":
                        @SuppressWarnings("unchecked")
                        List<DoEConfig> doeConfigList = (List<DoEConfig>) modifiedList;
                        jsonCompareUtil.findIgnoredFields(originalJson, doeConfigList, Module.DOE.getDescription(), "doeConfigSig", "topic");
                        break;
                    case "DoeResult":
                        @SuppressWarnings("unchecked")
                        List<DoeResult> doeResultList = (List<DoeResult>) modifiedList;
                        jsonCompareUtil.findIgnoredFields(originalJson, doeResultList, Module.DOE.getDescription(), "doeInstSignature", null);
                        break;
                    default:
                        System.out.println("未识别的List元素类型: " + elementClass.getSimpleName());
                }
            }
        } else if (modifiedObj instanceof Set) {

            // 处理Set类型
            Set<?> modifiedSet = (Set<?>) modifiedObj;

            if (!modifiedSet.isEmpty()) {
                // 获取Set中第一个元素的类型
                Object firstElement = modifiedSet.iterator().next();
                Class<?> elementClass = firstElement.getClass();

                // 根据元素类型处理
                switch (elementClass.getSimpleName()) {
                    case "Agent":

                        @SuppressWarnings("unchecked")
                        Set<Agent> agentSet = (Set<Agent>) modifiedSet;
                        jsonCompareUtil.findIgnoredFields(originalJson, agentSet, Module.AGENT.getDescription(), "agentKey", "agentName");
                        break;
                    case "AgentInstance":
                        @SuppressWarnings("unchecked")
                        Set<AgentInstance> agentInstanceSet = (Set<AgentInstance>) modifiedSet;
                        jsonCompareUtil.findIgnoredFields(originalJson, agentInstanceSet, Module.AGENTINST.getDescription(), "agentId", "agentName");
                        break;
                    case "AgentRunningPattern":
                        @SuppressWarnings("unchecked")
                        Set<AgentRunningPattern> patternSet = (Set<AgentRunningPattern>) modifiedSet;
                        jsonCompareUtil.findIgnoredFields(originalJson, patternSet, Module.AGENTRUNPATTERN.getDescription(), "patternSig", "patternName");
                        break;
                    case "Simulation":
                        @SuppressWarnings("unchecked")
                        Set<Simulation> simulationSet = (Set<Simulation>) modifiedSet;
                        jsonCompareUtil.findIgnoredFields(originalJson, simulationSet, Module.SIMULATION.getDescription(), "simulationSig", "simulationName");
                        break;
                    case "DoEConfig":

                        @SuppressWarnings("unchecked")
                        Set<DoEConfig> doeConfigSet = (Set<DoEConfig>) modifiedSet;
                        jsonCompareUtil.findIgnoredFields(originalJson, doeConfigSet, Module.DOE.getDescription(), "doeConfigSig", "topic");
                        break;
                    case "DoeResult":

                        @SuppressWarnings("unchecked")
                        Set<DoeResult> doeResultSet = (Set<DoeResult>) modifiedSet;
                        jsonCompareUtil.findIgnoredFields(originalJson, doeResultSet, Module.DOE.getDescription(), "doeInstSignature", null);
                        break;
                    default:
                        System.out.println("未识别的Set元素类型: " + elementClass.getSimpleName());
                }
            }
        } else {
            // 处理非集合类型
            Class<?> clazz = modifiedObj.getClass();


            switch (clazz.getSimpleName()) {
                case "Tenant":
                    jsonCompareUtil.findIgnoredFields(originalJson, modifiedObj, Module.Tenant.getDescription(), "tenantId", "tenantName");
                    break;
                case "Agent":
                    jsonCompareUtil.findIgnoredFields(originalJson, modifiedObj, Module.AGENT.getDescription(), "agentKey", "agentName");
                    break;
                case "AgentInstance":
                    jsonCompareUtil.findIgnoredFields(originalJson, modifiedObj, Module.AGENTINST.getDescription(), "agentId", "agentName");
                    break;
                case "AgentRunningPattern":
                    jsonCompareUtil.findIgnoredFields(originalJson, modifiedObj, Module.AGENTRUNPATTERN.getDescription(), "patternSig", "patternName");
                    break;
                case "Simulation":
                    jsonCompareUtil.findIgnoredFields(originalJson, modifiedObj, Module.SIMULATION.getDescription(), "simulationSig", "simulationName");
                    break;
                case "DoEConfig":
                    jsonCompareUtil.findIgnoredFields(originalJson, modifiedObj, Module.DOE.getDescription(), "doeConfigSig", "topic");
                    break;
                case "DoeResult":
                    jsonCompareUtil.findIgnoredFields(originalJson, modifiedObj, Module.DOE.getDescription(), "doeInstSignature", null);
                    break;
                default:
                    System.out.println("未识别的对象类型: " + clazz.getSimpleName());
            }
        }
    }

}
