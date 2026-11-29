package com.gaea.util;


import com.google.gson.Gson;
import org.javers.core.Javers;
import org.javers.core.diff.Diff;
import org.javers.core.diff.ListCompareAlgorithm;
import org.javers.core.diff.changetype.ValueChange;
import org.javers.core.metamodel.object.CdoSnapshot;
import org.javers.repository.jql.QueryBuilder;
import org.javers.shadow.Shadow;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.context.annotation.AnnotationConfigApplicationContext;
import org.springframework.stereotype.Component;

import java.lang.reflect.Field;
import java.lang.reflect.ParameterizedType;
import java.lang.reflect.Type;
import java.util.*;
import java.util.stream.Collectors;

/**
 * JaVers 工具类
 * 提供常用的审计和版本管理功能
 */
@Component
public class JaversUtil {

    @Autowired
    private Javers javers;

    /**
     * 存储数据快照
     *
     * @param author  操作者
     * @param version 数据版本
     * @param data    要存储的数据
     */
    public void storeSnapshot(String author, String version, Object data) {
        if (javers == null) {
            throw new IllegalStateException("Javers instance is not initialized");
        }
        if (data == null) {
            throw new IllegalArgumentException("Data cannot be null");
        }
        Map<String, String> versionInfo = new HashMap<>();
        versionInfo.put("version", version);
        javers.commit(author, data, versionInfo);
    }

} 