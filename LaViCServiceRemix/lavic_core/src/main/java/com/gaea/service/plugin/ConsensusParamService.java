package com.gaea.service.plugin;


import com.gaea.eval.pojo.ConsensusParam;
import com.gaea.simulation.pojo.Simulation;
import org.springframework.data.domain.Page;

import java.util.List;

/**
 * @Description 共识参数接口
 * @Author lrr
 * @Date 2024 /2/5 17:02
 */
public interface ConsensusParamService {
    ConsensusParam saveCsParam(ConsensusParam param);

    Page<ConsensusParam> getCsParam(String csName, String pageNum, String pageSize);

    ConsensusParam getCsParamById(String csId);

    ConsensusParam updateCsParam(ConsensusParam param);

    boolean deleteCsParam(String csId);
}
