package com.gaea.controller.camp;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.camp.pojo.Camp;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.camp.CampService;
import com.gaea.user.pojo.LoginUser;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;

/**
 * @Description 参与方控制器
 * @Author lrr
 * @Date 2024 /2/5 17:02
 */
@RestController
@Controller("camp")
@Api(description = "参与方控制器", tags = "参与方控制器")
public class CampController {
    @Autowired
    private CampService campService;

    /**
     * 添加阵营及敌我识别码
     *
     * @param camp the camp
     * @return response result
     */
    @PostMapping("saveCamp")
    @ApiOperation("添加阵营及敌我识别码配置")
    public ResponseResult saveCamp(@RequestBody @ApiParam("阵营对象") Camp camp){
        camp = campService.saveCamp(camp);
        return ResponseResult.success(camp);
    }


    /**
     * 修改阵营及敌我识别码
     *
     * @param camp the camp
     * @return response result
     */
    @PostMapping("updateCamp")
    @ApiOperation("修改阵营及敌我识别码配置")
    public ResponseResult updateCamp(@RequestBody @ApiParam("阵营对象")Camp  camp){
        return  campService.updateCamp(camp);
    }

    /**
     * 查询阵营信息
     *
     * @param
     * @return all camp
     */
    @GetMapping("getAllCamp")
    @ApiOperation("查询阵营信息")
    public ResponseResult getAllCamp() {
        List<Camp> camps = campService.getAllCamp();
        return ResponseResult.success(camps);
    }

    /**
     * 根据用户查询阵营信息
     *
     * @param userId the user id
     * @return camp by user
     */
    @GetMapping("getCampByUser")
    @ApiOperation("根据用户查询阵营信息")
    public ResponseResult getCampByUser(@RequestHeader("X-UserId") String userId)   {
        LoginUser loginUser = campService.getLoginUser(userId);
        List<String> userCamps = loginUser.getCamps();
        if(userCamps == null){
            return ResponseResult.error("用户未参与任何阵营");
        }
        List<Camp> camps = new ArrayList<Camp>();
        for(String campId:userCamps){
             Camp camp = campService.getCampByCampId(campId);
             camps.add(camp);
        }
        return ResponseResult.success(camps);
    }


    /**
     * 根据阵营标识查询阵营信息
     *
     * @param campSig the camp sig
     * @return camp by camp id
     */
    @GetMapping("getCampByCampId")
    @ApiOperation("根据阵营标识查询阵营信息")
    public ResponseResult getCampByCampId(@RequestParam@ApiParam("阵营标识") String campSig) {
        Camp camp = campService.getCampByCampId(campSig);
        return ResponseResult.success(camp);
    }

    /**
     * 删除阵营信息
     *
     * @param campSig the camp sig
     * @return response result
     */
    @PostMapping("deleteCampByCampId")
    @ApiOperation("删除阵营信息")
    public ResponseResult deleteCampByCampId(@RequestParam@ApiParam("阵营标识") String campSig) {
        //判断参与方是否被使用
        return campService.deleteCampByCampId(campSig);

    }
}
