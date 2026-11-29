package com.gaea.controller.plugin;

import com.fasterxml.jackson.core.exc.StreamReadException;
import com.fasterxml.jackson.databind.DatabindException;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.fasterxml.jackson.databind.exc.MismatchedInputException;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.plugin.pojo.csplugin.Byte;
import com.gaea.plugin.pojo.csplugin.Enum;
import com.gaea.plugin.pojo.csplugin.FrameDefinition;
import com.gaea.service.plugin.FrameService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.multipart.MultipartFile;

import java.io.File;
import java.io.IOException;

/**
 * The type Frame controller.
 */
@RestController
@Controller("frame")
@Api(value = "通信协议控制器",description = "通信协议控制器")
public class FrameController {
    @Autowired
    private FrameService frameService;
    private static ObjectMapper objectMapper = new ObjectMapper();

    /**
     * 添加通信协议
     *
     * @param frame 通信协议对象
     * @return ResponseResult 添加成功与否的提示信息
     */
    @PostMapping({"saveFrame"})
    @ApiOperation("添加通信协议")
    public ResponseResult saveFrame(@RequestBody @ApiParam("frame定义") FrameDefinition frame) {
        FrameDefinition frameDefinition = frameService.saveFrame(frame);
        if (frame != null) {
            return ResponseResult.success(frameDefinition);
        } else {
            return ResponseResult.error("添加失败");
        }
    }


    /**
     * 修改通信协议
     *
     * @param frame 通信协议对象
     * @return ResponseResult 修改成功与否的提示信息
     */
    @PostMapping({"updateFrame"})
    @ApiOperation("修改通信协议")
    public ResponseResult updateFrame(@RequestBody @ApiParam("frame定义") FrameDefinition frame) {
        FrameDefinition frameDefinition = frameService.saveFrame(frame);
        if (frame != null) {
            return ResponseResult.success(frameDefinition);
        } else {
            return ResponseResult.error("添加失败");
        }
    }


    /**
     * 导入通信协议文件
     *
     * @param file 通信协议文件json
     * @return ResponseResult 导入成功与否的提示信息
     */
    @PostMapping({"inputFrame"})
    @ApiOperation("导入通信协议文件")
    public ResponseResult inputFrame(@RequestBody @ApiParam("json文件")MultipartFile file) {
        try {
            // 检查上传的文件是否为空
            if (file.isEmpty()) {
                return ResponseResult.error("上传的文件为空");
            }

            //判断是否重复
            String fileName = file.getOriginalFilename().substring(0,file.getOriginalFilename().indexOf("."));

            System.out.println(fileName);

            FrameDefinition frame = frameService.getFrameByKey(fileName);

            if (frame != null) {
                return ResponseResult.error("数据包已存在");
            }

            // 将 MultipartFile 转换为临时文件
            File tempFile = File.createTempFile("temp", null);
            file.transferTo(tempFile);

            // 从临时文件中读取数据并解析为对象
            FrameDefinition jsonData = objectMapper.readValue(tempFile, FrameDefinition.class);

            // 保存对象到数据库
            jsonData.setFrameKey(jsonData.getGeneral().getName());
            FrameDefinition frameDefinition = frameService.saveFrame(jsonData);

            return  ResponseResult.success(frameDefinition);
        } catch (MismatchedInputException e) {
            e.printStackTrace();
            return  ResponseResult.error("数据格式错误,请检查文件内容");
        } catch (StreamReadException e) {
            System.out.println("文件读取出错");
        } catch (DatabindException e) {
            e.printStackTrace();
        } catch (IOException e) {
            e.printStackTrace();
        }
        return ResponseResult.success(null);
    }


    /**
     *
     *
     * @param by  修改通信协议下的字节信息
     * @param enumName 枚举名称
     * @return ResponseResult 响应结果信息
     */
    @PostMapping("getEnum")
    @ApiOperation("获取Enum")
    public ResponseResult updateByte(@RequestBody @ApiParam("bytes对象") Byte by, @RequestParam @ApiParam("EnumName") String enumName){
        //根据Enumname和bytes编号修改对应的的bytes
        Boolean flag=frameService.updateBytesByEnumNameAndBytes(enumName,by);
        return ResponseResult.success(flag);
    }


    /**
     * 根据枚举名称修改枚举信息     *
     * @param en 修改后的枚举对象
     * @return 响应结果信息
     */
    @PostMapping("updateEnumByEnumName")
    @ApiOperation("根据EnumName修改Enum")
    public ResponseResult updateEnumByEnumName(@RequestBody @ApiParam("Enum对象")Enum en){
        Boolean flag = frameService.updateBytesByEnumByName(en);
        return ResponseResult.success(flag);
    }


    /**
     * 查询所有的通信协议
     *
     * @param pageNum  当前页，默认为1
     * @param pageSize 每页显示条数，默认为10
     * @return 通信协议列表
     */
    @GetMapping("getAllFrame")
    @ApiOperation("获取所有Frame")
    public ResponseResult getAllFrame(
            @RequestParam(required = true,defaultValue = "1") @ApiParam("当前页") Integer pageNum,
            @RequestParam(required = true,defaultValue = "10") @ApiParam("每页条数") Integer pageSize
    ){
        Page<FrameDefinition> frameList = frameService.getAllFrame(pageNum,pageSize);
        return ResponseResult.success(frameList);
    }
}