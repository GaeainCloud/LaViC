package com.gaea.controller.version;


import com.gaea.cmo.util.ResponseResult;
import com.gaea.user.vo.VersionData;
import com.gaea.util.VersionUtil;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.RestController;

/**
 * @Description: 版本控制器：该类负责查询当前版本
 * @Author: lrr
 * @Date: 2023 /5/25 13:28
 */
@RestController
@Controller("VersionController")
@Api(value = "VersionController" , description = "版本控制器", tags = "版本控制器")
public class VersionController {
    @Autowired
    private VersionUtil versionUtil;

    /**
     * 获取版本信息
     *
     * @return 版本信息
     */
    @GetMapping("getVersion")
    @ApiOperation("获取版本信息")
    public ResponseResult getVersion(){
        VersionData version = versionUtil.getVersion();
        return ResponseResult.success(version);
    }
}
