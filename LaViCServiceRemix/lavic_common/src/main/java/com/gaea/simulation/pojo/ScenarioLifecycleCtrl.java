package com.gaea.simulation.pojo;


import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import io.swagger.annotations.ApiModel;
import lombok.Data;

/**
 * 体系推演生命周期控制
 * 体系推演的生命周期控制主要实现定量控制样式起始和退出的逻辑机制。
 * 生命周期控制数据结构在想定发起运行前发送给GaeactorHub
 * （如果一个GaeactorHub内含一个想定），
 * 此时生命周期控制数据结构中描述了推演过程的起始和退出条件。
 * <p>
 * <p>
 * 数据结构使用方法：
 * 1. 注意上面数据结构
 * 1. 在静态存储时，可以存储在想定的数据结构中
 * 2. 在实验设计时，可以根据需要进行启停条件的配置的变更，但是建议使用默认的静态存储在想定中的配置
 * 2. 在运行样式所在想定启动前发送给GaeactorHub
 * 3. 区分enteringCriterions和exitingCriterions，分别用于识别当前想定开始和结束的关系的判断列表，此列表每一项都做一个方面的判定
 * 4. 区分enteringCriterionsSummary和exitingCriterionsSummary，用于综合enteringCriterions和exitingCriterions的判定结果，对其判定结果做最终的布尔运算后，得到是否最终触发写入共享内存的退出标志位
 * 5. 最终判定结果enteringCriterionsSummary的criterionSummaryExpr表达式返回true，此时可以将想定开始的标志指定为true，并publish一个Redis事件信号指示想定开始；
 * 6. 最终判定结果exitingCriterionsSummary的criterionSummaryExpr表达式返回true，此时可以将想定结束的标志指定为true，并publish一个Redis事件信号指示想定退出；*  *  *
 */
@Data
@ApiModel("体系推演生命周期")
@JsonIgnoreProperties(ignoreUnknown = true)
public class ScenarioLifecycleCtrl {
    /**
     * 绑定的想定指纹
     * */
    private String sostepSig = "";

    /**
     * 判据列表
     */
    private Criterion criterions;
}
