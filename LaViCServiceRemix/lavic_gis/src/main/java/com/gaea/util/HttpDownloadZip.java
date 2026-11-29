package com.gaea.util;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;

/**
 * 发送http请求下载高程数据文件
 */
public class HttpDownloadZip {

    /**
     * 下载指定高程数据文件到指定目录
     * @param fileName
     * @throws IOException
     */
    public static void DownloadZip(String fileName,String directory) throws IOException {
        //文件储存路径
        String fileDir=directory+"/"+fileName+".zip";
        //请求路径
        String urlString = "http://viewfinderpanoramas.org/dem3/"+fileName+".zip";
        URL url = new URL(urlString);
        HttpURLConnection httpConnection = (HttpURLConnection) url.openConnection();
        int responseCode = httpConnection.getResponseCode();
        if (responseCode == HttpURLConnection.HTTP_OK) {
            InputStream inputStream = httpConnection.getInputStream();
            File outputFile = new File(fileDir);
            File dir = new File(directory);
            if (!dir.exists()) {
                // 创建目录
                dir.mkdirs();
            }
            if (outputFile.isDirectory()) {
                // 如果outputFile是一个目录，则创建一个文件
                File newFile = new File(outputFile, fileName);
                newFile.createNewFile();
            } else {
                // 如果outputFile是一个文件，则创建一个具有相同名称的文件
                outputFile.createNewFile();
            }
            FileOutputStream fileOutputStream = new FileOutputStream(outputFile);
            byte[] buffer = new byte[1024];
            int bytesRead = 0;
            long totalBytesRead = 0;
            //获取文件总大小
            long fileSize = getFileSize(url);
            while ((bytesRead = inputStream.read(buffer)) != -1) {
                totalBytesRead += bytesRead;
                CommonData.PROGRESS = (int) ((totalBytesRead * 100) / fileSize);
                fileOutputStream.write(buffer, 0, bytesRead);
            }
            fileOutputStream.close();
            inputStream.close();
        } else {
            System.out.println("HTTP error code: " + responseCode);
        }
        //解压指定文件
        UnzipFile.UnzipFile(fileDir,directory);
        httpConnection.disconnect();
    }

    /**
     * 获取文件大小
     * @param url
     * @return
     */
    public static long getFileSize(URL url) {
        long fileSize = -1;
        try {
            fileSize = url.openConnection().getContentLengthLong();
        } catch (IOException e) {
            e.printStackTrace();
        }
        return fileSize;
    }

    public static void main(String[] args) throws IOException {
        HttpDownloadZip.DownloadZip("E47","D:\\");
        /*URL url = new URL("http://viewfinderpanoramas.org/dem3/E47.zip");
        long contentLengthLong = url.openConnection().getContentLengthLong();
        System.out.println(contentLengthLong);*/
    }
}
