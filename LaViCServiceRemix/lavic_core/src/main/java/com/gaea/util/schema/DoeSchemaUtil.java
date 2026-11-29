package com.gaea.util.schema;

import com.fasterxml.jackson.core.JsonProcessingException;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.agent.pojo.Agent;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.check.pojo.CheckAgent;
import com.gaea.check.pojo.SchemaError;
import org.everit.json.schema.Schema;
import org.everit.json.schema.ValidationException;
import org.everit.json.schema.loader.SchemaLoader;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;
import org.json.JSONTokener;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

import java.io.File;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.List;

/**
 * The type Schema util.
 *
 * @Author lrr
 * @Date 2024 /1/4 14:49
 */
@Component
public class DoeSchemaUtil {
    @Value("${schema.agent}")
    private String agentSchemaPath;
    @Value("${schema.doctrine}")
    private String doctrineSchemaPath;
    @Value("${schema.agentPattern}")
    private String agentPatternPath;
    @Value("${schema.doe}")
    private String doeSchemaPath;


    /**
     * 校验Agent
     *
     * @param agent the agent
     * @return list list
     */
    public List<SchemaError> validateAgent(Object agent) {
        List<SchemaError> errors = new ArrayList<SchemaError>();
        try {
            // 读取 JSON Schema
            InputStream inputStream = getClass().getResourceAsStream("/AgentData_schema.json");

            JSONObject schemaJson = new JSONObject(new JSONTokener(inputStream));
            Schema schema = SchemaLoader.load(schemaJson);

            ObjectMapper mapper = new ObjectMapper();

            // 将对象转换为 JSON 对象
            String jsonString = mapper.writeValueAsString(agent);
            JSONObject jsonObject = new JSONObject(jsonString);

            // 使用 Schema 进行验证
            schema.validate(jsonObject);
        } catch (ValidationException e) {
            // 处理和格式化验证异常
            List<String> allMessages = e.getAllMessages();
            for (String message : allMessages) {
                System.out.println(message);
                // 找到第一个冒号的位置
                int colonIndex = message.indexOf(':');

                if(colonIndex==-1){
                    errors.add(new SchemaError("Not Found", message));
                }else {

                    // 使用substring和indexOf分割字符串
                    String jsonPath = message.substring(2, colonIndex).trim(); // 报错路径
                    String errorMessage = message.substring(colonIndex + 1).trim(); // 错误信息

                    errors.add(new SchemaError(jsonPath, errorMessage));
                }
            }
        } catch (JsonProcessingException e) {
            // 处理 JSON 处理异常
            e.printStackTrace();
        } catch (Exception e) {
            // 处理其他可能的异常
            e.printStackTrace();
        }

        return errors; // 返回错误列表
    }

    /**
     * 校验运行样式
     *
     * @param agentPattern the agent pattern
     * @return list list
     */
    public List<SchemaError> validateAgentPattern(Object agentPattern) {
        List<SchemaError> errors = new ArrayList<SchemaError>();
        try {
            // 读取 JSON Schema
            InputStream inputStream = getClass().getResourceAsStream(agentPatternPath);

            JSONObject schemaJson = new JSONObject(new JSONTokener(inputStream));
            Schema schema = SchemaLoader.load(schemaJson);

            ObjectMapper mapper = new ObjectMapper();

            // 将对象转换为 JSON 对象
            String jsonString = mapper.writeValueAsString(agentPattern);
            JSONObject jsonObject = new JSONObject(jsonString);

            // 使用 Schema 进行验证
            schema.validate(jsonObject);
        } catch (ValidationException e) {
            // 处理和格式化验证异常
            List<String> allMessages = e.getAllMessages();
            for (String message : allMessages) {
                System.out.println(message);
                // 找到第一个冒号的位置
                int colonIndex = message.indexOf(':');

                if(colonIndex==-1){
                    errors.add(new SchemaError("Not Found", message));
                }else {

                    if(colonIndex==-1){
                        errors.add(new SchemaError("Not Found", message));
                    }else {

                        // 使用substring和indexOf分割字符串
                        String jsonPath = message.substring(2, colonIndex).trim(); // 报错路径
                        String errorMessage = message.substring(colonIndex + 1).trim(); // 错误信息

                        errors.add(new SchemaError(jsonPath, errorMessage));
                    }
                }
            }
        } catch (JsonProcessingException e) {
            // 处理 JSON 处理异常
            e.printStackTrace();
        } catch (Exception e) {
            // 处理其他可能的异常
            e.printStackTrace();
        }

        return errors; // 返回错误列表
    }

