package com.gaea.aop;

import com.gaea.agent.pojo.Agent;
import com.gaea.annotation.LogFieldChanges;
import com.gaea.log.DetailRecord;
import com.gaea.log.OperateDetail;
import com.google.gson.Gson;
import io.swagger.annotations.ApiModelProperty;
import org.springframework.stereotype.Component;

import java.lang.reflect.Field;
import java.util.*;

/**
 * 对象差异比较工具类
 */
@Component
public class ObjectDiffUtil {

    /**
     * 比较两个对象的字段变化
     *
     * @param originalObj   原始对象
     * @param modifiedObj   修改后的对象
     * @param module        操作模块
     * @param idFieldName   对象ID
     * @param nameFieldName 对象名称
     * @return 操作详情对象
     */
    @LogFieldChanges
    public List<OperateDetail> compareObjects(Object originalObj, Object modifiedObj, String module, String idFieldName, String nameFieldName) {
        List<DetailRecord> changes = new ArrayList<>();
        if (originalObj == null || modifiedObj == null) {
            System.out.println("原始对象或修改后的对象为空");
            return null;
        }

        try {
            Field[] fields = modifiedObj.getClass().getDeclaredFields();
            for (Field field : fields) {
                field.setAccessible(true);
                // 跳过静态和final字段
                if (java.lang.reflect.Modifier.isStatic(field.getModifiers()) ||
                        java.lang.reflect.Modifier.isFinal(field.getModifiers())) {
                    continue;
                }

                String fieldName = field.getName();
                Object originalValue = field.get(originalObj);
                Object modifiedValue = field.get(modifiedObj);

                if (!Objects.equals(originalValue, modifiedValue)) {
                    DetailRecord change = new DetailRecord();
                    change.setRecordSig(UUID.randomUUID().toString());
                    change.setRecordField(fieldName);
                    // 从ApiModelProperty注解获取字段描述
                    ApiModelProperty apiModelProperty = field.getAnnotation(ApiModelProperty.class);
                    if (apiModelProperty != null) {
                        change.setRecordFieldI18N(apiModelProperty.value());
                    } else {
                        change.setRecordFieldI18N(fieldName);
                    }

                    change.setRecordFieldDesc(fieldName);
                    change.setBeforeData(String.valueOf(originalValue));
                    change.setAfterData(String.valueOf(modifiedValue));
                    change.setReason("字段变更");
                    changes.add(change);
                }
            }
        } catch (Exception e) {
            e.printStackTrace();
        }

        if (changes.isEmpty()) {
            System.out.println("修改结果为空");
            return null;
        }


        OperateDetail operateDetail = new OperateDetail();
        try {
            if (idFieldName != null) {
                Field idField = originalObj.getClass().getDeclaredField(idFieldName);
                idField.setAccessible(true);
                String id = (String) idField.get(originalObj);
                operateDetail.setDetailObjectId(id);
            }

            if (nameFieldName != null) {
                Field nameField = modifiedObj.getClass().getDeclaredField(nameFieldName);
                nameField.setAccessible(true);
                String objectName = (String) nameField.get(originalObj);
                operateDetail.setDetailObjectName(objectName);
            }
        } catch (NoSuchFieldException e) {
            throw new RuntimeException(e);
        } catch (IllegalAccessException e) {
            throw new RuntimeException(e);
        }


        operateDetail.setDetailModule(module);
        operateDetail.setDetailRecords(changes);

        List<OperateDetail> operateDetails = new ArrayList<>();
        operateDetails.add(operateDetail);
        return operateDetails;
    }

    /**
     * 比较两个对象列表的差异
     *
     * @param originalList  原始对象列表
     * @param modifiedList  修改后的对象列表
     * @param idFieldName   ID字段名
     * @param module        操作模块
     * @param nameFieldName 名称字段名
     * @return 操作详情列表
     */
    @LogFieldChanges
    public <T> List<OperateDetail> compareObjectLists(List<T> originalList, List<T> modifiedList,
                                                      String idFieldName, String module, String nameFieldName) {
        List<OperateDetail> result = new ArrayList<>();

        // 将列表转换为Map，方便通过ID查找
        Map<String, T> originalMap = new HashMap<>();
        Map<String, T> modifiedMap = new HashMap<>();

        try {
            // 获取ID字段和名称字段
            Field idField = originalList.get(0).getClass().getDeclaredField(idFieldName);
            Field nameField = originalList.get(0).getClass().getDeclaredField(nameFieldName);
            idField.setAccessible(true);
            nameField.setAccessible(true);

            // 填充原始对象Map
            for (T obj : originalList) {
                String id = (String) idField.get(obj);
                originalMap.put(id, obj);
            }

            // 填充修改后对象Map
            for (T obj : modifiedList) {
                String id = (String) idField.get(obj);
                modifiedMap.put(id, obj);
            }

            // 比较每个对象的差异
            for (Map.Entry<String, T> entry : modifiedMap.entrySet()) {
                String id = entry.getKey();
                T modifiedObj = entry.getValue();
                T originalObj = originalMap.get(id);

                if (originalObj != null) {
                    String objectName = (String) nameField.get(modifiedObj);
                    List<OperateDetail> operateDetail = compareObjects(originalObj, modifiedObj, module, id, objectName);
                    if (operateDetail != null) {
                        result.addAll(operateDetail);
                    }
                }
            }

        } catch (Exception e) {
            e.printStackTrace();
        }

        return result;
    }

