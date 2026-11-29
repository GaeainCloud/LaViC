package com.gaea.util.model;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.cmo.util.ZipUtil;
import com.gaea.model.pojo.Model;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.http.HttpHeaders;
import org.springframework.http.MediaType;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Component;

import javax.annotation.PostConstruct;
import java.io.*;
import java.net.HttpURLConnection;
import java.net.URL;
import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.List;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

/**
 * The type Download and pak.
 */
@Component
public class DownloadAndPak {

    @Value("${model.zipPath}")
    private String directory;

    /**
     * Init.
     */
    @PostConstruct
    public void init() {
        // 在初始化方法中使用 directory 属性
        System.out.println("Directory: " + directory);
    }

    /**
     * 压缩文件
     * sourceDir：要压缩的源目录的路径。
     * zipFile：压缩后的 Zip 文件的路径。
     *
     * @param sourceDir the source dir
     * @param zipFile   the zip file
     * @throws IOException the io exception
     */
    public static void zipDirectory(String sourceDir, String zipFile) throws IOException {
        FileOutputStream fos = new FileOutputStream(zipFile);
        ZipOutputStream zos = new ZipOutputStream(fos);
        zipDir(sourceDir, sourceDir, zos);
        zos.close();
    }


    /**
     * rootDir：源目录的根目录路径，用于计算相对路径。
     * dir2zip：当前要压缩的目录路径。
     * zos：ZipOutputStream 对象，用于将文件写入到 Zip 文件中。
     * 压缩文件
     * @param rootDir
     * @param dir2zip
     * @param zos
     * @throws IOException
     */
    private static void zipDir(String rootDir, String dir2zip, ZipOutputStream zos) throws IOException {
        File zipDir = new File(dir2zip);
        String[] dirList = zipDir.list();
        byte[] readBuffer = new byte[2156];
        int bytesIn;

        for (int i = 0; i < dirList.length; i++) {
            File f = new File(zipDir, dirList[i]);
            if (f.isDirectory()) {
                String filePath = f.getPath().substring(rootDir.length() + 1);
                ZipEntry anEntry = new ZipEntry(filePath + "/");
                zos.putNextEntry(anEntry);
                zipDir(rootDir, f.getPath(), zos);
                continue;
            }
            FileInputStream fis = new FileInputStream(f);
            String filePath = f.getPath().substring(rootDir.length() + 1);
            ZipEntry anEntry = new ZipEntry(filePath);
            zos.putNextEntry(anEntry);
            while ((bytesIn = fis.read(readBuffer)) != -1) {
                zos.write(readBuffer, 0, bytesIn);
            }
            fis.close();
        }
    }


    /**
     * 下载文件到指定目录
     *
     * @param date      the date
     * @param fileName  the file name
     * @param fileUrl   the file url
     * @throws IOException the io exception
     */
    public void Download(String date,  String fileName, String fileUrl) throws IOException {
        // 文件存储路径
        String fileDir = Paths.get(date, fileName).toString();

        System.out.println(fileDir);
        System.out.println(fileUrl);

        // 创建目录
        Path dirPath = Paths.get(date);
        Files.createDirectories(dirPath);

        // 请求路径
        String updatedUrl = fileName.replace(" ", "%20");

        fileUrl = fileUrl.replace(fileUrl.substring(fileUrl.lastIndexOf("/") + 1), updatedUrl);

        System.out.println(fileUrl);
        URL url = new URL(fileUrl);
        try (InputStream inputStream = url.openStream();
             FileOutputStream fileOutputStream = new FileOutputStream(fileDir)) {
            HttpURLConnection httpConnection = (HttpURLConnection) url.openConnection();
            int responseCode = httpConnection.getResponseCode();
            if (responseCode == HttpURLConnection.HTTP_OK) {
                byte[] buffer = new byte[1024];
                int bytesRead;
                long totalBytesRead = 0;
                // 读取数据并写入文件
                while ((bytesRead = inputStream.read(buffer)) != -1) {
                    totalBytesRead += bytesRead;
                    fileOutputStream.write(buffer, 0, bytesRead);
                }
                // 可以在这里记录文件大小或其他信息
            } else {
                System.out.println("Failed to download file: HTTP error code " + responseCode);
            }
            httpConnection.disconnect();
        } catch (IOException e) {
            // 处理或抛出异常
            e.printStackTrace();
        }
        // 解压文件（如果需要）
        // UnzipFile.UnzipFile(fileDir, directory);
    }

    /**
     * java对象转为json文件并存入指定路径
     *
     * @param minioObjectList the minio object list
     * @param date            the date
     */
    public void convertObjectToFile(List<Model> minioObjectList, String date) {

        // 创建一个ObjectMapper实例
        ObjectMapper objectMapper = new ObjectMapper();

        try {
            // 将Java对象转换为JSON字符串
            //String json = objectMapper.writeValueAsString(editorVo);
            // 将JSON字符串写入文件
            objectMapper.writeValue(new File(directory + date + "/" +  "model.json"), minioObjectList);
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    /**
     * 导出文件
     *
     * @param path the date
     * @return the response entity
     * @throws IOException the io exception
     */
    public ResponseEntity<byte[]> exportZip(String path,String name) throws IOException {
        String destination = path + ".zip";
        File destinationFile = new File(destination);
        Path destinationPath = Paths.get(destination);


        if(!destinationFile.exists()){

            // 如果文件不存在，可以返回合适的错误响应
            return ResponseEntity.status(502).body(null);
        }



        // 读取ZIP文件的二进制数据
        byte[] fileContent = Files.readAllBytes(destinationPath);

        HttpHeaders headers = new HttpHeaders();

        // 编码packageName
        String encodedPackageName = URLEncoder.encode(name, StandardCharsets.UTF_8.toString());

        headers.setContentDispositionFormData("attachment", encodedPackageName+".zip");
        headers.setContentType(MediaType.APPLICATION_OCTET_STREAM);
        List<String> expose = new ArrayList<String>();
        expose.add("Content-Disposition");
        headers.setAccessControlExposeHeaders(expose);

        return ResponseEntity.ok()
                .headers(headers)
                .body(fileContent);

    }


    /**
     * 打包文件
     *
     * @param date the date
     */
    public String zipFile(String date){
        String source = date;
        String destination =  date +  ".zip";
        System.out.println(source);
        System.out.println(destination);
        ZipUtil.zipFileOrFolder(source,destination);
        return destination;
    }


    /**
     * 删除文件夹
     *
     * @param folder the folder
     */
    public void deleteFolder(File folder) {
        // 判断文件夹是否存在
        if (folder.exists()) {
            // 获取文件夹下的所有文件和子文件夹
            File[] files = folder.listFiles();

            if (files != null) {
                // 遍历文件夹中的所有文件和子文件夹
                for (File file : files) {
                    // 如果是文件则直接删除
                    if (file.isFile()) {
                        file.delete();
                    } else { // 如果是文件夹则递归调用删除文件夹方法
                        deleteFolder(file);
                    }
                }
            }

            // 删除空文件夹
            folder.delete();
            System.out.println("文件夹删除成功！");
        } else {
            System.out.println("文件夹不存在！");
        }
    }

}
