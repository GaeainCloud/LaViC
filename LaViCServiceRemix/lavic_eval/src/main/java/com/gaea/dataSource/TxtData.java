package com.gaea.dataSource;

import org.taskflow.core.operator.IOperator;

import java.io.BufferedReader;
import java.io.FileReader;
import java.io.IOException;
import java.util.ArrayList;
import java.util.List;

public class TxtData implements IOperator<String, String> {

    @Override
    public String execute(String filePath) throws Exception {
        System.out.println("--------------------开始读取TXT文件--------------------------");
        List<String> lines = new ArrayList<>();

        // 使用 BufferedReader 和 FileReader 读取文件
        try (BufferedReader reader = new BufferedReader(new FileReader(filePath))) {
            String line;
            while ((line = reader.readLine()) != null) {
                lines.add(line);
            }
            System.out.println(lines.toString());
            System.out.println("--------------------TXT文件读取成功--------------------------");
        } catch (IOException e) {
            // 处理异常
            System.out.println("--------------------TXT文件读取失败--------------------------");
            e.printStackTrace();
            throw new Exception("Failed to read file", e);
        }

        return lines.toString();
    }
}