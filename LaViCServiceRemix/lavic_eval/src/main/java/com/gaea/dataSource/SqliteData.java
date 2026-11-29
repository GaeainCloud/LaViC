package com.gaea.dataSource;

import com.gaea.common.nx2Matrix;
import org.taskflow.core.operator.IOperator;

import java.sql.Connection;
import java.sql.DriverManager;
import java.sql.PreparedStatement;
import java.sql.ResultSet;
import java.util.ArrayList;
import java.util.List;

public class SqliteData implements IOperator<String, nx2Matrix> {

    private String db;

    public SqliteData(String db) {
        this.db = db;
    }

    @Override
    public nx2Matrix execute(String path) throws Exception {
        System.out.println("--------------------开始连接sqlite数据库--------------------------");
        // 连接数据库
        try (Connection conn = DriverManager.getConnection("jdbc:sqlite:" + path);
             PreparedStatement pstmt = conn.prepareStatement("SELECT * FROM " +db)) {

            // 执行查询
            ResultSet rs = pstmt.executeQuery();

            // 处理结果集
            List<Double> xList = new ArrayList<>();
            List<Double> yList = new ArrayList<>();

            while (rs.next()) {
                // 假设查询结果的第一列是x值，第二列是y值，且都是double类型
                xList.add(rs.getDouble(1)); // 第一列作为x值
                yList.add(rs.getDouble(2)); // 第二列作为y值
            }

            // 将List转换为数组
            double[] x = new double[xList.size()];
            double[] y = new double[yList.size()];
            for (int i = 0; i < xList.size(); i++) {
                x[i] = xList.get(i);
                y[i] = yList.get(i);
            }

            // 创建nx2Matrix对象
            nx2Matrix  result= new nx2Matrix(x, y);
            System.out.println("X values: " + java.util.Arrays.toString(result.x));
            System.out.println("Y values: " + java.util.Arrays.toString(result.y));

            System.out.println("--------------------从数据库中提取数据成功--------------------------");
            return result;
        } catch (Exception e) {
            // 异常处理
            System.out.println("--------------------从数据库中提取数据失败--------------------------");
            e.printStackTrace();
            throw e;
        }
    }
}