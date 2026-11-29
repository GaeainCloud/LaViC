package com.gaea.service.doe;



import com.gaea.doe.dto.IntelligenceTemp;
import com.gaea.doe.pojo.Intelligence;

import java.util.List;

/**
 * @Author lrr
 * @Date 2023/4/7 16:09
 */
public interface IntelligenceService {
    /**
     * 添加情报
     * @param intelligence
     * @return
     */
    Intelligence addIntelligence(Intelligence intelligence);

    /**
     * 查询所有情报信息
     * @return
     */
    List<IntelligenceTemp> getAll(Integer pageNum);

    /**
     * 储存421情报信息
     * @param intelligence
     * @return
     */
    IntelligenceTemp saveIntelligence(IntelligenceTemp intelligence);
}
