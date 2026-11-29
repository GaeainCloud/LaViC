package com.gaea.cmo.util;

import cn.hutool.json.JSONArray;
import cn.hutool.json.JSONObject;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.build.BuildAgent;
import com.gaea.debugger.dto.DebugDir;
import com.gaea.doe.gaeactor.*;
import com.gaea.doe.pojo.Experiment;
import com.gaea.eval.dto.EvalSystemPlanDto;
import com.gaea.simulation.pojo.WeatherModel;
import com.google.gson.Gson;
import com.google.gson.GsonBuilder;
import com.google.gson.JsonArray;
import com.google.gson.JsonElement;
import com.google.gson.JsonNull;
import com.google.gson.JsonObject;
import com.google.gson.JsonPrimitive;
import org.springframework.stereotype.Component;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URI;
import java.net.URL;
import java.net.http.HttpRequest;
import java.net.http.HttpResponse;
import java.time.Instant;
import java.util.List;
import java.util.regex.Pattern;

@Component
public class GaeactorUtil {
    private static final int MANAGER_CONTROL_READ_TIMEOUT_MS = 10000;


    Gson gson = new GsonBuilder().disableHtmlEscaping().create();
    Gson specialFloatingPointGson = new GsonBuilder().disableHtmlEscaping().serializeSpecialFloatingPointValues().create();
    private static final Pattern UNICODE_ESCAPE_PATTERN = Pattern.compile("\\\\u([0-9a-fA-F]{4})");

    ObjectMapper objectMapper = new ObjectMapper();


    /**
     * 运行时添加实例后启动
     *
     * @param experiment
     * @param url
     * @return
     * @throws Exception
     */
    public String experimentStart(Experiment experiment, String url) throws Exception {
        System.out.println("-----------------------------------------------------运行时添加实例后启动------------------------------------------------------------------");
        String result = HttpClient.linkGaeactor(gson.toJson(experiment), url + "/ExperimentStart", "POST");
        System.out.println("-----------------------------------------------------运行时添加实例后启动完成------------------------------------------------------------------");
        return result;
    }


    /**
     * @param agentPattern
     * @param url
     * @return
     * @throws Exception
     */
    public String setRunningMode(AgentPatternDto agentPattern, String url) throws Exception {
        System.out.println("-----------------------------------------------------发送运行样式------------------------------------------------------------------");
        String respons = HttpClient.linkGaeactor(gson.toJson(agentPattern), url + "/AgentRuntimeQuery", "POST");
        System.out.println("-----------------------------------------------------发送运行样式完成------------------------------------------------------------------");
        return respons;
    }

    private void sanitizeSpecialFloatingPointValues(JsonElement element) {
        if (element == null || element.isJsonNull()) {
            return;
        }
        if (element.isJsonArray()) {
            JsonArray array = element.getAsJsonArray();
            for (int i = 0; i < array.size(); i++) {
                JsonElement child = array.get(i);
                if (isInvalidFloatingPoint(child)) {
                    array.set(i, JsonNull.INSTANCE);
                } else {
                    sanitizeSpecialFloatingPointValues(child);
                }
            }
            return;
        }
        if (element.isJsonObject()) {
            JsonObject object = element.getAsJsonObject();
            for (String key : object.keySet()) {
                JsonElement child = object.get(key);
                if (isInvalidFloatingPoint(child)) {
                    object.add(key, JsonNull.INSTANCE);
                } else {
                    sanitizeSpecialFloatingPointValues(child);
                }
            }
        }
    }

    private boolean isInvalidFloatingPoint(JsonElement element) {
        if (element == null || !element.isJsonPrimitive()) {
            return false;
        }
        JsonPrimitive primitive = element.getAsJsonPrimitive();
        if (!primitive.isNumber()) {
            return false;
        }
        double value = primitive.getAsDouble();
        return Double.isNaN(value) || Double.isInfinite(value);
    }


