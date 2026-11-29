package com.gaea.cmo.util;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.doe.pojo.Experiment;
import com.gaea.rlconfig.pojo.RlConfig;
import com.google.gson.Gson;
import com.google.gson.GsonBuilder;
import com.google.gson.JsonParser;
import org.springframework.stereotype.Component;

/**
 * RlConfigUtil
 * <p>
 * @author LRR
 * @since 2026/1/22
 */
@Component
public class RlConfigUtil {

    Gson gson = new GsonBuilder().disableHtmlEscaping().create();

    ObjectMapper objectMapper = new ObjectMapper();


    /**
     * 运行时添加实例后启动
     *
     * @param rlConfig
     * @param url
     * @return
     * @throws Exception
     */
    public String startTrain(RlConfig rlConfig, String url) throws Exception {
        System.out.println("-----------------------------------------------------启动训练------------------------------------------------------------------");
        System.out.println(gson.toJson(rlConfig));
        String result = HttpClient.linkGaeactor(gson.toJson(rlConfig), url + "/start", "POST");
        System.out.println(result);
        //提取responseCode
        System.out.println("-----------------------------------------------------启动完成------------------------------------------------------------------");
        return result;
    }


    /**
     * 运行时添加实例后启动
     *
     * @param rlConfigSig
     * @param url
     * @return
     * @throws Exception
     */
    public String stopTrain(String rlConfigSig, String url) throws Exception {
        System.out.println("-----------------------------------------------------关闭训练------------------------------------------------------------------");
        String result = HttpClient.linkGaeactor(null, url + "/stop?rlConfigSig="+rlConfigSig, "POST");
//        System.out.println(result);
        System.out.println("-----------------------------------------------------关闭完成------------------------------------------------------------------");
        return result;
    }

    /**
     * 运行时添加实例后启动
     *
     * @param rlConfigSig
     * @param url
     * @return
     * @throws Exception
     */
    public String getStatus(String rlConfigSig,String url) throws Exception {
        System.out.println("-----------------------------------------------------获取状态------------------------------------------------------------------");
        String result = HttpClient.linkGaeactor(null, url + "/status?rlConfigSig="+rlConfigSig, "GET");
//        System.out.println(result);
        System.out.println("-----------------------------------------------------获取状态完成------------------------------------------------------------------");
        return result;
    }

    public static void main(String[] args) {
        System.out.println("-----------------------------------------------------关闭训练------------------------------------------------------------------");
        String result = null;
        try {
            result = HttpClient.linkGaeactor(null,  "http://127.0.0.1:8000/stop?rlConfigSig=rl_231707693300805632", "POST");
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
//        System.out.println(result);
        System.out.println("-----------------------------------------------------关闭完成------------------------------------------------------------------");
    }


}
