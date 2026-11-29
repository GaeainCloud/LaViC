package com.gaea.rlconfig.pojo;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * RlProtobuf
 * <p>
 * @author LRR
 * @since 2026/1/20
 */
@Data
public class RlProtobuf {

    /**
     * 名称
     */
    @ApiModelProperty("名称")
    private String protoName;

    /**
     * proto解析后的参数
     */
    @ApiModelProperty("proto解析后的参数")
    private List<RlProtoVar> vars;
}
