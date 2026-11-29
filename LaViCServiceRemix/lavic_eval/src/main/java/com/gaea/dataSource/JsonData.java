package com.gaea.dataSource;

import com.gaea.common.EvalResultConfig;
import com.google.gson.Gson;
import org.taskflow.core.exception.TaskFlowException;
import org.taskflow.core.operator.IOperator;

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Paths;

public class JsonData implements IOperator<String, EvalResultConfig> {
    private String evalResultConfig;

    public JsonData(String evalResultConfig) {
        this.evalResultConfig = evalResultConfig;
    }

    @Override
    public EvalResultConfig execute(String param) throws Exception {
        System.out.println("--------------------开始读取json文件--------------------------");
        Gson gson = new Gson();
        // 将 JSON 字符串转换回对象
        EvalResultConfig evalConfig = gson.fromJson(evalResultConfig, EvalResultConfig.class);
        System.out.println("jaonData数据" + evalConfig);
        System.out.println("--------------------json文件读取成功--------------------------");
        return evalConfig;
    }
}