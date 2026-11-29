package com.gaea.agentpattern.pojo;

import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * The type Axn time out.
 *
 * @Author lrr
 * @Date 2024 /1/25 17:44 计时结束后触发timeEventAssignee实例Agent中定义的某个动作
 */
@Data
@ApiModel("计时结束后触发timeEventAssignee实例Agent中定义的某个动作")
public class AxnTimeOut {

     /**
      * 执行时机
      */
     @ApiModelProperty("动作执行偏移量，单位ms，粒度50ms。 0 - onStart时间块开始就执行 -1 - onStop时间块结束就执行 ")
     private int axnTimingOffset;

     /**
      * 动作条件门限
      */
     @ApiModelProperty("动作条件门限，当条件门限满足时，触发动作")
     private List<String> axnCondGate;

     /**
      * 动作关键字
      */
     @ApiModelProperty("动作关键字，当事件关键字满足时，触发动作")
     private String axnKeyword;

     /**
      * 动作默认参数
      */
     @ApiModelProperty("动作默认参数")
     private Object axnDefaultParams;

     /**
      * 动作默认参数扩展
      */
     @ApiModelProperty("动作默认参数扩展")
     private List<String> axnDefaultParamsExt;

     /**
      * 动作如果有参数，是否询问用户是否更改参数
      */
     @ApiModelProperty("动作如果有参数，是否询问用户是否更改参数")
     private boolean axnQueryDialog;
}
