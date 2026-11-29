package com.gaea.doe.redis;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import lombok.Data;

/**
 * The type Ooda data.
 */
@Data
@JsonIgnoreProperties(ignoreUnknown = true)
public class OODAData {

    /**
     * *终止点
     */
    private String dst;

    /**
     * *参数信息
     */
    private OODAContent ooda_content;

    /**
     * 类型、关系、边
     */
    private String ooda_type;

    /**
     * * 状态
     */
    private String ooda_status;

    /**
     * 起始点参与方
     */
    private String src_iffcode;

    /**
     * 终止点参与方
     */
    private String dst_iffcode;


    /**
     * *起始点
     */
    private String src;

    /**
     * update_physics_time
     */
    private String update_physics_time;
}
