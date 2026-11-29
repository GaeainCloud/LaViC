package com.gaea.plugin.pojo.csplugin;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

/**
 * The type Check sum.
 *
 * @Author lrr
 * @Date 2023 /3/10 23:51
 */
@Data
public class CheckSum {

    /**
     * 校验起始索引
     * 给定的一串二进制字节序，从哪个索引开始进行校验算法的计算
     */
    @ApiModelProperty("校验起始索引")
    private int startIndex;

    /**
     * 校验终止索引
     * 给定的一串字节序，从哪个索引结束进行校验算法的计算，例如取值为-3表示停止在倒数第三个字节索引（包含倒数第三个索引）
     */
    @ApiModelProperty("校验终止索引")
    private int endIndex;

    /**
     * 校验端模式
     * 校验算法计算得到结果后是否要设定端模式
     * 0 - 小端模式
     * 1 - 大端模式
     */
    @ApiModelProperty("校验端模式")
    private String endianness;

    /**
     * 当前校验算法是否针对某个特定的消息键进行校验，如果留空那么就会针对所有的消息建生效
     */
    @ApiModelProperty("当前的校验插件匹配报文消息键")
    private String matchingMsgkey;

    /**
     * 校验参数
     */
    @ApiModelProperty("校验参数")
    private String param;

    /**
     * 校验插件名称
     */
    @ApiModelProperty("校验插件名称")
    private String plugin;

    /**
     * 校验插件优先级
     * 一个数据报协议定义中，可能会存在多个校验算法，它们执行的优先级需要按照priority从小到大的顺序执行，例如优先级为0的校验算法要先于优先级为1的校验算法执行
     */
    @ApiModelProperty("校验插件优先级")
    private int priority;

    /**
     * 校验插件设置
     */
    @ApiModelProperty("校验插件设置")
    private Setting settings;

    /**
     * 校验插件设置的字串化
     */
    @ApiModelProperty("校验插件设置的字串化")
    private String settingsjos;

}
