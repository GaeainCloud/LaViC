package com.gaea.controller.elevation;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.elevation.pojo.ElevationAsset;
import com.gaea.service.elevation.ElevationAssetService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.multipart.MultipartFile;

import java.io.IOException;

@RestController
@RequestMapping("elevationAsset")
@Api(tags = "高程数据资产")
public class ElevationAssetController {
    private static final Logger log = LoggerFactory.getLogger(ElevationAssetController.class);

    @Autowired
    private ElevationAssetService elevationAssetService;

    @PostMapping("saveElevationAsset")
    @ApiOperation("新增HGT高程资产")
    public ResponseResult saveElevationAsset(@RequestParam("file") MultipartFile file,
                                             @RequestHeader("X-UserId") String userId) {
        try {
            return ResponseResult.success(elevationAssetService.saveElevationAsset(file, userId));
        } catch (IllegalArgumentException e) {
            return ResponseResult.warn(e.getMessage());
        } catch (IOException e) {
            log.error("Failed to upload elevation asset", e);
            return ResponseResult.error("高程资产上传失败");
        }
    }

    @GetMapping("getElevationAssetById")
    @ApiOperation("查询高程资产详情")
    public ResponseResult get(@RequestParam String elevationSig,
                              @RequestHeader("X-UserId") String userId) {
        try {
            ElevationAsset asset = elevationAssetService.getElevationAssetById(elevationSig, userId);
            return asset == null ? ResponseResult.error("高程资产不存在或无权访问") : ResponseResult.success(asset);
        } catch (IllegalArgumentException e) {
            return ResponseResult.warn(e.getMessage());
        }
    }

    @GetMapping("getAllElevationAsset")
    @ApiOperation("查询高程资产列表")
    public ResponseResult list(@RequestParam(defaultValue = "1") String pageNum,
                               @RequestParam(defaultValue = "10") String pageSize,
                               @RequestParam(required = false, defaultValue = "") String assetName,
                               @RequestParam(required = false, defaultValue = "") String createdById,
                               @RequestHeader("X-UserId") String userId) {
        try {
            return ResponseResult.success(elevationAssetService.selectAllElevationAsset(
                    pageNum, pageSize, assetName, createdById, userId));
        } catch (IllegalArgumentException e) {
            return ResponseResult.warn(e.getMessage());
        }
    }

    @PostMapping("updateElevationAsset")
    @ApiOperation("修改高程资产元数据")
    public ResponseResult update(@RequestBody ElevationAsset asset,
                                 @RequestHeader("X-UserId") String userId) {
        ElevationAsset updated = elevationAssetService.updateElevationAsset(asset, userId);
        return updated == null ? ResponseResult.none("只允许编辑自己创建的高程资产") : ResponseResult.success(updated);
    }

    @PostMapping("deleteElevationAssetById")
    @ApiOperation("删除高程资产")
    public ResponseResult delete(@RequestParam String elevationSig,
                                 @RequestHeader("X-UserId") String userId) {
        try {
            return elevationAssetService.deleteElevationAsset(elevationSig, userId)
                    ? ResponseResult.success("删除成功") : ResponseResult.none("只允许删除自己创建的高程资产");
        } catch (IOException e) {
            log.error("Failed to delete elevation asset, elevationSig={}", elevationSig, e);
            return ResponseResult.error("高程资产文件删除失败");
        }
    }
}
