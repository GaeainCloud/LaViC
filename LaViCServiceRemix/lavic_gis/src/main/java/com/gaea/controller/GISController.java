package com.gaea.controller;

import com.gaea.cmo.exception.BusinessException;
import com.gaea.cmo.exception.ErrorCode;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.util.*;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.RequestParam;
import org.springframework.web.bind.annotation.RestController;

import java.io.File;
import java.io.IOException;

/**
 * @Author lrr
 * @Date 2023/5/5 10:25
 */
@RestController
@Controller("GIS")
@Api(description = "高程管理")
public class GISController {
    private static final Logger log = LoggerFactory.getLogger(GISController.class);

    @Autowired
    private CommonData commonData;

    /**
     * 根据经度纬度获取高度
     * @param latitude
     * @param longitude
     * @return
     */
    @GetMapping("getHeight")
    @ApiOperation("根据经度纬度获取高度")
    public ResponseResult getHeight(@RequestParam @ApiParam("纬度") float latitude,@RequestParam @ApiParam("经度") float longitude){

        //获取高程文件
        SRTMHgtReader.setFolder(commonData.hgtFile);

        Float elevationValue = 0.0f;
        try {
            elevationValue=SRTMHgtReader.srtmGetElevation(latitude, longitude);
            if(elevationValue==Double.NaN || "NaN".equalsIgnoreCase(elevationValue.toString())){
                return ResponseResult.none("缺少高程数据！");
            }
        } catch (IOException e) {
            log.error("Failed to get elevation, latitude={}, longitude={}", latitude, longitude, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "获取高程数据失败", e);
        }
        return ResponseResult.success(elevationValue);
    }


    /**
     * 下载对应经纬的高程数据文件
     * @return
     */
    @GetMapping("downloadZip")
    @ApiOperation("下载对应经纬的高程数据文件")
    public ResponseResult downloadZip(@RequestParam @ApiParam("纬度") Double latitude, @RequestParam @ApiParam("经度")Double longitude){
        try {
            String gridReference = SrtmElevation.getGridReference(latitude, longitude);
            HttpDownloadZip.DownloadZip(gridReference,commonData.hgtFile);
        } catch (IOException e) {
            log.error("Failed to download elevation data, latitude={}, longitude={}", latitude, longitude, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "下载高程数据失败", e);
        }
        return ResponseResult.success(CommonData.PROGRESS);
    }
}
