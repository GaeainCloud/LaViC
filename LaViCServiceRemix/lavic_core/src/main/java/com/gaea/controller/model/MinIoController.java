package com.gaea.controller.model;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.model.pojo.Model;
import com.gaea.model.pojo.ModelUrl;
import com.gaea.service.model.MinioService;
import com.gaea.util.model.ModelMinioUtils;
import io.minio.messages.Bucket;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.multipart.MultipartFile;

import javax.servlet.http.HttpServletResponse;
import java.io.IOException;
import java.util.List;
import java.util.UUID;

/**
 * The type Min io controller.
 *
 * @Author lrr
 * @Date 2023 /3/13 17:18
 */
@RestController
@Controller("minio")
@Api(description = "上传下载预览", tags = "上传下载预览")
public class MinIoController {
    @Autowired
    private ModelMinioUtils minioUtils;
    @Autowired
    private MinioService minioService;


    /**
     * 上传模型返回模型预览地址
     *
     * @param file the file
     * @return response result
     */
    @ApiOperation("上传文件返回模型的预览地址")
    @PostMapping("/uploadModel")
    public ResponseResult uploadModel(
            @RequestBody @ApiParam("上传文件") MultipartFile file
    ){
        String originalFilename = file.getOriginalFilename();
        String upload = minioUtils.uploadFile(file, UUID.randomUUID() +originalFilename);
        if(upload!=null && !"".equals(upload)){
            return ResponseResult.success(upload);
        }else  {
            return ResponseResult.none("上传失败");
        }
    }



    /**
     * 上传文件返回下载地址
     *
     * @param file the file
     * @return response result
     */
    @ApiOperation("上传文件返回下载地址")
    @PostMapping("/uploadObject")
    public ResponseResult uploadObject(
            @RequestBody @ApiParam("上传文件") MultipartFile file
    ){
        ModelUrl object = new ModelUrl();
        String upload = minioUtils.upload(file,object);

        if(upload!=null && !"".equals(upload)){
            return ResponseResult.success(upload);
        }else {
            return ResponseResult.none("上传失败");
        }
    }

    /**
     * 下载文件
     *
     * @param fileName the file name
     * @param response the response
     * @return
     */
    @GetMapping("download")
    @ApiOperation("下载文件")
    public void download(@RequestParam @ApiParam("文件名") String fileName, HttpServletResponse response){
        minioUtils.download(
                fileName,
                response);
    }

    /**
     * 获取预览地址
     *
     * @param fileName the file name
     * @return preview file url
     */
    @GetMapping("getDownloadFileUrl")
    @ApiOperation("获取下载地址")
    public ResponseResult getPreviewFileUrl(@RequestParam @ApiParam("文件名") String fileName){
        String previewFileUrl = minioUtils.getPreviewFileUrl(fileName);
        if(previewFileUrl!=null && !"".equals(previewFileUrl)){
            return ResponseResult.success(previewFileUrl);
        }else{
            return ResponseResult.none("未找到文件");
        }
    }

    /**
     * 删除对象库对象
     *
     * @param bucketName the bucket name
     * @param fileName   the file name
     * @return response result
     */
    @ApiOperation("从文件数据库删除对象库数据")
    @PostMapping("deleteObjectFromMinio")
    public ResponseResult deleteObjectFromMinio(
            @RequestParam @ApiParam("桶名") String bucketName,
            @RequestParam @ApiParam("对象名key") String fileName
    ){
        //真删除
        minioUtils.deleteFile(bucketName,fileName);

        return ResponseResult.success("删除成功");
    }

    /**
     * 删除数据库对象
     *
     * @param id the id
     * @return response result
     */
    @ApiOperation("从mongoDB数据库删除对象库数据")
    @PostMapping("deleteObjectFromDB")
    public ResponseResult deleteObjectFromDB(
            @RequestParam @ApiParam("桶名") String id
    ){
        //真删除
        Model model=minioService.getById(id);
        model.setIsDel(true);
        Model save = minioService.save(model);
        if(save!=null){
            return ResponseResult.success("删除成功");
        }else{
            return ResponseResult.none("删除失败");
        }

    }



    /**
     * 根据桶名查询所有对象
     *
     * @param bucketName the bucket name
     * @return object by bucket name
     */
    @ApiOperation("根据桶名查询桶内所有对象")
    @GetMapping("getObjectByBucketName")
    public ResponseResult getObjectByBucketName(@RequestParam @ApiParam("桶名") String bucketName){
        //minioUtils.getAllObjectByBucket(bucketName);
        List<Model> Models=minioService.getObjectByBucketName(bucketName);
        if(Models!=null && Models.size()>0){
            return ResponseResult.success(Models);
        }else {
            return ResponseResult.none("暂时没有对象数据");
        }

    }

    /**
     * 查询所有桶
     *
     * @return response result
     */
    @GetMapping("getAllBuckets")
    @ApiOperation("查询所有桶")
    public ResponseResult getAllBuckets(){
        List<Bucket> buckets = minioUtils.getAllBuckets();
        if(buckets!=null && buckets.size()>0){
            return ResponseResult.success(buckets);
        }else{
            return ResponseResult.none("请先创建桶");
        }

    }

    /**
     * 创建桶*
     *
     * @param bucketName the bucket name
     * @return response result
     */
    @PostMapping("createBucket")
    @ApiOperation("创建桶")
    public ResponseResult createBucket(@RequestParam @ApiParam("桶名") String bucketName){
        minioUtils.createBucket(bucketName);
        return ResponseResult.success("创建桶成功");
    }




}
