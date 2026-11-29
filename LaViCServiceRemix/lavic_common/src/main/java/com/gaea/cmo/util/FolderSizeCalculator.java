package com.gaea.cmo.util;


import java.io.File;

public class FolderSizeCalculator {
    public static void main(String[] args) {
        // 指定要计算大小的文件夹路径
        String folderPath = "D:\\gaeactor\\Release_20250512_03\\OriginalData\\202505130833-sostep_228705788814966784"; // 替换为你的目标文件夹路径


        // 调用方法获取文件夹大小（单位为MB）
        double sizeInMB = getFolderSizeInMB(folderPath);

        // 输出结果
        System.out.println("文件夹大小为: " + sizeInMB + " MB");
    }

    public static double getFolderSizeInMB(String url) {
        File folder = new File(url);
        if (!folder.exists() || !folder.isDirectory()) {
            // 如果文件夹不存在或不是文件夹，返回0
            return 0.0;
        }

        // 递归计算文件夹大小（单位为字节）
        long sizeInBytes = getFolderSize(folder);

        // 将字节转换为MB（1MB = 1024 * 1024 字节）
        double sizeInMB = sizeInBytes / (1024.0 * 1024);
        String format = String.format("%.2f", sizeInMB);
        return format.equals("0.00") ? 0.0 : Double.parseDouble(format);
    }

    public static long getFolderSize(File folder) {
        long size = 0;

        // 遍历文件夹中的所有文件和子文件夹
        File[] files = folder.listFiles();
        if (files != null) {
            for (File file : files) {
                if (file.isFile()) {
                    // 如果是文件，累加文件大小
                    size += file.length();
                } else if (file.isDirectory()) {
                    // 如果是子文件夹，递归调用获取子文件夹的大小
                    size += getFolderSize(file);
                }
            }
        }
        return size;
    }
}