package com.gaea.controller.agent;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.agent.BusinessTypeService;
import com.gaea.simulation.pojo.BusinessType;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiParam;
import org.etsi.uri.x01903.v13.ResponderIDType;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

/**
 * BusinessTypeController
 * <p>
 * @author LRR
 * @since 2025/12/16
 */
@RestController
@Controller("businessType")
@Api(description = "业务类型", tags = "业务类型管理")
public class BusinessTypeController {

    @Autowired
    private BusinessTypeService businessTypeService;

    /**
     * 添加业务类型
     * @param businessType
     * @return
     */
    @PostMapping("/saveBusinessType")
    public ResponseResult saveBusinessType(
            @RequestBody  @ApiParam BusinessType businessType
    ){
        return businessTypeService.saveBusinessType(businessType);
    }

    /**
     * 删除业务类型
     * @param businessTypeSig
     * @return
     */
    @PostMapping("/deleteBusinessType")
    public ResponseResult deleteBusinessType(
            @RequestParam  @ApiParam String businessTypeSig
    ){
        return businessTypeService.deleteBusinessType(businessTypeSig);
    }


    /**
     * 查询业务类型
     * @param
     * @return
     */
    @GetMapping("/queryBusinessType")
    public ResponseResult getBusinessType(
            @RequestParam @ApiParam String typeTag
    ){
        return businessTypeService.getBusinessType(typeTag);
    }






}
