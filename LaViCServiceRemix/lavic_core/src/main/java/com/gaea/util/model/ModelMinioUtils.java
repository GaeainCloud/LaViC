package com.gaea.util.model;

import cn.hutool.core.date.DateUtil;
import com.gaea.model.dto.Progress;
import com.gaea.model.dto.ProgressInputStream;
import com.gaea.model.pojo.ModelUrl;
import io.minio.*;
import io.minio.errors.*;
import io.minio.messages.Bucket;
import io.minio.messages.Item;
import lombok.Data;
import lombok.SneakyThrows;
import lombok.extern.slf4j.Slf4j;
import org.apache.commons.io.IOUtils;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.context.annotation.Bean;
import org.springframework.stereotype.Component;
import org.springframework.web.multipart.MultipartFile;

import javax.servlet.http.HttpServletResponse;
import java.io.*;
import java.net.URLEncoder;

import io.minio.http.Method;

import java.security.InvalidKeyException;
import java.security.NoSuchAlgorithmException;
import java.util.*;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.function.Consumer;
import java.net.URLConnection;

/**
 * Minio工具类
 */
@Slf4j
@Component
@Data
public class ModelMinioUtils {
    @Value("${minio.endpoint}")
    private String endpoint;

    @Value("${minio.publicEndpoint}")
    private String publicEndpoint;

    @Value("${minio.port}")
    private Integer port;
    @Value("${minio.accessKey}")
    private String accessKey;
    @Value("${minio.secretKey}")
    private String secretKey;
    @Value("${minio.bucketName}")
    private String bucketName;
    @Value("${minio.logPath}")
    private String logPath;

    @Value("${minio.campUrl}")
    private String campUrl;

    @Autowired
    private MinioAssetUrlResolver assetUrlResolver;


    /**
     * The constant minioClient.
     */
    public static MinioClient minioClient;
    private ExecutorService executorService;
    //日志
    private static final Logger logger = LoggerFactory.getLogger(ModelMinioUtils.class);

    // 创建一个Object作为锁对象
    private static final Object lock = new Object();

    /**
     * Instantiates a new Minio utils.
     */
    public ModelMinioUtils() {
        this.executorService = Executors.newFixedThreadPool(5); // 可根据需要调整线程池大小
    }

    /**
     * 初始化minioClient
     *
     * @return instance instance
     */
    @Bean
    public MinioClient getInstance() {
        if (minioClient == null) {
            minioClient = MinioClient.builder()
                    .endpoint(endpoint, port, false)
                    .credentials(accessKey, secretKey)
                    .build();
        }
        return minioClient;
    }

    /**
     * 判断bucket是否存在
     *
     * @param bucketName the bucket name
     * @return the boolean
     */
    @SneakyThrows
    public boolean bucketExists(String bucketName) {
        return minioClient.bucketExists(BucketExistsArgs.builder().bucket(bucketName).build());
    }

    /**
     * 创建bucket
     *
     * @param bucketName the bucket name
     */
    @SneakyThrows(Exception.class)
    public void createBucket(String bucketName) {
        // 检查桶是否存在
        try {
            boolean isExist = minioClient.bucketExists(BucketExistsArgs.builder().bucket(bucketName).build());
            if (!isExist) {
                // 创建桶
                minioClient.makeBucket(MakeBucketArgs.builder().bucket(bucketName).build());
            }

            // 设置桶策略为 public
            String policyJson = "{"
                    + "\"Version\":\"2012-10-17\","
                    + "\"Statement\":["
                    + "    {"
                    + "        \"Effect\":\"Allow\","
                    + "        \"Principal\":\"*\","
                    + "        \"Action\":["
                    + "            \"s3:GetObject\","
                    + "            \"s3:PutObject\","
                    + "            \"s3:DeleteObject\""
                    + "        ],"
                    + "        \"Resource\":\"arn:aws:s3:::" + bucketName + "/*\""
                    + "    }"
                    + "]"
                    + "}";

            minioClient.setBucketPolicy(SetBucketPolicyArgs.builder()
                    .bucket(bucketName)
                    .config(policyJson)
                    .build());

            System.out.println("Bucket " + bucketName + " created and set to public");
        } catch (ErrorResponseException e) {
            System.err.println("minio 创建桶与设置桶权限失败！Exception occurred: " + e.getMessage());
            e.printStackTrace();
        } catch (Exception e) {
            System.err.println("minio 创建桶与设置桶权限失败！Exception occurred: " + e.getMessage());
            e.printStackTrace();
        }
    }


    /**
     * 获取全部bucket
     *
     * @return the all buckets
     */
    @SneakyThrows(Exception.class)
    public List<Bucket> getAllBuckets() {
        return minioClient.listBuckets();
    }