    @LogFieldChanges
    public <T> List<OperateDetail> compareObjectSets(Set<T> originalSet, Set<T> modifiedSet,
                                                     String module, String idFieldName, String nameFieldName) {
        System.out.println("compareObjectSets");
        List<OperateDetail> result = new ArrayList<>();


        // 将Set转换为Map，方便通过ID查找
        Map<String, T> originalMap = new HashMap<>();
        Map<String, T> modifiedMap = new HashMap<>();

        try {
            if (!originalSet.isEmpty()) {
                // 获取ID字段和名称字段
                T firstElement = originalSet.iterator().next();
                Field idField = firstElement.getClass().getDeclaredField(idFieldName);
                Field nameField = firstElement.getClass().getDeclaredField(nameFieldName);
                idField.setAccessible(true);
                nameField.setAccessible(true);

                // 填充原始对象Map
                for (T obj : originalSet) {
                    String id = (String) idField.get(obj);
                    originalMap.put(id, obj);
                }

                // 填充修改后对象Map
                for (T obj : modifiedSet) {
                    String id = (String) idField.get(obj);
                    modifiedMap.put(id, obj);
                }

                // 比较每个对象的差异
                for (Map.Entry<String, T> entry : modifiedMap.entrySet()) {
                    String id = entry.getKey();
                    T modifiedObj = entry.getValue();
                    T originalObj = originalMap.get(id);

                    if (originalObj != null) {
                        // 对象存在，比较字段变化
                        List<DetailRecord> changes = new ArrayList<>();
                        Field[] fields = modifiedObj.getClass().getDeclaredFields();

                        for (Field field : fields) {
                            field.setAccessible(true);
                            // 跳过静态和final字段
                            if (java.lang.reflect.Modifier.isStatic(field.getModifiers()) ||
                                    java.lang.reflect.Modifier.isFinal(field.getModifiers())) {
                                continue;
                            }

                            String fieldName = field.getName();
                            Object originalValue = field.get(originalObj);
                            Object modifiedValue = field.get(modifiedObj);

                            if (!Objects.equals(originalValue, modifiedValue)) {
                                DetailRecord change = new DetailRecord();
                                change.setRecordField(fieldName);
                                // 从ApiModelProperty注解获取字段描述
                                ApiModelProperty apiModelProperty = field.getAnnotation(ApiModelProperty.class);
                                if (apiModelProperty != null) {
                                    change.setRecordFieldI18N(apiModelProperty.value());
                                } else {
                                    change.setRecordFieldI18N(fieldName);
                                }
                                change.setBeforeData(String.valueOf(originalValue));
                                change.setAfterData(String.valueOf(modifiedValue));
                                change.setReason("字段变更");
                                changes.add(change);
                            }
                        }

                        if (!changes.isEmpty()) {
                            OperateDetail operateDetail = new OperateDetail();
                            operateDetail.setDetailModule(module);
                            operateDetail.setDetailObjectId(id);

                            if (nameFieldName != null) {
                                String objectName = (String) nameField.get(modifiedObj);
                                operateDetail.setDetailObjectName(objectName);
                            }

                            operateDetail.setDetailRecords(changes);
                            result.add(operateDetail);
                        }
                    } else {
                        // 对象是新增的
                        OperateDetail operateDetail = new OperateDetail();
                        operateDetail.setDetailModule(module);
                        operateDetail.setDetailObjectId(id);

                        if (nameFieldName != null) {
                            String objectName = (String) nameField.get(modifiedObj);
                            operateDetail.setDetailObjectName(objectName);
                        }

                        DetailRecord change = new DetailRecord();
                        change.setRecordSig(UUID.randomUUID().toString());
                        change.setRecordField("status");
                        change.setRecordFieldDesc("状态");
                        change.setBeforeData("不存在");
                        change.setAfterData("新增");
                        change.setReason("新增对象");

                        List<DetailRecord> changes = new ArrayList<>();
                        changes.add(change);
                        operateDetail.setDetailRecords(changes);
                        result.add(operateDetail);
                    }
                }

                // 检查删除的对象
                for (Map.Entry<String, T> entry : originalMap.entrySet()) {
                    String id = entry.getKey();
                    if (!modifiedMap.containsKey(id)) {
                        // 对象被删除
                        OperateDetail operateDetail = new OperateDetail();
                        operateDetail.setDetailModule(module);
                        operateDetail.setDetailObjectId(id);

                        if (nameFieldName != null) {
                            String objectName = (String) nameField.get(entry.getValue());
                            operateDetail.setDetailObjectName(objectName);
                        }

                        DetailRecord change = new DetailRecord();
                        change.setRecordSig(UUID.randomUUID().toString());
                        change.setRecordField("status");
                        change.setRecordFieldDesc("状态");
                        change.setBeforeData("存在");
                        change.setAfterData("删除");
                        change.setReason("删除对象");

                        List<DetailRecord> changes = new ArrayList<>();
                        changes.add(change);
                        operateDetail.setDetailRecords(changes);
                        result.add(operateDetail);
                    }
                }
            } else {
                System.out.println("原始数据为空");
            }
        } catch (Exception e) {
            e.printStackTrace();
        }

        System.out.println(new Gson().toJson(result));
        return result;
    }
}


