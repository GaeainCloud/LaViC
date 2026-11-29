package com.gaea.doe.gaeactor;

import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.doe.pojo.DoeResult;
import com.gaea.doe.pojo.VarSelection;
import com.gaea.simulation.pojo.ScenarioLifecycleCtrl;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import org.springframework.data.annotation.Id;

import java.util.List;

/**
 * The type Do e config dto.
 */
@Data
@ApiModel("实验设计配置")
public class DoEConfigDto {
    /**
     * 实验设计指纹
     */
    @ApiModelProperty("实验设计指纹")
    @Id
    private String doeConfigSig = "doecfg_" + SnowflakeIdGenerator.getInstance().nextId().toString();

    /**
     * 关联想定指纹
     */
    @ApiModelProperty("关联想定指纹")
    private String attachedScenarioSig;

    /**
     * DOE主题
     */
    @ApiModelProperty("DOE主题")
    private String topic;

    /**
     * DOE背景
     */
    @ApiModelProperty("DOE背景")
    private String background;

    /**
     * DOE目的
     */
    @ApiModelProperty("DOE目的")
    private String purpose;

    /**
     * 采样方法
     * 可选的方法有;
     * 田口方法
     * 二水平K因子方法
     * 网格全因子方法
     */
    @ApiModelProperty("采样方法")
    private String samplingMethod;

    /**
     * 分析因子设计
     * 均匀设计
     * 相对设计
     * 自由设计
     */
    @ApiModelProperty("分析因子设计")
    private String factorDesign;

    /**
     * 实验运行数量限制
     */
    @ApiModelProperty("实验运行数量限制")
    private Integer runningInstanceNumMax;

    /**
     *  参数选择
     */
    @ApiModelProperty("参数选择")
    private List<VarSelection> varSelections;

    /**
     * 体系推演生命周期控制
     */
    @ApiModelProperty("体系推演生命周期控制")
    private ScenarioLifecycleCtrl scenarioLifecycleCtrls;

    /**
     * 运行信息
     */
    @ApiModelProperty("实验设计运行信息")
    private DoeResult doeResult;

}
