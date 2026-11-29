package com.gaea.service.javers;

import com.gaea.agent.pojo.Agent;
import com.gaea.simulation.pojo.Simulation;
import org.javers.core.diff.Change;
import org.javers.core.diff.changetype.NewObject;
import org.javers.core.diff.changetype.ObjectRemoved;
import org.javers.core.diff.changetype.ValueChange;
import org.javers.core.metamodel.object.CdoSnapshot;
import org.javers.repository.jql.JqlQuery;
import org.javers.repository.jql.QueryBuilder;

import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.stream.Collectors;

/**
 * SimulationVersionService
 * <p>
 *
 * @author LRR
 * @since 2025/4/25
 */
public interface SimulationVersionService {
    /**
     * 提交一个 想定 的当前状态作为一个新版本。
     *
     * @param userId        执行操作的用户 ID (从请求头获取)
     * @param simulationSig 要提交版本的 想定 的唯一标识符
     * @return 操作结果 (Using void as per original, consider ResponseEntity)
     */
    public void commitSimulation(String userId, String simulationSig);

    /**
     * 比较指定 想定 的两个版本之间的差异，并打印变更详情。
     * 获取实例的所有变更，然后在代码中过滤出指定版本范围内的变更。
     */
    public void compareSimulation(String simulationSig, long version1, long version2);



    /**
     * 查询指定 想定 的所有可用版本号。
     *
     * @param simulationSig 要查询版本的想定Id
     * @return 版本号列表 (long)，按升序排列。如果找不到历史记录，则返回空列表。
     */
    public List<Long> getSimulationVersions(String simulationSig);
}
