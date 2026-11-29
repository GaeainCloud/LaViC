package com.gaea.evalReport;

import com.gaea.common.ExportConfig;
import com.gaea.util.EvalMinioUtils;
import io.minio.MinioClient;
import org.apache.poi.xwpf.usermodel.XWPFDocument;
import org.apache.poi.xwpf.usermodel.XWPFParagraph;
import org.taskflow.core.operator.IOperator;

import java.io.*;
import java.nio.file.Files;
import java.nio.file.Paths;

public class ExportWord implements IOperator<ExportConfig, String> {

    @Override
    public String execute(ExportConfig config) throws Exception {
        System.out.println("-----------------------------开始导出Word日志-----------------------------------");
        String endpoint = config.getEndpoint();
        Integer port = config.getPort();
        String bucketName = config.getBucketName();
        String secretKey = config.getSecretKey();
        String accessKey = config.getAccessKey();
        String filePath = config.getFilePath();

        File file = new File(filePath);
        String fileName = file.getName().substring(0, file.getName().lastIndexOf("."));

        // 创建临时.docx文件
        File tempDocxFile = File.createTempFile(fileName, ".docx");

        // 读取原始.log文件内容
        String content = new String(Files.readAllBytes(Paths.get(file.getPath())));

        // 创建Word文档
        try (XWPFDocument document = new XWPFDocument();
             BufferedWriter writer = new BufferedWriter(new FileWriter(tempDocxFile))) {
            for (String line : content.split("\n")) {
                XWPFParagraph paragraph = document.createParagraph();
                paragraph.createRun().setText(line);
            }

            // 将Word文档写入临时文件
            document.write(new FileOutputStream(tempDocxFile));
        } catch (IOException e) {
            throw new Exception("Failed to create Word document", e);
        }

        EvalMinioUtils minioUtils = new EvalMinioUtils();
        MinioClient minioClient = minioUtils.getInstance(endpoint, port, accessKey, secretKey);
        minioUtils.uploadFile(minioClient, tempDocxFile, bucketName, tempDocxFile.getName());
        String url = minioUtils.getPreviewFileUrl(endpoint, port, bucketName, tempDocxFile.getName());

        // 删除临时文件
        tempDocxFile.deleteOnExit();
        System.out.println("word日志下载链接："+url);
        System.out.println("-----------------------------导出Word日志结束-----------------------------------");

        // 返回DOCX文件的URL
        return url;
    }
}