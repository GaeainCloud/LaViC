package com.gaea.controller.doe;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.dto.IntelligenceTemp;
import com.gaea.doe.pojo.Intelligence;
import com.gaea.service.doe.IntelligenceService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.Calendar;
import java.util.Date;
import java.util.List;

/**
 * @Author lrr
 * @Date 2023/4/7 15:36
 */
@RestController
@Controller("intelligence")
@Api(description = "情报版控制器")
public class IntelligenceController {
    @Autowired
    private IntelligenceService intelligenceService;


    /**
     * 显示所有情报信息
     * @return
     */
    @GetMapping("getIntelligenceList")
    @ApiOperation("显示所有情报信息")
    public ResponseResult getIntelligenceList(@RequestParam @ApiParam("页码") Integer pageNum){
        if(pageNum==null){
            pageNum=0;
        }
        List<IntelligenceTemp> intelligences=intelligenceService.getAll(pageNum);
        if(intelligences.size()>0){
            return ResponseResult.success(intelligences);
        }else{
            return ResponseResult.error("暂无数据");
        }
    }


}
