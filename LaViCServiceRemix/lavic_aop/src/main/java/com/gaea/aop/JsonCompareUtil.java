package com.gaea.aop;

import com.fasterxml.jackson.core.JsonProcessingException;
import com.fasterxml.jackson.core.type.TypeReference;
import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;

import com.gaea.agent.pojo.Agent;
import com.gaea.annotation.LogFieldChanges;

import com.gaea.log.DetailRecord;
import com.gaea.log.OperateDetail;
import com.google.gson.Gson;
import lombok.extern.slf4j.Slf4j;
import org.springframework.stereotype.Component;

import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.*;
import java.lang.reflect.Field;

/**
 * JSON比较工具类，用于检测被忽略的字段，支持复杂嵌套对象
 */
@Slf4j
@Component
public class JsonCompareUtil {

    private final ObjectMapper objectMapper;

    public JsonCompareUtil(ObjectMapper objectMapper) {
        this.objectMapper = objectMapper;
    }

    /**
     * 比较原始JSON和反序列化后的对象，找出被忽略的字段
     */
    @LogFieldChanges
    public List<OperateDetail> findIgnoredFields(String originalJson, Object deserializedObject, String module, String idFieldName, String nameFieldName) {
        try {
            JsonNode originalNode = objectMapper.readTree(originalJson);
            JsonNode deserializedNode = objectMapper.valueToTree(deserializedObject);

            List<DetailRecord> changes = new ArrayList<>();
            // 判断是数组还是单个对象
            if (originalNode.isArray()) {
                changes.addAll(compareArrays(originalNode, deserializedNode, ""));
            } else {
                changes.addAll(compareObjects(originalNode, deserializedNode, 0, ""));
            }

            if (changes.isEmpty()) {
                return null;
            }

            List<OperateDetail> operateDetails = new ArrayList<>();

            // 处理单个对象或对象列表
            if (deserializedObject instanceof List) {
                List<?> list = (List<?>) deserializedObject;
                for (Object obj : list) {
                    OperateDetail operateDetail = createOperateDetail(obj, module, idFieldName, nameFieldName, changes);
                    if (operateDetail != null) {
                        operateDetails.add(operateDetail);
                    }
                }
            } else {
                OperateDetail operateDetail = createOperateDetail(deserializedObject, module, idFieldName, nameFieldName, changes);
                if (operateDetail != null) {
                    operateDetails.add(operateDetail);
                }
            }

            return operateDetails.isEmpty() ? null : operateDetails;

        } catch (JsonProcessingException e) {
            return null;
        }
    }

    /**
     * 创建操作详情对象
     */
    private OperateDetail createOperateDetail(Object obj, String module, String idFieldName, String nameFieldName, List<DetailRecord> changes) {
        OperateDetail operateDetail = new OperateDetail();
        operateDetail.setDetailModule(module);
        operateDetail.setDetailRecords(changes);

        // 设置对象ID和名称
        try {
            if (idFieldName != null) {
                Field idField = obj.getClass().getDeclaredField(idFieldName);
                idField.setAccessible(true);
                String id = (String) idField.get(obj);
                operateDetail.setDetailObjectId(id);
            }

            if (nameFieldName != null) {
                Field nameField = obj.getClass().getDeclaredField(nameFieldName);
                nameField.setAccessible(true);
                String objectName = (String) nameField.get(obj);
                operateDetail.setDetailObjectName(objectName);
            }
            return operateDetail;
        } catch (Exception e) {
            return null;
        }
    }

    /**
     * 比较数组
     */
    private List<DetailRecord> compareArrays(JsonNode originalArray, JsonNode deserializedArray, String parentPath) {
        List<DetailRecord> ignoredFields = new ArrayList<>();

        for (int i = 0; i < originalArray.size(); i++) {
            JsonNode originalElement = originalArray.get(i);
            String currentPath = parentPath + (parentPath.isEmpty() ? "" : ".") + "[" + i + "]";

            if (deserializedArray.size() <= i) {
                // 数组元素完全被忽略
                addIgnoredField(ignoredFields, currentPath, originalElement, "数组元素被忽略");
            } else {
                // 比较数组中的对象
                JsonNode deserializedElement = deserializedArray.get(i);
                if (originalElement.isObject()) {
                    ignoredFields.addAll(compareObjects(originalElement, deserializedElement, i, currentPath));
                } else if (originalElement.isArray()) {
                    ignoredFields.addAll(compareArrays(originalElement, deserializedElement, currentPath));
                }
            }
        }

        return ignoredFields;
    }

    /**
     * 比较对象
     */
    private List<DetailRecord> compareObjects(JsonNode originalNode, JsonNode deserializedNode, int index, String parentPath) {
        List<DetailRecord> ignoredFields = new ArrayList<>();

        Iterator<Map.Entry<String, JsonNode>> fields = originalNode.fields();
        while (fields.hasNext()) {
            Map.Entry<String, JsonNode> field = fields.next();
            String fieldName = field.getKey();
            JsonNode originalValue = field.getValue();
            String currentPath = parentPath + (parentPath.isEmpty() ? "" : ".") + fieldName;

            if (!deserializedNode.has(fieldName) || deserializedNode.get(fieldName).isNull()) {
                // 字段被忽略
                addIgnoredField(ignoredFields, currentPath, originalValue, "字段被忽略");
            } else {
                JsonNode deserializedValue = deserializedNode.get(fieldName);
                // 处理嵌套对象
                if (originalValue.isObject()) {
                    ignoredFields.addAll(compareObjects(originalValue, deserializedValue, index, currentPath));
                }
                // 处理嵌套数组
                else if (originalValue.isArray()) {
                    ignoredFields.addAll(compareArrays(originalValue, deserializedValue, currentPath));
                }
            }
        }

        return ignoredFields;
    }

    /**
     * 添加被忽略的字段信息
     */
    private void addIgnoredField(List<DetailRecord> changes, String path, JsonNode originalValue, String reason) {
        DetailRecord info = new DetailRecord();
        info.setRecordSig(UUID.randomUUID().toString());
        info.setRecordField(path);
        info.setRecordFieldI18N("无");
        info.setRecordFieldDesc(path);
        info.setBeforeData(originalValue.toString());
        info.setAfterData("无");
        info.setReason(reason);
        changes.add(info);
    }

    public static void main(String[] args) {
        ObjectMapper objectMapper = new ObjectMapper();
        JsonCompareUtil jsonCompareUtil = new JsonCompareUtil(objectMapper);

        try {
            // 1. 读取本地JSON文件
            String jsonFilePath = "C:\\Users\\LRR\\Downloads\\20250415145622_agent - 副本.json";
            String jsonContent = new String(Files.readAllBytes(Paths.get(jsonFilePath)));

            // 2. 反序列化JSON
//            List<Agent> agents = objectMapper.readValue(jsonContent, new TypeReference<List<Agent>>() {});
            Agent agents = objectMapper.readValue(jsonContent, Agent.class);

            // 3. 使用工具类查找被忽略的字段
            List<OperateDetail> ignoredFields = jsonCompareUtil.findIgnoredFields(jsonContent, agents, "Agent", "agentKey", "agentName");


        } catch (Exception e) {
            log.error("测试过程中发生错误", e);
        }
    }
}