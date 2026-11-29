package com.gaea.service.doe;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.pojo.SimulationRecord;
import org.springframework.data.domain.Page;
import org.springframework.http.ResponseEntity;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;

import java.util.List;

/**
 * SimulationRecordService
 * <p>
 *
 * @author LRR
 * @since 2025/5/7
 */
public interface SimulationRecordService {
    /**
     * 获取指定用户创建的的想定记录
     * @param userId
     * @return
     */
    List<SimulationRecord> getRecordByUser(String userId,String status);

    /**
     * 保存想定记录
     *
     * @param record
     */
    SimulationRecord saveSimulationRecord(SimulationRecord record);

    /**
     * 根据id获取想定记录
     * @param recordSig
     * @return
     */
    SimulationRecord getRecordById(String recordSig);

    /**
     * 查询所有的运行记录
     * @param userId
     * @param pageNum
     * @param pageSize
     * @param doeSig
     * @param simulationSig
     * @return
     */
    Page<SimulationRecord> getAllRecord(String userId, String pageNum, String pageSize, String doeSig, String simulationSig);

    /**
     * 根据批次号查询记录
     * @param batchSig
     * @return
     */
    List<SimulationRecord> getRecordsByBatchSig(String batchSig);


    /**
     * 根据DoE查询运行中和等待中的记录
     * @param doeConfigSig
     * @return
     */
    List<SimulationRecord> getRecordByDoe(String doeConfigSig);

    /**
     * 获取过程性数据
     * @param recordSig
     * @return
     */
    ResponseEntity getRecordData(String recordSig);


    /**
     * 获取结果数据
     * @param recordSigs
     * @return
     */
    ResponseEntity getRecordResult(List<String> recordSigs);

    /**
     * 批量删除运行记录
     * @param recordSigs
     * @return
     */
    boolean deleteBatchRecord(List<String> recordSigs);

    /**
     * 按照状态分类获取运行记录数量
     * @return
     */
    ResponseResult getRecordCount();


    /**
     * 获取过程性日志数据导出记录
     * @param recordSig
     * @param sseEmitter
     */
    void getRecordDataProgress(String recordSig, SseEmitter sseEmitter);
}
