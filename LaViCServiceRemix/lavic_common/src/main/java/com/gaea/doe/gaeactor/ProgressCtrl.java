package com.gaea.doe.gaeactor;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@AllArgsConstructor
@NoArgsConstructor
public class ProgressCtrl {
    /**
     * prgctrl:设置仿真速度
     * processctrl:设置仿真状态
     */
    private String ctrltype;


    /**
     *  prgctrl:设置仿真速度
     *  [0.0-100.0]
     *  processctrl:设置仿真状态
     *  start:启动
     *  pause:暂停
     *  resume:继续
     *  stop:终止
     */
    private String ctrlparam;

    private String simid;
}
