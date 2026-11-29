package com.gaea.doe.pojo;

import lombok.Data;

/**
 * The type Do e param.
 */
@Data
public class DoEParam {
    /**
     * 参数1
     */
    private String param1;

    /**
     * 参数1类型
     */
    private String param1Type;

    /**
     * 参数2
     */
    private String param2;

    /**
     * 参数2类型
     */
    private String param2Type;

    /**
     * 倍数关系
     */
    private int multiple;

    /**
     * 参数取值
     */
    private Double value;
}
