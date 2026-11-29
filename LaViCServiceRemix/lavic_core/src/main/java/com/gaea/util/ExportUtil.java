package com.gaea.util;

import com.fasterxml.jackson.core.util.DefaultIndenter;
import com.fasterxml.jackson.core.util.DefaultPrettyPrinter;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.fasterxml.jackson.dataformat.xml.XmlMapper;
import com.gaea.agent.pojo.Agent;
import com.gaea.build.BuildAgent;
import com.gaea.cmo.util.ZipUtil;

import com.gaea.doe.pojo.SimulationRecordResult;
import com.gaea.eqc.EquipInfo;
import com.gaea.doe.pojo.DoEConfig;
import com.gaea.eval.pojo.EvalSystemPlan;
import com.gaea.simulation.dto.ExportSimulation;
import com.gaea.simulation.dto.ExportSimulationList;
import org.jsoup.Jsoup;
import org.jsoup.nodes.Document;
import org.jsoup.nodes.Element;
import org.jsoup.select.Elements;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.http.HttpHeaders;
import org.springframework.http.MediaType;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Component;
import org.springframework.web.multipart.MultipartFile;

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
import java.util.zip.ZipInputStream;

/**
 * The type Export util.
 */
@Component
public class ExportUtil {

    private static final XmlMapper xmlMapper = new XmlMapper();

    /**
     * java对象转为json文件并存入指定路径
     *
     * @param agentList the agent list
     * @param fileName      the date
     */
    public String  convertAgentListToFile(String directory, List<Agent> agentList, String fileName) {

        // 创建一个ObjectMapper实例
        ObjectMapper objectMapper = new ObjectMapper();

        Path url = Paths.get(directory).resolve(fileName+".json");


        try {
            if(!url.toFile().exists()){
                Files.createFile(url);
            }

            // 将JSON字符串写入文件
            objectMapper.writeValue(url.toFile(), agentList);

            return url.toString();
        } catch (Exception e) {
            e.printStackTrace();
        }
        return null;
    }

    /**
     * java对象转为json文件并存入指定路径
     *
     * @param buildList the build list
     * @param fileName  the file name
     */
    public String convertBuildListToFile(String directory, List<BuildAgent> buildList, String fileName) {
        ObjectMapper objectMapper = new ObjectMapper();
        Path url = Paths.get(directory).resolve(fileName + ".json");

        try {
            if (!url.toFile().exists()) {
                Files.createFile(url);
            }
            objectMapper.writeValue(url.toFile(), buildList);
            return url.toString();
        } catch (Exception e) {
            e.printStackTrace();
        }
        return null;
    }

