package com.gaea.camp.dto;


import com.gaea.camp.pojo.Camp;
import com.gaea.cmo.util.UniqueCode;
import lombok.Data;

/**
 * The type Camp param.
 *
 * @Author lrr
 * @Date 2023 /4/10 13:41
 */
@Data
public class CampParam {
    /**
     * 模板指纹
     */
    private String templateFingerprint;

    /**
     * 阵营的关键字名称，命名规则同标识符
     */
    private String nameKey="CAMP_"+ UniqueCode.generate();

    /**
     * 阵营英文名称
     */
    private String nameEn;

    /**
     * 阵营中文名称
     */
    private String nameCn;

    /**
     * 阵营最大限制人口（对抗双方实例化实体数量上限限制）
     */
    private Integer maxPopulations;

    /**
     * 建制模式（实体的组织模式，默认可以先不选择，保留后续使用）
     */
    private String orgPattern=null;


//    /**
//     * Get camp camp.
//     *
//     * @param campParam the camp param
//     * @return the camp
//     */
//    public Camp getCamp(CampParam campParam){
//        return new Camp("",campParam.nameKey,campParam.nameEn,campParam.nameCn,campParam.maxPopulations,campParam.orgPattern);
//    }

    public CampParam(String nameKey, String nameEn, String nameCn, Integer maxPopulations, String orgPattern) {
        this.nameKey = nameKey;
        this.nameEn = nameEn;
        this.nameCn = nameCn;
        this.maxPopulations = maxPopulations;
        this.orgPattern = orgPattern;
    }
}