    /**
     * 校验条令
     *
     * @param doctrine the doctrine
     * @return list list
     */
    public List<SchemaError> validateDoctrine(Object doctrine) {
        List<SchemaError> errors = new ArrayList<SchemaError>();
        try {
            // 读取 JSON Schema
            InputStream inputStream = getClass().getResourceAsStream(doctrineSchemaPath);

            JSONObject schemaJson = new JSONObject(new JSONTokener(inputStream));
            Schema schema = SchemaLoader.load(schemaJson);

            ObjectMapper mapper = new ObjectMapper();

            // 将对象转换为 JSON 对象
            String jsonString = mapper.writeValueAsString(doctrine);
            JSONObject jsonObject = new JSONObject(jsonString);

            // 使用 Schema 进行验证
            schema.validate(jsonObject);
        } catch (ValidationException e) {
            // 处理和格式化验证异常
            List<String> allMessages = e.getAllMessages();
            for (String message : allMessages) {
                System.out.println(message);
                // 找到第一个冒号的位置
                int colonIndex = message.indexOf(':');
                if(colonIndex==-1){
                    errors.add(new SchemaError("Not Found", message));
                }else {

                    // 使用substring和indexOf分割字符串
                    String jsonPath = message.substring(2, colonIndex).trim(); // 报错路径
                    String errorMessage = message.substring(colonIndex + 1).trim(); // 错误信息

                    errors.add(new SchemaError(jsonPath, errorMessage));
                }
            }
        } catch (JsonProcessingException e) {
            // 处理 JSON 处理异常
            e.printStackTrace();
        } catch (Exception e) {
            // 处理其他可能的异常
            e.printStackTrace();
        }

        return errors; // 返回错误列表
    }


    /**
     * 校验DoE
     *
     * @param doe the doe
     * @return list list
     */
    public List<SchemaError> validateDoe(Object doe) {
        List<SchemaError> errors = new ArrayList<SchemaError>();
        try {
            // 读取 JSON Schema
            InputStream inputStream = getClass().getResourceAsStream(doeSchemaPath);

            JSONObject schemaJson = new JSONObject(new JSONTokener(inputStream));
            Schema schema = SchemaLoader.load(schemaJson);

            ObjectMapper mapper = new ObjectMapper();

            // 将对象转换为 JSON 对象
            String jsonString = mapper.writeValueAsString(doe);
            JSONObject jsonObject = new JSONObject(jsonString);

            // 使用 Schema 进行验证
            schema.validate(jsonObject);
        } catch (ValidationException e) {
            // 处理和格式化验证异常
            List<String> allMessages = e.getAllMessages();
            for (String message : allMessages) {
                System.out.println(message);
                // 找到第一个冒号的位置
                int colonIndex = message.indexOf(':');

                if(colonIndex==-1){
                    errors.add(new SchemaError("Not Found", message));
                }else {

                    // 使用substring和indexOf分割字符串
                    String jsonPath = message.substring(2, colonIndex).trim(); // 报错路径
                    String errorMessage = message.substring(colonIndex + 1).trim(); // 错误信息

                    errors.add(new SchemaError(jsonPath, errorMessage));
                }
            }
        } catch (JsonProcessingException e) {
            // 处理 JSON 处理异常
            e.printStackTrace();
        } catch (Exception e) {
            // 处理其他可能的异常
            e.printStackTrace();
        }

        return errors; // 返回错误列表
    }


    /**
     * Validate list list.
     *
     * @param agents the test
     * @return the list
     */
    public List<String> validateList(List<Agent> agents) {
        List<String> errors = new ArrayList<String>();
        try {
            // 读取 JSON Schema
            InputStream inputStream = getClass().getResourceAsStream(agentPatternPath);
            if (inputStream == null) {
                errors.add("Schema file not found in the classpath.");
                return errors;
            }

            JSONObject schemaJson = new JSONObject(new JSONTokener(inputStream));
            Schema schema = SchemaLoader.load(schemaJson);

            ObjectMapper mapper = new ObjectMapper();

            // 将 List<Agent> 转换为 JSON 数组
            String jsonString = mapper.writeValueAsString(agents);
            JSONArray jsonArray = new JSONArray(jsonString); // 修改这里

            // 使用 Schema 进行验证
            // 这里需要对每个元素单独验证，因为 JSON Schema 通常针对单个对象
            for (int i = 0; i < jsonArray.length(); i++) {
                JSONObject jsonObject = jsonArray.getJSONObject(i);
                schema.validate(jsonObject);
            }
        } catch (ValidationException e) {
            // 处理和格式化验证异常
            List<String> allMessages = e.getAllMessages();
            errors.addAll(allMessages);
        } catch (JsonProcessingException e) {
            // 处理 JSON 处理异常
            e.printStackTrace();
        } catch (JSONException e) {
            // 处理 JSONException
            e.printStackTrace();
        } catch (Exception e) {
            // 处理其他可能的异常
            e.printStackTrace();
        }
        return errors;
    }


    /**
     * The entry point of application.
     *
     * @param args the input arguments
     */
    public static void main(String[] args) {
        // 创建Test对象并赋值
        File file = new  File("D:\\java\\01.software\\06.idea\\workspace\\lavic_service_V2.0\\lavic_core\\src\\main\\resources\\agentData.json");

//        Agent agent = new Agent();
//        DoeSchemaUtil testSchema = new DoeSchemaUtil();
//        List<Agent> allAgents = new ArrayList<Agent>();
//        allAgents.add(agent);
//        CheckAgent test = new CheckAgent();
//        test.setAgents(allAgents);
//        AgentRunningPattern agentRunningPattern = new AgentRunningPattern();
//        List<SchemaError> errors = testSchema .validateAgentPattern(agentRunningPattern);
    }

}
