package com.gaea.dataClean;


import org.json.JSONArray;
import org.json.JSONObject;
import org.taskflow.core.operator.IOperator;

import java.util.HashMap;
import java.util.List;
import java.util.Map;

public class ThresholdFilter implements IOperator<List<Object>, Map<String, Double>> {

    @Override
    public Map<String, Double> execute(List<Object> param) throws Exception {
        System.out.println("--------------------门限过滤开始--------------------------");

        System.out.println("门限过滤输入内容：");
        System.out.println(param.toString());


        // 解析 JSON 字符串
        JSONArray jsonArray = new JSONArray(param.toString());

        //总文档数
        int totalDoc = jsonArray.length();
        //不合格数
        int qualifiedNum = totalDoc;

        Map<String, Double> map = new HashMap<>();

        for (int i = 0; i < jsonArray.length(); i++) {
            //每一个文档
            JSONObject jsonObject1 = jsonArray.getJSONObject(i);
            JSONArray jsonArray1 = jsonObject1.getJSONArray("consensusParams");

            // 遍历 JSON 对象中的键值对
            boolean found = false;
            for (int j = 0; j < jsonArray1.length(); j++) {
                try {
                    JSONObject jsonObject = jsonArray1.getJSONObject(j);
                    JSONArray consensusParamResultContent = jsonObject.getJSONArray("consensusParamResultContent");
                    String contentString = consensusParamResultContent.get(0).toString();
                    Double value = Double.parseDouble(contentString);

                    // 检查值是否为空
                    if (value == null) {
                        qualifiedNum = qualifiedNum - 1;
                        found = true;
                        break;
                    }
                } catch (Exception e) {
                    qualifiedNum = qualifiedNum - 1;
                    found = true;
                    break;
                }
            }

            if (!found) {
                for (int j = 0; j < jsonArray1.length(); j++) {
                    JSONObject jsonObject = jsonArray1.getJSONObject(j);
                    Object key = jsonObject.get("consensusParamNameI18n");
                    JSONArray consensusParamResultContent = jsonObject.getJSONArray("consensusParamResultContent");
                    String contentString = consensusParamResultContent.get(0).toString();
                    Double value = Double.parseDouble(contentString);
                    map.merge(key.toString(), value, Double::sum);
                }
            }
        }

        //获取map中所有value的数据平均数
        System.out.println(totalDoc);
        System.out.println(qualifiedNum);
        if(qualifiedNum!=0) {
            for (Map.Entry<String, Double> entry : map.entrySet()) {
                Double value = entry.getValue();
                if (value > 0) {
                    value = value / qualifiedNum;
                    map.replace(entry.getKey(), value);
                }
            }
            Double index = (double) qualifiedNum / (double) totalDoc;
            map.put("文档合格率", index);
        }else{
            map.put("文档合格率", 0.0);
        }

        System.out.println("门限过滤结果:");
        for (Map.Entry<String, Double> entry : map.entrySet()) {
            System.out.println(entry.getKey() + ": " + entry.getValue());
        }


        System.out.println("--------------------门限过滤结束--------------------------");
        return map;
    }
}