    /**
     * 获取gaeactor启动状态
     *
     * @param url
     * @return
     * @throws Exception
     */
    public boolean getGroupStatus(String url) throws Exception {
        boolean flag = true;
        long start = System.currentTimeMillis();
        while (flag) {
            try {
                Thread.sleep(2000);
                long end = System.currentTimeMillis();
                if (end - start >= 30000) {
                    System.out.println("获取状态请求超时！");
                    //返回
                    return false;
                } else {
                    String status = NoParamLinkGet(url + "/getGroupStatus");
                    if (status == null) {
                        continue;
                    }
                    if (status.equals("ready")) {
                        System.out.println("gaeactor 启动状态" + status);
                        System.out.println("连接成功");
                        return true;
                    } else {
                        flag = true;
                    }
                }

            } catch (Exception e) {
                e.printStackTrace();
                flag = true;
            }
        }
        return false;
    }


    /**
     * 发送条令
     *
     * @param doctrinesdto
     * @param url
     * @return
     * @throws Exception
     */
    public String doctrinesConfig(DoctrinesDto doctrinesdto, String url) throws Exception {
        System.out.println("-----------------------------------------------------发送条令------------------------------------------------------------------");
        //System.out.println(gson.toJson(doctrinesdto));
        String respons = HttpClient.linkGaeactor(gson.toJson(doctrinesdto), url + "/DoctrinesConfig", "POST");
        System.out.println("-----------------------------------------------------发送条令完成------------------------------------------------------------------");
        System.out.println(respons);
        return respons;
    }


    /**
     * 发送编队数据
     *
     * @param formations
     * @param url
     * @return
     * @throws Exception
     */
    public String formationsData(Formations formations, String url) throws Exception {
        System.out.println("-----------------------------------------------------发送编队数据------------------------------------------------------------------");
        //System.out.println(gson.toJson(formations));
        String respons = HttpClient.linkGaeactor(gson.toJson(formations), url + "/FormationsData", "POST");
        System.out.println("-----------------------------------------------------发送编队数据完成------------------------------------------------------------------");
        System.out.println(respons);
        return respons;
    }

    /**
     * 发送给气象模型数据
     * @param weatherModel
     * @param url
     */
    public String WeatherData(List<WeatherModel> weatherModel, String url) throws Exception {
        System.out.println("-----------------------------------------------------发送气象------------------------------------------------------------------");
        String respons = null;
        if (weatherModel != null) {
            for (WeatherModel item : weatherModel) {
                GaeactorWeather weather = new GaeactorWeather();
                weather.setAreaId(item.getWeatherModelSig());
                weather.setModelJson(gson.toJson(item));
                System.out.println(new Gson().toJson(weather));
                respons = HttpClient.linkGaeactor(new Gson().toJson(weather), url + "/InputWeatherCustom", "POST");
                System.out.println(respons);
            }
        }
        System.out.println("-----------------------------------------------------发送气象完成------------------------------------------------------------------");
        return respons;
    }


    /**
     * 发送建筑数据
     * @param buildings
     * @param url
     */
    public String buildingsData(List<BuildAgent> buildings, String url) throws Exception {
        System.out.println("-----------------------------------------------------发送建筑------------------------------------------------------------------");
        String respons = null;
        if (buildings != null) {
            for (BuildAgent item : buildings) {
                GaeactorBuild build = new GaeactorBuild();
                build.setAreaId(item.getBuildAgentKey());
                JsonElement featuresJson = specialFloatingPointGson.toJsonTree(item.getFeatures());
                sanitizeSpecialFloatingPointValues(featuresJson);
                build.setGeoJson(gson.toJson(featuresJson));
                respons = HttpClient.linkGaeactor(new Gson().toJson(build), url + "/InputBuildingCustom", "POST");
                System.out.println(respons);
            }
        }
        System.out.println("-----------------------------------------------------发送建筑完成------------------------------------------------------------------");
        return respons;
    }


    /**
     * 发送DoE
     *
     * @param doEConfigDto
     * @param url
     * @return
     * @throws Exception
     */
    public String experimentConfig(DoEConfigDto doEConfigDto, String url) throws Exception {
        System.out.println("-----------------------------------------------------发送DoE------------------------------------------------------------------");
        //System.out.println(gson.toJson(doEConfigDto));
        String respons = HttpClient.linkGaeactor(gson.toJson(doEConfigDto), url + "/ExperimentConfig", "POST");
        System.out.println("-----------------------------------------------------发送DoE完成------------------------------------------------------------------");
        System.out.println(respons);
        return respons;
    }


