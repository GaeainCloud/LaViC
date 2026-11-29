package com.gaea.evalReport;

import com.gaea.common.ExportConfig;
import com.gaea.util.EvalMinioUtils;
import io.minio.MinioClient;
import org.taskflow.core.operator.IOperator;

import java.io.*;
import java.nio.file.Files;
import java.nio.file.Paths;

public class ExportTxt implements IOperator<ExportConfig, String> {
    @Override
    public String execute(ExportConfig config) throws Exception {
        System.out.println("-----------------------------开始导出TXT日志-----------------------------------");
        String endpoint = config.getEndpoint();
        Integer port = config.getPort();
        String bucketName = config.getBucketName();
        String secretKey = config.getSecretKey();
        String accessKey = config.getAccessKey();
        String filePath = config.getFilePath();

        File file = new File(filePath);

        File tempFile = File.createTempFile(file.getName(),".txt");


        // 读取原始.log文件内容
        String content = new String(Files.readAllBytes(Paths.get(file.getPath())));

        // 将内容写入临时.txt文件
        try (BufferedWriter writer = new BufferedWriter(new FileWriter(tempFile))) {
            writer.write(content);
        }

        EvalMinioUtils minioUtils = new EvalMinioUtils();
        MinioClient minioClient = minioUtils.getInstance(endpoint, port, accessKey, secretKey);
        minioUtils.uploadFile(minioClient, tempFile, bucketName, tempFile.getName());
        String url = minioUtils.getPreviewFileUrl(endpoint, port, bucketName, tempFile.getName());

        tempFile.deleteOnExit();

        System.out.println("TXT下载链接："+url);
        System.out.println("-----------------------------导出TXT日志结束-----------------------------------");

        // 返回TXT文件的URL
        return url;
    }

}