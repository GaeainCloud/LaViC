package com.gaea.dataClean;

import com.gaea.common.ConsensusParamConfig;
import com.gaea.common.EvalResultConfig;
import org.json.JSONArray;
import org.json.JSONObject;
import org.taskflow.core.operator.IOperator;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

public class JsonExtra implements IOperator<EvalResultConfig, List<Map<Object, List<Object>>>> {
    @Override
    public List<Map<Object, List<Object>>> execute(EvalResultConfig param) throws Exception {
        System.out.println("--------------------仿真运行结果提取开始--------------------------");

        System.out.println(param);

        // 创建一个列表来存储结果
        List<Map<Object, List<Object>>> resultList = new ArrayList<>();

        List<ConsensusParamConfig> consensusParams = param.getConsensusParams();

        if(consensusParams==null || consensusParams.isEmpty()){
            System.out.println("评估结果为空！");
            return null;
        }


        // 遍历 consensusParams 数组
        for (ConsensusParamConfig cs:consensusParams){
            // 获取 consensusParamKeyword 和 consensusParamResultContent
            String keyword = cs.getConsensusParamKeyword();
            List<String> consensusParamResultContent = cs.getConsensusParamResultContent();

            // 转换 JSONArray 到 List<String>
            List<Object> consensusParamResultContentList = new ArrayList<>();
            for (int k = 0; k < consensusParamResultContent.size(); k++) {
                consensusParamResultContentList.add(consensusParamResultContent.get(k));
            }

            // 创建一个 Map 来存储当前的 keyword 和 resultContent
            Map<Object, List<Object>> map = new HashMap<>();
            map.put(keyword, consensusParamResultContentList);

            // 将 Map 添加到结果列表中
            resultList.add(map);
        }


        System.out.println("Json提取结果：");
        for (Map<Object, List<Object>> map : resultList) {
            System.out.println(map);
        }

        System.out.println("--------------------仿真运行结果提取结束--------------------------");
        return resultList;
    }
}