    /**
     * 查询启动的实例
     *
     * @param agentPattern
     * @param url
     * @return
     * @throws Exception
     */
    public String agentRuntimeQuery(AgentPatternDto agentPattern, String url) throws Exception {
        System.out.println("-----------------------------------------------------查询启动的实例------------------------------------------------------------------");
        String respons = HttpClient.linkGaeactor(gson.toJson(agentPattern), url + "/AgentRuntimeQuery", "POST");
        System.out.println("-----------------------------------------------------查询启动的实例完成------------------------------------------------------------------");
        return respons;
    }


    /**
     * 向gaeactor发送运行样式
     *
     * @param agentRunningPattern
     * @param url
     * @throws Exception
     */
    public String runtimeData(AgentRunningPattern agentRunningPattern, String url) throws Exception {
        System.out.println("-----------------------------------------------------发送运行样式------------------------------------------------------------------");
        //System.out.println(gson.toJson(agentRunningPattern));
        String respons = HttpClient.linkGaeactor(gson.toJson(agentRunningPattern), url + "/RuntimeData", "POST");
        System.out.println("-----------------------------------------------------发送运行样式完成------------------------------------------------------------------");
        return respons;
    }


    /**
     * 向gaeactor发送AgentList
     *
     * @param agentDto
     * @param url
     * @throws Exception
     */
    public void agentData(AgentListDto agentDto, String url) throws Exception {
        System.out.println("-----------------------------------------------------发送AgentData------------------------------------------------------------------");

        //System.out.println(gson.toJson(agentDto));
        String responsUrl = HttpClient.linkGaeactor(gson.toJson(agentDto), url + "/AgentData", "POST");
        System.out.println("-----------------------------------------------------发送AgentData完成------------------------------------------------------------------");
    }


    /**
     * 设置仿真状态获速度
     *
     * @param param
     * @param url
     * @throws Exception
     */
    public String progressCtrl(ProgressCtrl param, String url) throws Exception {
        System.out.println("-----------------------------------------------------设置仿真状态/速度------------------------------------------------------------------");
        String responsUrl = HttpClient.linkGaeactor(gson.toJson(param), url + "/progressCtrl", "POST", MANAGER_CONTROL_READ_TIMEOUT_MS);
        System.out.println("-----------------------------------------------------设置仿真状态/速度完成------------------------------------------------------------------");
        return responsUrl;
    }


    /**
     * 加载回放数据
     *
     * @param reviewDto
     * @param url
     * @throws Exception
     */
    public String simulationReview(ReviewDto reviewDto, String url) throws Exception {
        System.out.println("-----------------------------------------------------加载回放数据------------------------------------------------------------------");
        String responsUrl = HttpClient.linkGaeactor(gson.toJson(reviewDto), url + "/simulationReview", "POST", MANAGER_CONTROL_READ_TIMEOUT_MS);
        System.out.println("-----------------------------------------------------加载回放数据完成------------------------------------------------------------------");
        return responsUrl;
    }


    /**
     * 启动回放
     *
     * @param reviewCtrl
     * @param url
     * @throws Exception
     */
    public String progressReviewCtrl(SimulationCtrl reviewCtrl, String url) throws Exception {
        System.out.println("-----------------------------------------------------启动回放------------------------------------------------------------------");
        String responsUrl = HttpClient.linkGaeactor(gson.toJson(reviewCtrl), url + "/progressReviewCtrl", "POST", MANAGER_CONTROL_READ_TIMEOUT_MS);
        System.out.println("-----------------------------------------------------启动回放完成------------------------------------------------------------------");
        return responsUrl;
    }


    /**
     * 连接Gaeactor
     *
     * @param param
     * @param url
     * @param method
     * @return
     * @throws Exception
     */
    public String linkGaeactor(Object param, String url, String method) throws Exception {
        URL obj = new URL(url);
        HttpURLConnection connection = (HttpURLConnection) obj.openConnection();

        // 设置请求方法为POST
        connection.setRequestMethod(method);

        // 设置请求头
        connection.setRequestProperty("accept", "application/json");
        connection.setRequestProperty("Content-Type", "application/json");


        if (param != null) {
            // 启用输出流并写入JSON数据
            connection.setDoOutput(true);
            try (OutputStream os = connection.getOutputStream()) {
                byte[] input = param.toString().getBytes("UTF-8");
                os.write(input, 0, input.length);
            }
        }

        // 获取响应代码
        int responseCode = connection.getResponseCode();
        String responseMessage = connection.getResponseMessage();

        // 读取响应内容
        StringBuilder response = new StringBuilder();
        try (BufferedReader in = new BufferedReader(new InputStreamReader(connection.getInputStream()))) {
            String inputLine;
            while ((inputLine = in.readLine()) != null) {
                response.append(inputLine);
            }
        } catch (IOException e) {
            e.printStackTrace();
        }

        connection.disconnect();
        if (response == null) {
            return responseMessage;
        } else {
            return response.toString();
        }
    }