    /**
     * 文件上传
     *
     * @param fileName   :   文件名
     * @param filePath   :   文件路径
     */
    @SneakyThrows(Exception.class)
    public String upload(String fileName, String filePath) {
        try (InputStream inputStream = new FileInputStream(filePath)) {
            long fileSize = new File(filePath).length();
            String contentType = URLConnection.guessContentTypeFromName(fileName);
            if (contentType == null) {
                contentType = "application/octet-stream"; // 默认类型
            }

            PutObjectArgs putObjectArgs = PutObjectArgs.builder()
                    .bucket(bucketName)
                    .object(fileName)
                    .stream(inputStream, fileSize, -1)
                    .contentType(contentType)
                    .build();

            minioClient.putObject(putObjectArgs);
        }
        // ?response-content-disposition=inline
        String previewFileUrl = getPreviewFileUrl(fileName);

        return previewFileUrl + "?response-content-disposition=inline";
    }

    /**
     * 上传文件
     * 返回可以直接预览文件的URL
     *
     * @param file     the file
     * @param fileName the file name
     * @return the string
     */
    @SneakyThrows(Exception.class)
    public String uploadFile(MultipartFile file, String fileName) {
        try (InputStream inputStream = file.getInputStream()) {
            long fileSize = file.getSize();
            String contentType = file.getContentType();

            PutObjectArgs putObjectArgs = PutObjectArgs.builder()
                    .bucket(bucketName)
                    .object(fileName)
                    .stream(inputStream, fileSize, -1)
                    .contentType(contentType)
                    .build();

            minioClient.putObject(putObjectArgs);

            return getPreviewFileUrl(fileName);
        } catch (Exception e) {
            e.printStackTrace();
            return "";
        }
    }

    /**
     * Upload file string.
     *
     * @param file     the file
     * @param fileName the file name
     * @return the string
     */
    @SneakyThrows(Exception.class)
    public String uploadFile(File file, String fileName) throws Exception {
        InputStream inputStream = new FileInputStream(file);
        long fileSize = file.length();
        String contentType = URLConnection.guessContentTypeFromName(fileName);
        if (contentType == null) {
            contentType = "application/octet-stream"; // 默认类型
        }

        PutObjectArgs putObjectArgs = PutObjectArgs.builder()
                .bucket(bucketName)
                .object(fileName)
                .stream(inputStream, fileSize, -1)
                .contentType(contentType)
                .build();

        minioClient.putObject(putObjectArgs);

        return getPreviewFileUrl(fileName);

    }

    /**
     * 文件上传
     * 返回下载文件url地址 和下面upload方法仅传参不同
     * bucketName 也可以直接从ParamConfig对象中获取
     *
     * @param fileName the file name
     * @param stream   the stream
     * @return the string
     */
    @SneakyThrows(Exception.class)
    public String upload(String fileName, InputStream stream) {
        try {
            long fileSize = stream.available(); // 注意：available() 不总是返回文件的实际大小
            String contentType = URLConnection.guessContentTypeFromName(fileName);
            if (contentType == null) {
                contentType = "application/octet-stream"; // 默认类型
            }

            PutObjectArgs putObjectArgs = PutObjectArgs.builder()
                    .bucket(bucketName)
                    .object(fileName)
                    .stream(stream, fileSize, -1)
                    .contentType(contentType)
                    .build();

            minioClient.putObject(putObjectArgs);

            return getPreviewFileUrl(fileName);
        } catch (Exception e) {
            e.printStackTrace();
            return "";
        }
    }

    /**
     * 文件上传
     * 返回下载文件url地址  和上面upload方法仅传参不同
     *
     * @param file        the file
     * @param minioObject the minio object
     * @return the string
     */
    @SneakyThrows(Exception.class)
    public String upload(MultipartFile file, ModelUrl minioObject) {
        try (InputStream is = file.getInputStream()) {
            long fileSize = file.getSize();
            String contentType = file.getContentType();

            PutObjectArgs putObjectArgs = PutObjectArgs.builder()
                    .bucket(bucketName)
                    .object(minioObject.getOssSig())
                    .stream(is, fileSize, -1)
                    .contentType(contentType)
                    .build();

            minioClient.putObject(putObjectArgs);

            return getPreviewFileUrl(minioObject.getOssSig());
        } catch (Exception e) {
            e.printStackTrace();
        }
        return null;
    }

    /**
     * 删除文件
     *
     * @param bucketName : 桶名
     * @param fileName   :   文件名
     */
    @SneakyThrows(Exception.class)
    public void deleteFile(String bucketName, String fileName) {
        try {
            minioClient.removeObject(RemoveObjectArgs.builder()
                    .bucket(bucketName)
                    .object(fileName)
                    .build());
        } catch (Exception e) {
            System.out.println("删除失败");
            ;
        }
    }

    @SneakyThrows(Exception.class)
    public void download(String fileName, HttpServletResponse response) {
        // 获取对象的元数据
        StatObjectResponse statObjectResponse = minioClient.statObject(
                StatObjectArgs.builder()
                        .bucket(bucketName)
                        .object(fileName)
                        .build()
        );

        response.setContentType(statObjectResponse.contentType());
        response.setCharacterEncoding("UTF-8");
        response.setHeader("Content-Disposition", "attachment;filename=" + URLEncoder.encode(fileName, "UTF-8"));

        InputStream is = minioClient.getObject(
                GetObjectArgs.builder()
                        .bucket(bucketName)
                        .object(fileName)
                        .build()
        );

        IOUtils.copy(is, response.getOutputStream());
        is.close();
    }