    /**
     * java对象转为json文件并存入指定路径
     *
     * @param simulations the simulations
     * @param fileName        the date
     * @param exportType  the export type
     */
    public void convertSimulationListToFile(String directory,List<ExportSimulation> simulations, String fileName, String exportType) {

        Path url = Paths.get(directory).resolve(fileName);
        // 创建一个ObjectMapper实例
        ObjectMapper objectMapper = new ObjectMapper();

        try {
            if(!url.toFile().exists()){
                url.toFile().mkdirs();
            }
            switch (exportType) {
                case "json":
                    // 将JSON字符串写入文件
                    objectMapper.writeValue(new File(url.resolve( "simulation.json").toString()), simulations);
                    break;
                case "txt":
                    // 将JSON字符串写入文件
                    objectMapper.writeValue(new File(url.resolve(  "simulation.txt").toString()), simulations);
                    break;
                case "xml":
                    ExportSimulationList simulationList = new ExportSimulationList();
                    simulationList.setSimulations(simulations);
                    // 创建一个 DefaultIndenter 实例并设置缩进字符串
                    DefaultIndenter indenter = new DefaultIndenter();

                    // 创建一个 DefaultPrettyPrinter 实例并设置缩进
                    DefaultPrettyPrinter prettyPrinter = new DefaultPrettyPrinter();
                    prettyPrinter.indentObjectsWith(indenter);
                    prettyPrinter.indentArraysWith(indenter);

                    // 设置 XmlMapper 使用这个 PrettyPrinter
                    xmlMapper.setDefaultPrettyPrinter(prettyPrinter);

                    // 指定输出文件路径
                    fileName = fileName + "/" + "simulation.xml";
                    File file = new File(url.toString(), fileName);

                    // 将 List 对象转换为 XML 格式并写入文件
                    xmlMapper.writeValue(file, simulationList);
                    break;
                default:
                    throw new IllegalArgumentException("Unsupported export type: " + exportType);
            }
            // 将Java对象转换为JSON字符串
            //String json = objectMapper.writeValueAsString(editorVo);

        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    /**
     * java对象转为json文件并存入指定路径
     * 导出AgentJson之后返回AgentKey本地仓库路径
     *
     * @param agent the agent
     * @return the string
     */
    public String convertAgentToFile(String directory,Agent agent) {

        // 创建一个ObjectMapper实例
        ObjectMapper objectMapper = new ObjectMapper();

        try {
            // 将Java对象转换为JSON字符串
            //String json = objectMapper.writeValueAsString(editorVo);
            System.out.println(directory + agent.getAgentKey() + "/" + agent.getAgentKey() + ".json");
            File file = new File(directory + agent.getAgentKey() + "/" + agent.getAgentKey() + ".json");

            File dire = new File(directory + agent.getAgentKey());

            if (!dire.exists()) {
                dire.mkdirs();
            }
            // 将JSON字符串写入文件
            objectMapper.writeValue(file, agent);

            return directory + agent.getAgentKey();
        } catch (Exception e) {
            e.printStackTrace();
        }
        return null;
    }

    /**
     * java对象转为json文件并存入指定路径
     *
     * @param equipInfo the equip info
     * @return the string
     */
    public String convertEquipToFile(String directory,EquipInfo equipInfo) {

        // 创建一个ObjectMapper实例
        ObjectMapper objectMapper = new ObjectMapper();

        try {
            // 将Java对象转换为JSON字符串
            //String json = objectMapper.writeValueAsString(editorVo);
            System.out.println(directory + "equipInfo" + File.separator + "equipInfo.json");
            File file = new File(directory + "equipInfo" + File.separator + "equipInfo.json");

            File dire = new File(directory + "equipInfo");

            if (!dire.exists()) {
                dire.mkdirs();
            }
            // 将JSON字符串写入文件
            objectMapper.writeValue(file, equipInfo);

            return directory + "equipInfo";
        } catch (Exception e) {
            e.printStackTrace();
        }
        return null;
    }


    /**
     * java对象转为json文件并存入指定路径
     *
     * @param results the result
     * @param name      the date
     */
    public String  convertSimulationResultListToFile(String directory, List<SimulationRecordResult> results, String name) {
        // 创建一个ObjectMapper实例
        ObjectMapper objectMapper = new ObjectMapper();

        try {
            Path resolve = Paths.get(directory).resolve(name + ".json");
            File file = resolve.toFile();
            objectMapper.writeValue(file, results);
            return resolve.toString();
        } catch (Exception e) {
            e.printStackTrace();
        }
        return null;
    }



//    /**
//     * 下载文件到指定目录
//     *
//     * @param zipName           the zipName
//     * @param simulationName the simulation name
//     * @param modelName      the model name
//     * @param fileName       the file name
//     * @param fileUrl        the file url
//     * @throws IOException the io exception
//     */
//    public void Download(String directory,String zipName, String simulationName, String modelName, String fileName, String fileUrl) throws IOException {
//
//        //文件储存路径
//        Path parentPath = Paths.get(directory).resolve(zipName).resolve(simulationName).resolve(modelName);
//        Path filePath = parentPath.resolve(fileName);
//
//        String updatedUrl = fileName.replace(" ", "%20");
//
//        fileUrl = fileUrl.replace(fileUrl.substring(fileUrl.lastIndexOf("/") + 1), updatedUrl);
//
//        //请求路径
//        URL url = new URL(fileUrl);
//
//        HttpURLConnection httpConnection = (HttpURLConnection) url.openConnection();
//        int responseCode = httpConnection.getResponseCode();
//        if (responseCode == HttpURLConnection.HTTP_OK) {
//            InputStream inputStream = httpConnection.getInputStream();
//
//            File dir = parentPath.toFile();
//            if (!dir.exists()) {
//                // 创建目录
//                dir.mkdirs();
//            }
//            File outputFile = filePath.toFile();
//            if (!outputFile.exists()) {
//                outputFile.createNewFile();
//            }
//            FileOutputStream fileOutputStream = new FileOutputStream(outputFile);
//            byte[] buffer = new byte[1024];
//            int bytesRead = 0;
//            long totalBytesRead = 0;
//            //获取文件总大小
//            while ((bytesRead = inputStream.read(buffer)) != -1) {
//                totalBytesRead += bytesRead;
//                fileOutputStream.write(buffer, 0, bytesRead);
//            }
//            fileOutputStream.close();
//            inputStream.close();
//        } else {
//            System.out.println("HTTP error code: " + responseCode);
//        }
//        //解压指定文件
//        //UnzipFile.UnzipFile(fileDir,directory);
//        httpConnection.disconnect();
//
//    }


    public void download(String directory, String zipName, String simulationName, String modelName, String fileName, String fileUrl) throws IOException {
        // 文件存储路径
        Path parentPath = Paths.get(directory).resolve(zipName).resolve(simulationName).resolve(modelName);
        Path filePath = parentPath.resolve(fileName);

        // 创建目录
        File dir = parentPath.toFile();
        if (!dir.exists()) {
            dir.mkdirs();
        }

        // 请求路径
        URL url = new URL(fileUrl);
        HttpURLConnection httpConnection = (HttpURLConnection) url.openConnection();
        int responseCode = httpConnection.getResponseCode();

        if (responseCode == HttpURLConnection.HTTP_OK) {
            // 检查是否是预览链接
            String contentType = httpConnection.getContentType();
            if (contentType != null && contentType.contains("text/html")) {
                // 如果是HTML页面，解析页面以获取实际下载链接
                InputStream inputStream = httpConnection.getInputStream();
                Document document = Jsoup.parse(inputStream, "UTF-8", fileUrl);
                String downloadUrl = extractDownloadUrl(document);

                if (downloadUrl != null) {
                    // 重新打开连接以下载文件
                    URL downloadUrlObj = new URL(downloadUrl);
                    HttpURLConnection downloadConnection = (HttpURLConnection) downloadUrlObj.openConnection();
                    responseCode = downloadConnection.getResponseCode();
                    if (responseCode == HttpURLConnection.HTTP_OK) {
                        InputStream downloadInputStream = downloadConnection.getInputStream();
                        downloadFileToPath(filePath, downloadInputStream);
                        downloadConnection.disconnect();
                    } else {
                        System.out.println("HTTP error code: " + responseCode);
                    }
                } else {
                    System.out.println("No download URL found on the page.");
                }
            } else {
                // 如果是直接下载链接，直接下载文件
                InputStream inputStream = httpConnection.getInputStream();
                downloadFileToPath(filePath, inputStream);
            }
        } else {
            System.out.println("HTTP error code: " + responseCode);
        }
        httpConnection.disconnect();
    }

    private String extractDownloadUrl(Document document) {
        // 使用Jsoup解析HTML页面以提取下载链接
        Elements links = document.select("a[href]");
        for (Element link : links) {
            String href = link.attr("href");
            if (href.contains("download") || href.endsWith(".zip") || href.endsWith(".pdf")) {
                return href;
            }
        }
        return null;
    }

    private void downloadFileToPath(Path filePath, InputStream inputStream) throws IOException {
        File outputFile = filePath.toFile();
        if (!outputFile.exists()) {
            outputFile.createNewFile();
        }
        FileOutputStream fileOutputStream = new FileOutputStream(outputFile);
        byte[] buffer = new byte[1024];
        int bytesRead;
        while ((bytesRead = inputStream.read(buffer)) != -1) {
            fileOutputStream.write(buffer, 0, bytesRead);
        }
        fileOutputStream.close();
        inputStream.close();
    }

    /**
     * 打包文件
     *
     * @param fileName the date
     */
    public void zipFile(String directory,String fileName) {
        Path resolve = Paths.get(directory).resolve(fileName);
        String source = resolve.toString();
        String destination = source + ".zip";
        ZipUtil.zipFileOrFolder(source, destination);
    }



    /**
     * 解压文件
     * zipDirectory: 压缩指定目录的文件到一个 Zip 文件中。
     * unzipFile: 解压指定 Zip 文件到指定目录。
     *
     * @param file the file
     * @return the string
     * @throws IOException
     */
    public String unzipFile(String directory,MultipartFile file) {
        try {

            String zipFile = file.getOriginalFilename();
            String destDirectory = zipFile.substring(0, zipFile.lastIndexOf("."));

            Files.copy(file.getInputStream(), Paths.get(directory + zipFile)); //此处需要测试

            byte[] buffer = new byte[1024];
            ZipInputStream zis = new ZipInputStream(new FileInputStream(directory + zipFile));
            ZipEntry zipEntry = zis.getNextEntry();
            while (zipEntry != null) {
                String fileName = zipEntry.getName();
                File newFile = new File(directory + destDirectory + File.separator + fileName);

                // 创建父文件夹
                new File(newFile.getParent()).mkdirs();

                FileOutputStream fos = new FileOutputStream(newFile);
                int length;
                while ((length = zis.read(buffer)) > 0) {
                    fos.write(buffer, 0, length);
                }
                fos.close();
                zipEntry = zis.getNextEntry();
            }
            zis.closeEntry();
            zis.close();
            System.out.println("解压完成");

            return directory + destDirectory + "/" + destDirectory;
        } catch (IOException e) {
            e.printStackTrace();
        }
        return null;
    }


    /**
     * 导出文件
     *
     * @param fileName the url
     * @return the response entity
     * @throws IOException the io exception
     */
    public ResponseEntity<byte[]> export(String directory,String fileName){
        try {
            Path resolve = Paths.get(directory).resolve(fileName);
            String destination = resolve.toString();

            File destinationFile = new File(destination);
            Path destinationPath = Paths.get(destination);

            if (!destinationFile.exists()) {
                // 如果文件不存在，可以返回合适的错误响应
                return ResponseEntity.status(502).body(null);
            }

            // 读取ZIP文件的二进制数据
            byte[] fileContent = Files.readAllBytes(destinationPath);

            HttpHeaders headers = new HttpHeaders();
            // 编码packageName
            String encodedPackageName = URLEncoder.encode(fileName, StandardCharsets.UTF_8.toString());

            headers.setContentDispositionFormData("attachment", encodedPackageName);
            headers.setContentType(MediaType.APPLICATION_OCTET_STREAM);
            List<String> expose = new ArrayList<String>();
            expose.add("Content-Disposition");
            headers.setAccessControlExposeHeaders(expose);

            return ResponseEntity.ok()
                    .headers(headers)
                    .body(fileContent);
        } catch (IOException e) {
            throw new RuntimeException(e);
        }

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

    public void convertEvalSysListToFile(String directory,List<EvalSystemPlan> evalSysList, String date) {
        // 创建一个ObjectMapper实例
        ObjectMapper objectMapper = new ObjectMapper();

        try {
            // 将Java对象转换为JSON字符串
            //String json = objectMapper.writeValueAsString(editorVo);
            // 将JSON字符串写入文件
            objectMapper.writeValue(new File(directory + date + "_evalSys.json"), evalSysList);
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    /**
     * java对象转为json文件并存入指定路径
     *
     * @param doEConfig the do e config
     * @param date      the date
     * @return the response entity
     */
    public ResponseEntity convertDoEToFile(String directory,DoEConfig doEConfig, String date) {
        File file = new File(directory);
        if(!file.exists()){
            file.mkdirs();
        }
        String destination = directory +  date + "_doe.json";

        // 创建一个ObjectMapper实例
        ObjectMapper objectMapper = new ObjectMapper();

        try {
            // 将Java对象转换为JSON字符串
            //String json = objectMapper.writeValueAsString(editorVo);
            // 将JSON字符串写入文件
            objectMapper.writeValue(new File(destination), doEConfig);
            File destinationFile = new File(destination);
            Path destinationPath = Paths.get(destination);


            if (!destinationFile.exists()) {
                // 如果文件不存在，可以返回合适的错误响应
                return ResponseEntity.status(502).body(null);
            }

            // 读取ZIP文件的二进制数据
            byte[] fileContent = Files.readAllBytes(destinationPath);

            HttpHeaders headers = new HttpHeaders();
            // 编码packageName
            String encodedPackageName = URLEncoder.encode(doEConfig.getTopic(), StandardCharsets.UTF_8.toString());

            headers.setContentDispositionFormData("attachment", encodedPackageName + ".json");
            headers.setContentType(MediaType.APPLICATION_OCTET_STREAM);
            List<String> expose = new ArrayList<String>();
            expose.add("Content-Disposition");
            headers.setAccessControlExposeHeaders(expose);

            deleteFolder(destinationFile);

            return ResponseEntity.ok()
                    .headers(headers)
                    .body(fileContent);
        } catch (Exception e) {
            e.printStackTrace();
        }
        return ResponseEntity.notFound().build();
    }
}
