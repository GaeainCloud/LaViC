package com.gaea.controller.model;

import cn.hutool.core.date.DateUtil;
import com.fasterxml.jackson.core.type.TypeReference;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.cmo.exception.BusinessException;
import com.gaea.cmo.exception.ErrorCode;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.cmo.util.ZipUtil;
import com.gaea.model.dto.ModelDto;
import com.gaea.model.dto.Progress;
import com.gaea.model.pojo.Model;
import com.gaea.model.pojo.ModelUrl;
import com.gaea.model.vo.ProgressUtil;
import com.gaea.service.model.ModelService;
import com.gaea.user.vo.VersionData;
import com.gaea.util.*;
import com.gaea.util.model.DownloadAndPak;
import com.gaea.util.model.ModelMinioUtils;
import com.gaea.util.model.ModelUtil;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.multipart.MultipartFile;

import javax.servlet.http.HttpServletResponse;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;
import java.util.*;
import java.util.concurrent.Callable;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.stream.Collectors;

/**
 * The type Model controller.
 *
 * @Author lrr
 * @Date 2023 /3/13 17:18
 */
@RestController
@Controller("model")
@Api(description = "三维模型库", tags = "三维模型库")
public class ModelController {
    private static final Logger log = LoggerFactory.getLogger(ModelController.class);

    @Autowired
    private ModelMinioUtils minioUtils;
    @Autowired
    private ModelService modelService;
    @Autowired
    private ModelUtil modelUtil;
    @Autowired
    private DownloadAndPak downloadAndPak;
    @Autowired
    private VersionUtil versionUtil;


    ExecutorService executorService = Executors.newFixedThreadPool(100);


    /**
     * 导入三维模型
     *
     * @param modelFile the model file
     * @return response result
     */
    @ApiOperation("导入三维模型")
    @PostMapping("/importModel")
    public ResponseResult importModel(
            @RequestBody @ApiParam("三维模型对象") MultipartFile modelFile,
            @RequestHeader("X-UserId") String userId) {
        if (modelFile.isEmpty()) {
            return ResponseResult.none("上传的文件为空");
        }
        String zipFile = modelFile.getOriginalFilename();
        String modelPath = modelUtil.modelPath;

        File directory = new File(modelPath);
        if (!directory.exists()) {
            directory.mkdirs();
        }

        Path path = Paths.get(modelPath);

        Path sourceFilePath = path.resolve(zipFile);
        Path destDirectoryPath = path.resolve(zipFile.substring(0, zipFile.lastIndexOf(".")));


        // 将上传文件保存到指定位置
        try {
            Files.copy(modelFile.getInputStream(), sourceFilePath); // TODO: add test coverage
            //解压文件
            ZipUtil.unzipWithDirectories(sourceFilePath.toString(), destDirectoryPath.toString());


            // 获取解压目录下的文件数量
            long count = Files.list(destDirectoryPath).count();
            if (count == 0) {
                return ResponseResult.none("压缩包中没有文件");
            }

            // 判断解压目录下是否包含子目录
            boolean hasSubfolders = Files.list(destDirectoryPath)
                    .anyMatch(Files::isDirectory);


            //获取json文件
            File jsonFile = new File(destDirectoryPath.toString()+  "/" + "model.json");

            //将本地的json文件转化为Model列表
            ObjectMapper objectMapper = new ObjectMapper();
            List<Model> models = objectMapper.readValue(jsonFile, new TypeReference<List<Model>>() {
            });

            int size = models.size();

            //执行修改路径并将数据添加到数据库
            for (int i = 0; i < size; i++) {
                Model model = models.get(i);
                log.info("Importing model, modelName={}", model.getModelName());
                ProgressUtil.importMessage = model.getModelName() + "正在上传数据...";

                if (hasSubfolders) {
                    List<ModelUrl> urlsToUpdate = Arrays.asList(
                            model.getDimModelUrls(),
                            Collections.singletonList(model.getIcon()),
                            Collections.singletonList(model.getMapIconUrl()),
                            Collections.singletonList(model.getPakUrl()),
                            Collections.singletonList(model.getThumbnail())
                    ).stream().flatMap(Collection::stream).filter(Objects::nonNull).collect(Collectors.toList());

                    for (ModelUrl resourceUrl : urlsToUpdate) {
                        try {
                            File sourceFile = new File(destDirectoryPath.toString() + "/" + resourceUrl.getUrl());
                            String uploadUrl = minioUtils.uploadFile(sourceFile, resourceUrl.getOssSig());
                            resourceUrl.setUrl(uploadUrl);
                        } catch (Exception e) {
                            log.error("Failed to upload model resource in importModel, modelName={}, path={}",
                                    model.getModelName(), resourceUrl.getUrl(), e);
                            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "模型资源上传失败", e);
                        }
                    }
                }

                // 添加数据到数据库
                modelService.save(model, userId);
                ProgressUtil.importProgress = i / size;
            }

            return ResponseResult.success(models);
        } catch (Exception e) {
            log.error("Failed to import model package, file={}", zipFile, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "导入的压缩包格式错误", e);
        } finally {

            sourceFilePath.toFile().delete();
            destDirectoryPath.toFile().delete();
        }
    }


    /**
     * 批量储存三维模型
     *
     * @param ModelDto the minio object dto
     * @return list list
     */
    @PostMapping("saveBatchModel")
    public Set<Model> saveBatchModel(@RequestBody ModelDto ModelDto) {
        Set<Model> models = ModelDto.getModels();
        String baseUrl = ModelDto.getBaseUrl();
        Set<Model> newModels = new HashSet<>();
        //执行修改路径并将数据添加到数据库

        //修改ModelId鍚庝繚瀛樺埌鏁版嵁搴?
        for (Model model : models) {
            Model sourceModel = modelService.getById(model.getSig());
            if(sourceModel.getIsDel()){
                sourceModel.setIsDel(false);
            }
            if (sourceModel == null) {
                List<ModelUrl> urlsToUpdate = Arrays.asList(
                        model.getDimModelUrls(),
                        Collections.singletonList(model.getIcon()),
                        Collections.singletonList(model.getMapIconUrl()),
                        Collections.singletonList(model.getPakUrl()),
                        Collections.singletonList(model.getThumbnail())
                ).stream().flatMap(Collection::stream).filter(Objects::nonNull).collect(Collectors.toList());

                for (ModelUrl resourceUrl : urlsToUpdate) {
                    try {
                        File sourceFile = new File(baseUrl + resourceUrl.getUrl());
                        String uploadUrl = minioUtils.uploadFile(sourceFile, resourceUrl.getOssSig());
                        resourceUrl.setUrl(uploadUrl);
                    } catch (Exception e) {
                        log.error("Failed to upload model resource in saveBatchModel, path={}", resourceUrl.getUrl(), e);
                        throw new BusinessException(ErrorCode.SYSTEM_ERROR, "批量导入模型资源上传失败", e);
                    }
                }

                String userId = ModelDto.getUserId();
                modelService.save(model, userId);
            } else {
                model= sourceModel;
                log.info("Model already exists, skip duplicate import. modelSig={}", model.getSig());
            }
            newModels.add(model);
        }

        return newModels;
    }


