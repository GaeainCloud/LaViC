package com.gaea.util;

import io.minio.MinioClient;
import io.minio.PutObjectArgs;
import lombok.SneakyThrows;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;

import java.io.File;
import java.io.FileInputStream;
import java.io.InputStream;

/**
 * Minio工具类
 */
public class EvalMinioUtils {

    //日志
    private static final Logger logger = LoggerFactory.getLogger(EvalMinioUtils.class);

    // 创建一个Object作为锁对象
    private static final Object lock = new Object();



    /**
     * 初始化minioClient
     *
     * @return instance instance
     */
    public MinioClient getInstance(String endpoint, Integer port, String accessKey, String secretKey) {
        MinioClient minioClient = MinioClient.builder().endpoint(endpoint, port, false).credentials(accessKey, secretKey).build();

        return minioClient;
    }


    /**
     * 上传文件
     *
     * @param file     文件对象
     * @param bucketName 桶名称
     * @param fileName 文件名
     * @throws Exception 如果发生错误
     */
    public void uploadFile(MinioClient minioClient,File file, String bucketName, String fileName) throws Exception {
        try (InputStream inputStream = new FileInputStream(file)) {
            // Determine file size
            long fileSize = file.length();

            // Get file content type (if needed)
            String contentType = "application/octet-stream"; // Default content type

            // Prepare PutObjectArgs
            PutObjectArgs putObjectArgs = PutObjectArgs.builder()
                    .bucket(bucketName)
                    .object(fileName)
                    .stream(inputStream, fileSize, -1)
                    .contentType(contentType)
                    .build();

            // Upload the file to MinIO
            minioClient.putObject(putObjectArgs);
        } catch (Exception e) {
            e.printStackTrace();
            throw new RuntimeException("上传文件失败", e);
        }
    }


    /**
     * 获取minio文件的下载或者预览地址
     * 取决于调用本方法的方法中的PutObjectOptions对象有没有设置contentType
     *
     * @param fileName : 文件名
     * @return the preview file url
     */
    @SneakyThrows(Exception.class)
    public String getPreviewFileUrl(String endpoint, Integer port, String bucketName, String fileName) {
//        return minioClient.presignedGetObject(bucketName, fileName);
        return "http://" + endpoint + ":" + port + "/" + bucketName + "/" + fileName;
    }
}










