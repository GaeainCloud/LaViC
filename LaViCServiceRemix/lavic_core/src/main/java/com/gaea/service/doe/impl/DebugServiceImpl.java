package com.gaea.service.doe.impl;

import com.gaea.cmo.util.GaeactorUtil;
import com.gaea.debugger.dto.DebugDir;
import com.gaea.debugger.pojo.*;
import com.gaea.doe.pojo.ContainerPort;
import com.gaea.doe.pojo.DoeInstanceConnect;
import com.gaea.service.doe.DebugService;
import com.gaea.service.doe.DoeInstanceConnectService;
import io.kubernetes.client.openapi.models.V1ContainerPort;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Service;

import javax.persistence.Column;
import java.lang.reflect.Field;
import java.sql.*;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/**
 * DebugServiceImpl
 * <p>
 *
 * @author LRR
 * @since 2025/3/7
 */
@Service
public class DebugServiceImpl implements DebugService {
    @Autowired
    private GaeactorUtil gaeactorUtil;
    @Autowired
    private DoeInstanceConnectService connectService;

    // 表名与类的映射关系
    private static final Map<String, Class<?>> TABLE_CLASS_MAP = new HashMap<>();

    static {
        // 初始化映射表
        TABLE_CLASS_MAP.put("ooda", OodaDebug.class);
        TABLE_CLASS_MAP.put("actionexec", ActionDebug.class);
        TABLE_CLASS_MAP.put("userdef", VariableDebug.class);
        TABLE_CLASS_MAP.put("agentpos", AgentInstPos.class);
        TABLE_CLASS_MAP.put("intervalvar", IntervalVar.class);
    }

    /**
     * 根据数据库字段名查找对应的Java字段
     * @param clazz 目标Java类
     * @param columnName 数据库字段名
     * @return 对应的Java字段
     * @throws NoSuchFieldException 如果未找到字段
     */
    private <T> Field getJavaFieldByColumnName(Class<T> clazz, String columnName) throws NoSuchFieldException {
        for (Field field : clazz.getDeclaredFields()) {
            Column column = field.getAnnotation(Column.class); // 检查字段是否有@Column注解
            if (column != null && column.name().equalsIgnoreCase(columnName)) {
                return field; // 返回匹配的字段
            }
        }
        throw new NoSuchFieldException("Field not found for column: " + columnName);
    }


    /**
     * 链接sqlite,并且获取指定表的数据
     * @param path
     * @param dbName
     * @return
     * @param <T>
     */
    public <T> List<T> connect(String path, String dbName) {
        List<T> resultList = new ArrayList<>();
        Class<T> clazz = (Class<T>) TABLE_CLASS_MAP.get(dbName);

        try (
                Connection conn = DriverManager.getConnection("jdbc:sqlite:" + path);
                PreparedStatement pstmt = conn.prepareStatement("SELECT * FROM " + dbName);
                ResultSet rs = pstmt.executeQuery()
        ) {
            while (rs.next()) {
                // 使用反射创建对象
                T obj = clazz.getDeclaredConstructor().newInstance();

                ResultSetMetaData metaData = rs.getMetaData();
                int columnCount = metaData.getColumnCount();

                for (int i = 1; i <= columnCount; i++) {
                    String columnName = metaData.getColumnName(i); // 数据库字段名
                    Object columnValue = rs.getObject(i); // 字段值

                    try {
                        // 根据注解查找对应的Java字段
                        Field field = getJavaFieldByColumnName(clazz, columnName);
                        if (field != null) {
                            field.setAccessible(true);
                            field.set(obj, columnValue); // 为字段赋值
                        }
                    } catch (NoSuchFieldException e) {
                        System.err.println("Field not found for column: " + columnName);
                    }
                }

                resultList.add(obj);
            }
        } catch (Exception e) {
            e.printStackTrace();
        }


        return resultList;
    }


    /**
     * 获取调试数据
     * @param simulationSig
     * @param dbName
     * @return
     */
    @Override
    public List<Object> getDebugData(String simulationSig,String doeInstSig, String dbName) {
        List<DoeInstanceConnect> connects = connectService.getConnectBySim(simulationSig,doeInstSig);
        //想定未运行
        if (connects == null) {
            return null;
        }

        String url = "";
        for (DoeInstanceConnect connect : connects) {
            List<ContainerPort> ports = connect.getPorts();
            for (ContainerPort port : ports) {
                if (port.getName().equals("gaeactor_hub_manager_http_port")) {
                    url = "http://" + port.getPrivateIP() + ":" + port.getHostPort();
                    break;
                }
            }
        }

        DebugDir logDir = gaeactorUtil.getLogDir(url);
        String rootdir = logDir.getRootdir() +"/debugdata" + "/gaeactor_data.db";
        System.out.println(rootdir);
        List<Object> connectResult = connect(rootdir, dbName);
        return connectResult;
    }
}
