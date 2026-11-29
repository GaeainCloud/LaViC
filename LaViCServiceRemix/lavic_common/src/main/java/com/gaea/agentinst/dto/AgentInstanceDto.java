package com.gaea.agentinst.dto;

import com.gaea.agent.pojo.AgentJetdsCode;
import com.gaea.agent.pojo.ModelUrlSymbol;
import com.gaea.agentpattern.pojo.PatternWayPoint;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.model.pojo.Model;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;
import java.util.Map;

/**
 * The type Agent instance dto.
 *
 * @Author lrr
 * @Date 2024 /1/19 17:10
 */
@Data
@Document(collection = "AgentInstance") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("实例")
public class AgentInstanceDto {

    /**
     * AgentKey
     */
    @ApiModelProperty("AgentKey Agent的唯一标识")
    private String agentKey;

    /**
     * Agent描述
     */
    @ApiModelProperty("Agent描述")
    private String agentDesc = "";



    /**
     * 组装的父级路径
     */
    @ApiModelProperty("组装的父级路径")
    private String asmParentPath;


    /**
     * AgentId
     */
    @Id
    @ApiModelProperty("AgentId Agent实例的唯一标识")
    private String agentId = SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 实例别名
     */
    @ApiModelProperty("实例别名")
    private String instanceName;

    /**
     * 实例Id
     */
    @ApiModelProperty("保留字段")
    private String agentInstId;

    /**
     * 偏移量id
     */
    @ApiModelProperty("偏移量id")
    private String agentOffsetKey;

    /**
     * 装备Agent分类代码
     * */
    @ApiModelProperty("装备Agent分类代码")
    private List<AgentJetdsCode> agentJetdsCodes;


    /**
     * Agent关键字
     */
    @ApiModelProperty("Agent关键字")
    private String agentKeyword;

    /**
     * 组装关系key
     */
    @ApiModelProperty("组装关系key")
    private String asmKey;

    /**
     * 组装关系名称
     */
    @ApiModelProperty("组装关系名称")
    private String agentName;

    /**
     * 组装关系名称翻译
     */
    @ApiModelProperty("组装关系名称翻译")
    private String agentNameI18n;

    /**
     * Agent类型
     */
    @ApiModelProperty("Agent类型")
    private String agentType;

    /**
     * 模型路径
     */
    @ApiModelProperty("模型路径")
    private String modelUrlSlim;

    /**
     * pak路径
     */
    @ApiModelProperty("pak路径")
    private String modelUrlFat;

    /**
     * pak路径
     */
    @ApiModelProperty("pak路径")
    private String modelUrlPAK = "";

    /**
     * 保留路径
     */
    @ApiModelProperty("保留路径")
    private String modelUrlMedium;

    /**
     * 模型URL标识列表
     */
    @ApiModelProperty("模型URL标识列表")
    private List<ModelUrlSymbol> modelUrlSymbols;

    /**
     * 子实例
     */
    @ApiModelProperty("子实例")
    private List<AgentInstanceDto> subAgentInstances;

    /**
     * 敌我识别码
     * 9个整数
     * 上帝视角 000000000
     * 实例化
     */
    @ApiModelProperty("敌我识别码")
    private String iffcode = "";

    /**
     * 生命值
     * @param map
     * @return
     */
    private Double healthPoint;

    /**
     * 航路点列表
     */
    @ApiModelProperty("航路点列表")
    private List<PatternWayPoint> waypoints;


    @ApiModelProperty("所属阵营")
    private String agentCamp;


    /**
     * 激活航路点列表索引
     */
    @ApiModelProperty("激活航路点列表索引")
    private Integer waypointsIndexActive = 0;


    /**
     * 三维模型
     */
    @ApiModelProperty("三维模型")
    private Model model;


    /**
     * Gets agent instance.
     *
     * @param map the map
     * @return the agent instance
     */
    public AgentInstanceDto getAgentInstance(Map<String, Object> map) {
        // 将 Node 对象转换为 AgentInstanceDto 对象
        AgentInstanceDto agentInstanceDto = new AgentInstanceDto();

        // 从 Node 中提取属性并设置到 AgentInstanceDto 对象中
        if(map.get("agentId") != null ) {
            agentInstanceDto.setAgentId(map.get("agentId").toString());
        }
        if(map.get("agentKey") != null ) {
            agentInstanceDto.setAgentKey(map.get("agentKey").toString());
        }
        if(map.get("agentName") != null ) {
            agentInstanceDto.setAgentName(map.get("agentName").toString());
        }
        if(map.get("agentType") != null ) {
            agentInstanceDto.setAgentType(map.get("agentType").toString());
        }
        if(map.get("asmKey") != null ) {
            agentInstanceDto.setAsmKey(map.get("asmKey").toString());
        }
        if(map.get("asmParentPath") != null ) {
            agentInstanceDto.setAsmParentPath(map.get("asmParentPath").toString());
        }
        if(map.get("modelUrlFat") != null ) {
            agentInstanceDto.setModelUrlFat(map.get("modelUrlFat").toString());
        }
        if(map.get("modelUrlMedium") != null ) {
            agentInstanceDto.setModelUrlMedium(map.get("modelUrlMedium").toString());
        }
        if(map.get("modelUrlPAK") != null ) {
            agentInstanceDto.setModelUrlPAK(map.get("modelUrlPAK").toString());
        }
        if(map.get("modelUrlSlim") != null ) {
            agentInstanceDto.setModelUrlSlim(map.get("modelUrlSlim").toString());
        }
        if(map.get("agentOffsetKey") != null ) {
            agentInstanceDto.setAgentOffsetKey(map.get("agentOffsetKey").toString());
        }
        if(map.get("agentInstId") != null ) {
            agentInstanceDto.setAgentInstId(map.get("agentInstId").toString());
        }
        if(map.get("agentKeyword") != null ) {
            agentInstanceDto.setAgentKeyword(map.get("agentKeyword").toString());
        }
        if (map.get("iffcode") != null ) {
            agentInstanceDto.setIffcode(map.get("iffcode").toString());

        }
        return agentInstanceDto;
    }

}