    /**
     * 获取minio文件的下载或者预览地址
     * 取决于调用本方法的方法中的PutObjectOptions对象有没有设置contentType
     *
     * @param fileName : 文件名
     * @return the preview file url
     */
    @SneakyThrows(Exception.class)
    public String getPreviewFileUrl(String fileName) {
        return assetUrlResolver.buildPublicUrl(bucketName, fileName);
    }

    /**
     * 获取minio文件的下载或者预览地址
     * 取决于调用本方法的方法中的PutObjectOptions对象有没有设置contentType
     *
     * @param modelUrl :
     * @return the model url
     */
    @SneakyThrows(Exception.class)
    public ModelUrl getModelUrl(ModelUrl modelUrl) {
        modelUrl.setBucket(bucketName);
        modelUrl.setUrl(assetUrlResolver.buildPublicUrl(bucketName, modelUrl.getOssSig()));
        return modelUrl;
    }


    /**
     * 获取所有的分片上传
     *
     * @param file        the file
     * @param minioObject the minio object
     * @return the upload progress
     */
    public String getUploadProgress(File file, String fileName, long size, ModelUrl minioObject) {
        InputStream is = null;
        try (FileOutputStream fos = new FileOutputStream(logPath + fileName + ".log");
             PrintStream ps = new PrintStream(fos)) {
            is = new FileInputStream(file);

            // 创建PutObjectArgs
            PutObjectArgs putObjectArgs = PutObjectArgs.builder()
                    .bucket(bucketName)
                    .object(fileName)
                    .stream(is, size, -1)
                    .contentType("application/octet-stream")
                    .build();

            // 创建一个Consumer<Double>作为进度监听器，将进度信息输出到文件
            Consumer<Double> listener = progress -> {
                synchronized (lock) {
                    Progress.progresses.put(fileName, progress);
                    ps.println("Upload progress: " + progress);
                }
            };

            // 创建一个ProgressInputStream
            ProgressInputStream progressInputStream = new ProgressInputStream(is, size, listener);

            // 使用putObject方法上传文件
            minioClient.putObject(putObjectArgs);

            System.out.println("Upload completed for task: " + logPath + fileName + ".log");
        } catch (Exception e) {
            e.printStackTrace();
        } finally {
            // 由于使用了try-with-resources，is将在这里自动关闭
            if (is != null) {
                try {
                    is.close();
                } catch (IOException e) {
                    throw new RuntimeException(e);
                }
            }
        }
        return null;
    }


    public String getPreviewPresignedUrl(String fileName) throws Exception {
        String contentType = URLConnection.guessContentTypeFromName(fileName);
        if (contentType == null) {
            contentType = "application/octet-stream";
        }
        Map<String, String> reqParams = new HashMap<>();
        reqParams.put("response-content-disposition", "inline");
        reqParams.put("response-content-type", contentType);

        return minioClient.getPresignedObjectUrl(
                GetPresignedObjectUrlArgs.builder()
                        .method(Method.GET)
                        .bucket(bucketName)
                        .object(fileName)
                        .expiry(11)
                        .extraQueryParams(reqParams)
                        .build()
        );
    }

    /**
     * 将指定路径下的文件上传到MinIO，并返回文件在MinIO中的链接
     *
     * @param filePath 要上传的文件在本地的路径
     * @param bucketName MinIO存储桶名称
     * @return 文件在MinIO中的链接，如果上传失败则返回null
     */
    public String uploadFileToMinIOAndGetLink(String filePath, String bucketName) {
        {
            try {
                // 生成 UUID 作为文件名
                String fileName = java.util.UUID.randomUUID().toString() + getFileExtension(filePath);

                // 上传文件
                File file = new File(filePath);
                try (FileInputStream fileInputStream = new FileInputStream(file)) {
                    minioClient.putObject(
                            PutObjectArgs.builder()
                                    .bucket(bucketName)
                                    .object(fileName)
                                    .stream(fileInputStream, file.length(), -1)
                                    .contentType("application/octet-stream") // 设置文件类型
                                    .build()
                    );
                }

                // 返回文件在 MinIO 中的链接
                return minioClient.getPresignedObjectUrl(
                        io.minio.GetPresignedObjectUrlArgs.builder()
                                .bucket(bucketName)
                                .object(fileName)
                                .expiry(604800) // 设置链接有效期（秒），默认为 7 天
                                .build()
                );

            } catch (MinioException | NoSuchAlgorithmException | InvalidKeyException | IOException e) {
                e.printStackTrace();
            }
            return null;
        }
    }

    private String getFileExtension(String filePath) {
        int lastIndex = filePath.lastIndexOf('.');
        if (lastIndex > 0 && lastIndex < filePath.length() - 1) {
            return filePath.substring(lastIndex);
        }
        return "";
    }



}
