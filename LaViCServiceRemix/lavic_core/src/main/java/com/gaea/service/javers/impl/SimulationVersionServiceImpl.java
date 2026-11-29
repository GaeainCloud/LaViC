package com.gaea.service.javers.impl;

import com.gaea.agent.pojo.Agent;
import com.gaea.controller.javers.AgentVersionController;
import com.gaea.service.javers.SimulationVersionService;
import com.gaea.simulation.pojo.Simulation;
import org.javers.core.Javers;
import org.javers.core.diff.Change;
import org.javers.core.diff.changetype.NewObject;
import org.javers.core.diff.changetype.ObjectRemoved;
import org.javers.core.diff.changetype.ValueChange;
import org.javers.core.metamodel.object.CdoSnapshot;
import org.javers.repository.jql.JqlQuery;
import org.javers.repository.jql.QueryBuilder;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.stereotype.Service;

import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.stream.Collectors;

/**
 * SimulationVersionServiceImpl
 * <p>
 *
 * @author LRR
 * @since 2025/4/25
 */
@Service
public class SimulationVersionServiceImpl implements SimulationVersionService {
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private Javers javers;


    /**
     * 提交一个 想定 的当前状态作为一个新版本。
     *
     * @param userId        执行操作的用户 ID (从请求头获取)
     * @param simulationSig 要提交版本的 想定 的唯一标识符
     * @return 操作结果 (Using void as per original, consider ResponseEntity)
     */
    @Override
    public void commitSimulation(String userId, String simulationSig) {
        try {
            Simulation simulation = mongoTemplate.findById(simulationSig, Simulation.class);
            if (simulation == null) {
                return;
            }

            Map<String, String> commitProperties = new HashMap<>();
            commitProperties.put("simulationSig", simulationSig);

            javers.commit(userId, simulation, commitProperties);

        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    /**
     * 比较指定 想定 的两个版本之间的差异，并打印变更详情。
     * 获取实例的所有变更，然后在代码中过滤出指定版本范围内的变更。
     */
    @Override
    public void compareSimulation(String simulationSig, long version1, long version2) { // Use long for version
        if (version1 >= version2) {
            System.err.println("Error: version1 must be less than version2.");
            return;
        }

        List<Change> filteredChanges = Collections.emptyList(); // Initialize to empty

        try {
            JqlQuery historyQuery = QueryBuilder.byInstanceId(simulationSig, Simulation.class).withNewObjectChanges(true).build();
            List<CdoSnapshot> allSnapshots = javers.findSnapshots(historyQuery);

            if (allSnapshots.isEmpty()) {
                return;
            }
            List<Long> availableVersions = allSnapshots.stream()
                    .map(s -> s.getCommitId().getMajorId())
                    .distinct()
                    .sorted()
                    .collect(java.util.stream.Collectors.toList());


            if (!availableVersions.contains(version1)) {
                return;
            }
            if (!availableVersions.contains(version2)) {
                return;
            }

            JqlQuery allChangesQuery = QueryBuilder.byInstanceId(simulationSig, Simulation.class)
                    .withChildValueObjects()
                    .build();

            List<Change> allChanges = javers.findChanges(allChangesQuery);
            filteredChanges = allChanges.stream()
                    .filter(change -> {
                        if (change.getCommitMetadata().isPresent()) {
                            long commitVersion = change.getCommitMetadata().get().getId().getMajorId();
                            return commitVersion > version1 && commitVersion <= version2;
                        }
                        return false;
                    })
                    .collect(java.util.stream.Collectors.toList()); // Specify Collectors


        } catch (Exception e) {
            e.printStackTrace();
        }


        // 5. Process and print the FILTERED changes
        System.out.println("\n--- Changes between version " + version1 + " and " + version2 + " for " + simulationSig + " ---");
        if (filteredChanges.isEmpty()) {
            System.out.println("No changes detected within the specified version range (>" + version1 + ", <=" + version2 + ") or an error occurred.");
        } else {
            // Sort changes by commit ID (version) for clarity, if needed
            filteredChanges.sort(java.util.Comparator.comparingLong(c -> c.getCommitMetadata().map(m -> m.getId().getMajorId()).orElse(Long.MAX_VALUE)));

            for (Change change : filteredChanges) {
                long commitVersion = change.getCommitMetadata().map(m -> m.getId().getMajorId()).orElse(-1L);
                String affectedPath = change.getAffectedGlobalId().value(); // Path to the object containing the change

                System.out.println("Version " + commitVersion + ":"); // Show which version introduced the change

                if (change instanceof NewObject) {
                    System.out.println("  新增对象: " + change);
                } else if (change instanceof ObjectRemoved) {
                    System.out.println("  删除对象: " + change);
                } else if (change instanceof ValueChange) {
                    ValueChange vc = (ValueChange) change;
                    // Ensure full path is clear
                    System.out.println("  修改属性值:");
                    System.out.println("    路径 (Path): " + vc.getPropertyNameWithPath());
                    System.out.println("    旧值 (Old): " + vc.getLeft());
                    System.out.println("    新值 (New): " + vc.getRight());
                    System.out.println("    所属对象 (In): " + affectedPath);
                } else if (change instanceof org.javers.core.diff.changetype.container.ContainerChange) {
                    // Handle list/set/map changes more explicitly if needed
                    System.out.println("  集合变更 (" + change.getClass().getSimpleName() + "): " + change);
                    // You might want to iterate through ContainerChange.getChanges() for more detail
                }
                // Add handling for ReferenceChange if needed
                // else if (change instanceof ReferenceChange) { ... }
                else {
                    System.out.println("  其他变更 (" + change.getClass().getSimpleName() + "): " + change);
                }
                System.out.println("--------------------");
            }
        }
        System.out.println("--- End of Comparison ---");
    }



    /**
     * 查询指定 想定 的所有可用版本号。
     *
     * @param simulationSig 要查询版本的想定Id
     * @return 版本号列表 (long)，按升序排列。如果找不到历史记录，则返回空列表。
     */
    @Override
    public List<Long> getSimulationVersions(String simulationSig) {
        List<Long> availableVersions = Collections.emptyList();

        try {
            JqlQuery historyQuery = QueryBuilder.byInstanceId(simulationSig, Simulation.class)
                    .withNewObjectChanges(true)
                    .build();

            List<CdoSnapshot> allSnapshots = javers.findSnapshots(historyQuery);

            if (!allSnapshots.isEmpty()) {
                availableVersions = allSnapshots.stream()
                        .map(snapshot -> snapshot.getCommitId().getMajorId())
                        .distinct()
                        .sorted()
                        .collect(java.util.stream.Collectors.toList());
            }
        } catch (Exception e) {
            e.printStackTrace();
            availableVersions = Collections.emptyList();
        }

        return availableVersions;
    }
}
