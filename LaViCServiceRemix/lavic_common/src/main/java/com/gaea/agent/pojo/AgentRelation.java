package com.gaea.agent.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * 代理和代理之间的关系
 *
 * @Author lrr
 * @Date 2023 /8/16 9:27
 */
@Data
@Document(collection = "AgentRelation") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("Agent与Agent之间的关系")
@JsonIgnoreProperties(ignoreUnknown = true)
public class AgentRelation {
    /**
     * 父级路径是下面agentParent、agentChild、asmkey三个字段的组合，组合起来以后方便构造一个索引后，快速查询
     * 格式为
     * aparent/achild:asmkey
     */
    @ApiModelProperty("父级路径")
    private String parentPath;

    /**
     * 组装关系父级agent
     */
    @ApiModelProperty("组装关系父级agent")
    private String agentParent;

    /**
     *  组装关系子级agent
     */
    @ApiModelProperty("组装关系子级agent")
    private String agentChild;

    /**
     *  组装关系标识码
     */
    @Id
    @ApiModelProperty("组装关系标识码,唯一指纹")
    private String asmkey;

    /**
     *  组装关系名称
     */
    @ApiModelProperty("组装关系名称")
    private String asmname;

    /**
     * 某个子级agent的实体相对于agent笛卡尔坐标原点的x偏移量
     */
    @ApiModelProperty("某个子级agent的实体相对于agent笛卡尔坐标原点的x偏移量")
    private double offsetx0;

    /**
     * 某个子级agent的实体相对于agent笛卡尔坐标原点的y偏移量
     */
    @ApiModelProperty("某个子级agent的实体相对于agent笛卡尔坐标原点的y偏移量")
    private double offsety0;

    /**
     *  某个子级agent的实体相对于agent笛卡尔坐标原点的z偏移量
     */
    @ApiModelProperty("某个子级agent的实体相对于agent笛卡尔坐标原点的z偏移量")
    private double offsetz0;

    /**
     * 某个子级agent实体滚转轴偏转量
     */
    @ApiModelProperty("某个子级agent实体滚转轴偏转量")
    private double offsetroll0;

    /**
     *  某个子级agent实体俯仰轴偏转量
     */
    @ApiModelProperty("某个子级agent实体俯仰轴偏转量")
    private double offsetpitch0;

    /**
     * 某个子级agent实体方位轴偏转量
     */
    @ApiModelProperty("某个子级agent实体方位轴偏转量")
    private double offsetyaw0;

    /**
     * 保留一个一对多的外键
     */
    @ApiModelProperty("保留一个一对多的外键")
    private List<String> movaxes;


    /**
     * 是否可分离
     */
    @ApiModelProperty("是否可分离")
    private boolean detachable =false;


    /**
     * 是否可挂接
     */
    @ApiModelProperty("是否可挂接")
    private boolean attachable = false;


    /**
     * 是否可组装
     */
    @ApiModelProperty("是否可组装")
    private boolean byAssembed = false;


    /**
     * 是否删除
     * @return
     */
    @ApiModelProperty("是否删除")
    private boolean isDel = false;



}
