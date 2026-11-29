package com.gaea.service.eval;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.eval.dto  .EvalSystemPlanDto;
import com.gaea.eval.pojo.EvalSystemPlan;
import org.springframework.http.ResponseEntity;
import org.springframework.web.multipart.MultipartFile;

import java.util.List;

/**
 * The interface Eval sys service.
 */
public interface EvalSysService {
    /**
     * Save eval sys eval system.
     *
     * @param evalSystem the eval system
     * @return the eval system
     */
    EvalSystemPlan saveEvalSys(EvalSystemPlan evalSystem, String userId);


    EvalSystemPlan updateEvalSys(EvalSystemPlan evalSystem);
    /**
     * Gets all eval sys.
     *
     * @return the all eval sys
     */
    List<EvalSystemPlan> getAllEvalSys(String pageSize, String pageNum);

    /**
     * Delete eval sys boolean.
     *
     * @param evalSysSig the eval sys sig
     * @return the boolean
     */
    boolean deleteEvalSys(String evalSysSig);

    /**
     * Gets eval sys by id.
     *
     * @param parentEvalSysSig the parent eval sys sig
     * @return the eval sys by id
     */
    EvalSystemPlan getEvalSysById(String parentEvalSysSig);

    /**
     * 导入指标体系
     * @param file
     * @param userId
     * @return
     */
    List<EvalSystemPlan> inputEvalSys(MultipartFile file, String userId);

    /**
     * 判断评估体系是否重复
     * @param file
     * @param userId
     * @return
     */
    ResponseResult isExistEvalSys(MultipartFile file, String userId);

    /**
     * 导出评估体系
     * @param evalSysIds
     * @return
     */
    ResponseEntity exportEvalSys(List<String> evalSysIds);

    /**
     * 获取要发送给gaeactor的想定评估体系
     * @param evalSig
     * @return
     */
    EvalSystemPlanDto getGaeactorEvalSys(String evalSig);
}
