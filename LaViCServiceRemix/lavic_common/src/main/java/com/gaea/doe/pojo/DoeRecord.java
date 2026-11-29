package com.gaea.doe.pojo;

import lombok.Data;

/**
 * DoeRecord
 * <p>
 *
 * @author LRR
 * @since 2025/3/12
 */
@Data
public class DoeRecord {

    /**
     * doeId
     */
    private String doeId;


    /**
     * 用户已运行当前DOE下的数量
     */
    private int doeUsedNum;


    /**
     * 用户当前运行的Doe下运行的总数（包括运行的和未运行的）
     */
    private int doeTotalNum;
}
