package com.gaea.evalReport;

import com.gaea.common.ExportConfig;
import com.gaea.util.EvalMinioUtils;
import com.itextpdf.kernel.pdf.PdfDocument;
import com.itextpdf.kernel.pdf.PdfWriter;
import com.itextpdf.layout.Document;
import com.itextpdf.layout.element.Paragraph;
import io.minio.MinioClient;
import org.taskflow.core.operator.IOperator;

import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;

public class ExportPdf implements IOperator<ExportConfig, String> {

    @Override
    public String execute(ExportConfig config) throws Exception {
        System.out.println("-----------------------------开始导出PDF日志-----------------------------------");
        String endpoint = config.getEndpoint();
        Integer port = config.getPort();
        String bucketName = config.getBucketName();
        String secretKey = config.getSecretKey();
        String accessKey = config.getAccessKey();
        String filePath = config.getFilePath();

        File file = new File(filePath);

        //获取没有后缀的文件名
        String fileName = file.getName().substring(0, file.getName().lastIndexOf("."));

        // 创建临时.pdf文件
        File tempPdfFile = File.createTempFile(fileName, ".pdf");

        // 读取原始.log文件内容
        String content = new String(Files.readAllBytes(Paths.get(file.getPath())), StandardCharsets.UTF_8);

        try (PdfWriter writer = new PdfWriter(tempPdfFile.getPath());
             PdfDocument pdf = new PdfDocument(writer);
             Document document = new Document(pdf)) {

            // 将内容添加到PDF文档中
            content.lines().forEach(line -> document.add(new Paragraph(line)));
        }

        EvalMinioUtils minioUtils = new EvalMinioUtils();
        MinioClient minioClient = minioUtils.getInstance(endpoint, port, accessKey, secretKey);
        minioUtils.uploadFile(minioClient, tempPdfFile, bucketName, tempPdfFile.getName());
        String url = minioUtils.getPreviewFileUrl(endpoint, port, bucketName, tempPdfFile.getName());
        System.out.println("PDF下载链接：" + url);

        // 删除临时文件
        tempPdfFile.delete();
        System.out.println("-----------------------------PDF日志导出结束-----------------------------------");

        // 返回PDF文件的URL
        return url;
    }
}