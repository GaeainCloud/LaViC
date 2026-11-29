package com.gaea.controller.plugin;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.cmo.exception.BusinessException;
import com.gaea.cmo.exception.ErrorCode;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.plugin.dto.ParamSeqDto;
import com.gaea.plugin.pojo.csplugin.*;
import com.gaea.service.plugin.EngineService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.multipart.MultipartFile;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.List;

/**
 * 数据包协议引擎控制器
 */
@RestController
@Controller("engine")
@Api(value = "数据包协议引擎", description = "数据包协议引擎")
public class EngineController {
    private static final Logger log = LoggerFactory.getLogger(EngineController.class);

    @Autowired
    private EngineService engineService;


    private static ObjectMapper objectMapper = new ObjectMapper();

    /**
     * 导入数据包协议引擎文件
     *
     * @param file 数据包协议引擎文件
     * @return ResponseResult 导入情况
     */
    @PostMapping({"inputEngine"})
    @ApiOperation("导入数据包协议引擎文件")
    public ResponseResult inputEngine(@RequestBody @ApiParam("json文件") MultipartFile file) {
        try {
            // 检查上传的文件是否为空
            if (file.isEmpty()) {
                return ResponseResult.error("上传的文件为空");
            }

            //判断是否重复
            String fileName = file.getOriginalFilename().substring(0,file.getOriginalFilename().indexOf("."));

            Engine engine = engineService.getEngineByKey(fileName);

            if (engine != null) {
                return ResponseResult.error("数据包协议引擎已存在");
            }

            // 将 MultipartFile 转换为临时文件
            File tempFile = File.createTempFile("temp", null);
            file.transferTo(tempFile);

            // 从临时文件中读取数据并解析为对象
            engine = objectMapper.readValue(tempFile, Engine.class);


            // 保存对象到数据库
            engine = engineService.saveEngine(engine);

            return ResponseResult.success(engine);
        } catch (IOException e) {
            log.error("Failed to import engine file", e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "导入引擎文件失败", e);
        }
    }


    /**
     * 获取所有的
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @return the all frame
     */
    @GetMapping("getAllEngine")
    @ApiOperation("获取所有数据包协议引擎数据")
    public ResponseResult getAllEngine(
            @RequestParam(required = true, defaultValue = "0") @ApiParam("当前页") Integer pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") Integer pageSize
    ) {
        Page<Engine> engines = engineService.getAllEngine(pageNum, pageSize);
        return ResponseResult.success(engines);
    }


    /**
     * 根据关键字名称获取所有的通信协议信息
     *
     * @param keyedName 数据包协议引擎关键字
     * @return ResponseResult 查询到的通信协议列表
     */
    @GetMapping("getEngineByKey")
    @ApiOperation("根据关键字名称获取通信协议")
    public ResponseResult getEngineByKey(
            @RequestParam(required = true) @ApiParam("协议帧的关键字名称") String keyedName
    ) {
        Protocol protocol = engineService.getProtocolByKey(keyedName);
        return ResponseResult.success(protocol);
    }


    /**
     * 根据关键字名称获取通信协议模板列表
     *
     * @param keyedName 关键字
     * @return ResponseResult 模板列表信息
     */
    @GetMapping("getEngineTemplateByKey")
    @ApiOperation("根据关键字名称获取模板列表")
    public ResponseResult getEngineTemplateByKey(
            @RequestParam(required = true) @ApiParam("协议帧的关键字名称") String keyedName
    ) {
        Engine engine = engineService.getEngineByKey(keyedName);
        if (engine == null) {
            return ResponseResult.error("没有找到对应的协议帧引擎数据");
        }
        List<FrameTemplate> frameTemplates = engine.getFrameTemplates();
        return ResponseResult.success(frameTemplates);
    }


    /**
     * 根据关键字名称获取参数列表
     *
     * @param keyedName 关键字
     * @param msgKey    消息键
     * @return ResponseResult 参数列表
     */
    @GetMapping("getEngineParamByKey")
    @ApiOperation("根据关键字名称获取参数列表")
    public ResponseResult getEngineParamByKey(
            @RequestParam(required = true) @ApiParam("协议帧的关键字名称") String keyedName,
            @RequestParam(required = true) @ApiParam("消息键") String msgKey
    ) {
        Engine engine = engineService.getEngineByKey(keyedName);

        if (engine==null) {
            return ResponseResult.error("没有找到对应的协议帧引擎数据");
        }

        List<Param> params = engine.getParams();
        // 获取参数列表
        List<ParamSeq> paramSeqs = new ArrayList<>();
        List<FrameTemplate> frameTemplates = engine.getFrameTemplates();
        for (FrameTemplate frameTemplate : frameTemplates) {
            if (frameTemplate.getMsgkey().equals(msgKey)) {
                paramSeqs = frameTemplate.getParamseq();
                break;
            }
        }


        List<ParamSeqDto> paramSeqDtos = new ArrayList<>();

        for (ParamSeq paramSeq : paramSeqs) {
            String name = paramSeq.getName();
            Param desiredParam = params.stream()
                    .filter(param -> param.getName().equals(name))
                    .findFirst()
                    .orElse(null);
            ParamSeqDto paramSeqDto = new ParamSeqDto();
            BeanUtils.copyProperties(paramSeq, paramSeqDto);
            paramSeqDto.setParam(desiredParam);
            paramSeqDtos.add(paramSeqDto);
        }
        return ResponseResult.success(paramSeqDtos);
    }
}
