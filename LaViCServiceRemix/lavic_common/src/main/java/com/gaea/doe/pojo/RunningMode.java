package com.gaea.doe.pojo;

import lombok.Data;

/**
 * The type Running mode.
 */
@Data
public class RunningMode {


    private boolean transposdata  = true;

    private boolean transposdatapoi = true;

    private boolean transsensordata = true;

    private boolean transeventdata = true;

    private boolean recordrecivedata = true;

    //true 用运行样式，false 使用does
    private boolean createbyruntimedata = true;

    //使用doe后自动启动
    private boolean experimentautostart = true;

    private boolean dealupdateevent = true;

    private boolean dealsensingfilter = true;

    private boolean dealeventorder = true;

    private boolean clearoldsensingforce = true;

    private boolean runningparallel = true;

    private boolean mode939 = true;

}