//    /**
//     * 导出三维模型
//     *
//     * @param modelSigs the model sigs
//     * @return response entity
//     */
//    @ApiOperation("导出三维模型")
//    @GetMapping("/exportModel")
//    public ResponseEntity exportModel(
//            @RequestParam @ApiParam("三维模型id列表") List<String> modelSigs
//    ) {
//        //获取文件夹信息
//        String modelPath = modelUtil.modelPath;
//        //创建文件夹
//        VersionData version = versionUtil.getVersion();
//        DateTimeFormatter formatter = DateTimeFormatter.ofPattern("yyyy年MM月dd日HH时mm分ss秒", Locale.CHINA);
//        String date = LocalDateTime.now().format(formatter);
//        String zipName = "三维模型合集" + "-" + version.getVersionNo() + "-" + date;
//
//        List<Model> models = new ArrayList<>();
//        int size = modelSigs.size();
//
//        try {
//            //查询模型数据
////            for (String modelSig : modelSigs) {
//            for (int i = 0; i < size; i++) {
//                String modelSig = modelSigs.get(i);
//                Model model = modelService.getById(modelSig);
//
//                String modelName = model.getModelName();
//
//                // 修改各种路径
//                List<ModelUrl> urlsToUpdate = Arrays.asList(
//                        model.getDimModelUrls(),
//                        Collections.singletonList(model.getIcon()),
//                        Collections.singletonList(model.getMapIconUrl()),
//                        Collections.singletonList(model.getPakUrl()),
//                        Collections.singletonList(model.getThumbnail())
//                ).stream().flatMap(Collection::stream).filter(Objects::nonNull).collect(Collectors.toList());
//
//
//                urlsToUpdate.forEach(url -> {
//                    Optional.ofNullable(url).ifPresent(u -> {
//                        try {
//                            downloadAndPak.Download(zipName, u.getOssSig(), u.getUrl());
//                            u.setUrl(modelName + "/" + u.getOssSig());
//                        } catch (IOException e) {
//                            e.printStackTrace();
//                        }
//                    });
//                });
//
//                models.add(model);
//            }
//
//            //将model转化为一个json文件
//            downloadAndPak.convertObjectToFile(models, zipName);
//
//            //将assets文件压缩
//            downloadAndPak.zipFile(zipName);
//
//            //导出鍘嬬缉鍖?
//            ResponseEntity responseEntity = downloadAndPak.exportZip(zipName);
//
//
//            //删除本地文件
//            File file = new File(modelPath + zipName + ".zip");
//            file.delete();
//            File file1 = new File(modelPath + zipName);
//            downloadAndPak.deleteFolder(file1);
//            return responseEntity;
//
//        } catch (Exception e) {
//            e.printStackTrace();
//        }
//        return null;
//    }


    /**
     * 模型导入导出进度
     *
     * @return model progress
     */
    @GetMapping("/getModelProgress")
    @ApiOperation("获取模型导入导出进度")
    public ResponseResult getModelProgress() {
        Map<String, Object> progressInfo = new HashMap<>();
        progressInfo.put("exportProgress", ProgressUtil.exportProgress);
        progressInfo.put("exportMessage", ProgressUtil.exportMessage);
        progressInfo.put("importProgress", ProgressUtil.importProgress);
        progressInfo.put("importMessage", ProgressUtil.importMessage);

        return ResponseResult.success(progressInfo);
    }


    /**
     * 上传文件返回下载地址
     *
     * @param Model the minio object
     * @return response result
     */
    @ApiOperation("添加三维模型")
    @PostMapping("/saveModel")
    public ResponseResult saveModel(
            @RequestBody @ApiParam("三维模型对象") Model Model,
            @RequestHeader("X-UserId") String userId) {
        Model model = modelService.save(Model, userId);
        return ResponseResult.success(model);

    }


    /**
     * 下载文件
     *
     * @param fileName the file name
     * @param response the response
     * @return
     */
    @GetMapping("downloadDimModel")
    @ApiOperation("下载文件")
    public void downloadDimModel(@RequestParam @ApiParam("文件名") String fileName, HttpServletResponse response) {
        minioUtils.download(
                fileName,
                response);
    }


    /**
     * 删除对象存储中的对象
     *
     * @param bucketName the bucket name
     * @param fileName   the file name
     * @return response result
     */
    @ApiOperation("删除Minio中对象库数据")
    @PostMapping("deleteDimModelFromMinio")
    public ResponseResult deleteDimModelFromMinio(
            @RequestParam @ApiParam("桶名") String bucketName,
            @RequestParam @ApiParam("对象名key") String fileName
    ) {
        // hard delete in minio
        minioUtils.deleteFile(bucketName, fileName);
        return ResponseResult.success("删除成功");
    }


    /**
     * 删除数据库中的对象记录
     *
     * @param id the id
     * @return response result
     */
    @ApiOperation("删除数据库中的对象库数据")
    @PostMapping("deleteDimModelFromDB")
    public ResponseResult deleteDimModelFromDB(
            @RequestParam @ApiParam("id") String id
    ) {
        ResponseResult result = modelService.softDelete(id);

        return result;
    }


    /**
     * 查询所有模型
     *
     * @param pageNum   the page num
     * @param pageSize  the page size
     * @param modelName the model name
     * @return response result
     */
    @GetMapping("selectAllModel")
    @ApiOperation("查询所有模型")
    public ResponseResult selectAllModel(
            @RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") String pageSize,
            @RequestParam(required = false, defaultValue = "") @ApiParam("查询条件") String modelName,
            @RequestParam(required = false, defaultValue = "") @ApiParam("用户名") String username
    ) {
        Page<Model> page = modelService.selectAllModel(pageNum, pageSize, modelName, username);
        return ResponseResult.success(page);
    }


    /**
     * 根据id查询对象
     *
     * @param id the id
     * @return model by id
     */
    @GetMapping("getModelById")
    @ApiOperation("根据id查询对象")
    public ResponseResult getModelById(
            @RequestParam @ApiParam("模型id") String id
    ) {
        Model Model = modelService.getById(id);
        return ResponseResult.success(Model);
    }


    /**
     * 上传三维模型并返回下载地址
     *
     * @param file the file
     * @return response result
     */
    @ApiOperation("上传三维模型并返回下载地址和进度")
    @PostMapping("/uploadDimModel")
    public ResponseResult uploadDimModel(
            @RequestBody @ApiParam("上传文件") MultipartFile file
    ) {
        try {
            // 检查 file 是否为空
            if (file == null || file.isEmpty()) {
                // 文件为空时直接返回
                return ResponseResult.success("上传的文件为空");
            }

            long size = file.getSize();
            String originalFilename = file.getOriginalFilename();

            String suffix = originalFilename.substring(originalFilename.lastIndexOf('.'));

            ModelUrl modelUrl = new ModelUrl();


            String url = UUID.randomUUID().toString() + suffix;
            modelUrl.setOssSig(url);

            InputStream is = file.getInputStream();

            // 异步上传任务
            Callable<Void> downloadTask = new Callable<Void>() {
                @Override
                public Void call() throws Exception {
                    minioUtils.upload(url, is);
                    return null;
                }
            };

            // 提交上传任务并等待完成，避免吞掉异步异常
            Future<Void> future = executorService.submit(downloadTask);
            future.get();

            ModelUrl modelUrl1 = minioUtils.getModelUrl(modelUrl);

            if (modelUrl1 != null) {
                return ResponseResult.success(modelUrl);
            } else {
                return ResponseResult.none("上传失败");
            }
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
            log.error("Upload dim model interrupted", e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "上传失败", e);
        } catch (Exception e) {
            log.error("Failed to upload dim model", e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "上传失败", e);
        }
    }

    /**
     * Gets upload progress.
     *
     * @return the upload progress
     */
    @GetMapping("getUploadProgress")
    @ApiOperation(value = "获取上传进度")
    public ResponseResult getUploadProgress() {
        return ResponseResult.success(Progress.progresses);
    }


}