    public static String NoParamLinkGet(String url) {
        // 创建一个HttpClient实例
        java.net.http.HttpClient client = java.net.http.HttpClient.newHttpClient();

        // 创建一个HttpRequest对象，指定请求的方法、URL和头部信息
        HttpRequest request = HttpRequest.newBuilder()
                .uri(URI.create(url))
                .header("accept", "application/json")
                .GET()
                .build();
        try {
            // 发送请求并获取响应
            HttpResponse<String> response = client.send(request, HttpResponse.BodyHandlers.ofString());

            String body = response.body();


            ObjectMapper mapper = new ObjectMapper();

            GaeactorStatus gaeactorStatus = mapper.readValue(body, GaeactorStatus.class);


            return gaeactorStatus.getStatus();
        } catch (Exception e) {
//            e.printStackTrace();
        }

        return null;
    }

    /**
     * 获取回放列表
     *
     * @return
     */
    public static List<Review> getReviewList(String url) {
        System.out.println("-----------------------------------------------------获取回放列表------------------------------------------------------------------");
        String respons = null;
        try {
            respons = HttpClient.linkGaeactor(null, url + "/getsimreview", "GET");
            if (respons != null) { // 获取reviewdatas数组
                JSONObject jsonObject = new JSONObject(respons);
                JSONArray reviewDatas = jsonObject.getJSONArray("reviewdatas");
                // 直接将JSONArray转换为List
                List<Review> reviewDataList = reviewDatas.toList(Review.class);
                // 删除 ID 为 "000000" 的 review
                reviewDataList.removeIf(review -> review.getSimid().equals("00000"));

                reviewDataList.sort((review1, review2) -> {
                    // 将字符串时间戳转换为毫秒级
                    long timestamp1 = review1.getITimeStampStart() * 1000L;
                    long timestamp2 = review2.getITimeStampStart() * 1000L;

                    // 转换为 Instant 并比较
                    Instant instant1 = Instant.ofEpochMilli(timestamp1);
                    Instant instant2 = Instant.ofEpochMilli(timestamp2);

                    return instant2.compareTo(instant1);
                });

                return reviewDataList;
            }
        } catch (Exception e) {
            throw new RuntimeException(e);
        }

        System.out.println("-----------------------------------------------------获取回放列表结束------------------------------------------------------------------");
        return null;
    }


    /**
     * 获取调试数据路径
     * @param url
     */
    public DebugDir getLogDir(String url) {
        System.out.println("-----------------------------------------------------获取调试数据路径------------------------------------------------------------------");


        String response = null;
        try {
            response = HttpClient.linkGaeactor(null, url + "/getlogdir", "GET");
            if (response == null || response.equals("")) {
                return null;
            }
            DebugDir debugDir = objectMapper.readValue(response, DebugDir.class);
            return debugDir;
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }

    /**
     * 发送评估体系
     * @param url
     */
    public void systemEvaluatePlan(EvalSystemPlanDto evalSystemPlanDto, String url) {
        System.out.println("-----------------------------------------------------发送评估体系数据------------------------------------------------------------------");
        String response = null;
        try {
            System.out.println(url);
            response = HttpClient.linkGaeactor(gson.toJson(evalSystemPlanDto), url + "/SystemEvaluatePlan", "POST");
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }


    /**
     * 获取评估结果
     * @param url
     */
    public ConsensusParamDto getSystemEvaluateResult(String url) {
        System.out.println("-----------------------------------------------------获取仿真评估结果------------------------------------------------------------------");
        String response = null;
        try {
            response = HttpClient.linkGaeactor(null, url + "/getSystemEvaluateResult", "GET");
            ConsensusParamDto consensusParamDto = objectMapper.readValue(response, ConsensusParamDto.class);
            return consensusParamDto;
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }


}
