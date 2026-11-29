package com.gaea.cmo.util;

import java.util.ArrayList;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

public class FileNameConflictResolver {

    /**
     * 检查目标文件名是否冲突，并生成新的文件名（如果需要）
     *
     * @param fileName      原始文件名（可能包含扩展名和编号后缀）
     * @param existingNames 已存在的文件名列表（用于检查冲突）
     * @return 生成的新文件名（如果存在冲突，则添加新的编号后缀）
     */
    public static String generateUniqueFileName(String fileName, List<String> existingNames) {
        // 分离文件名和扩展名
        String baseName;
        String extension = "";
        int dotIndex = fileName.lastIndexOf('.');
        if (dotIndex > 0) {
            baseName = fileName.substring(0, dotIndex);
            extension = fileName.substring(dotIndex);
        } else {
            baseName = fileName;
        }

        // 提取基础文件名和最后一个编号（如果存在）
        String coreName;
        int lastNumber = 0;
        Pattern pattern = Pattern.compile("(.*)_副本\\((\\d+)\\)$");
        Matcher matcher = pattern.matcher(baseName);
        if (matcher.find()) {
            coreName = matcher.group(1); // 基础文件名（去掉所有编号后缀）
            lastNumber = Integer.parseInt(matcher.group(2)); // 最后一个编号
        } else {
            coreName = baseName;
            lastNumber = 0;
        }

        // 构造初始文件名
        String uniqueFileName = fileName;

        // 如果文件名存在冲突，添加新的编号后缀
        int suffix = lastNumber + 1;
        while (existingNames.contains(uniqueFileName)) {
            uniqueFileName = coreName + "_副本（" + suffix + "）" + extension;
            suffix++;
        }

        return uniqueFileName;
    }

    /**
     * 测试方法
     */
    public static void main(String[] args) {
        // 已存在的文件名列表
        List<String> existingNames = new ArrayList<>();
        existingNames.add("data");
        existingNames.add("data_副本（1）");
        existingNames.add("data_副本（2）");
        existingNames.add("data_副本（1）_副本（1）");
        existingNames.add("data_副本（1）_副本（2）");
        existingNames.add("data_副本（1）_副本（2）_副本（1）");
        existingNames.add("data_副本（2）_副本（1）");

        // 测试文件名
        String fileName1 = "data";
        String fileName2 = "data_副本（1）";
        String fileName3 = "data_副本（1）_副本（2）";

        // 生成新的文件名
        String newFileName1 = generateUniqueFileName(fileName1, existingNames);
        String newFileName2 = generateUniqueFileName(fileName2, existingNames);
        String newFileName3 = generateUniqueFileName(fileName3, existingNames);

        System.out.println(fileName1 + "'     " + newFileName1);
        System.out.println(fileName2 + "'     " + newFileName2);
        System.out.println(fileName3 + "'     " + newFileName3);
    }
}