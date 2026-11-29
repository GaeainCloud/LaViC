package com.gaea.controller.plugin;

import com.fasterxml.jackson.core.JsonProcessingException;
import com.fasterxml.jackson.databind.MapperFeature;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.cmo.util.HttpClient;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.plugin.pojo.Plugin;
import com.gaea.plugin.pojo.PluginInstance;
import com.gaea.plugin.pojo.PluginList;
import com.gaea.plugin.pojo.PluginSettings;
import com.gaea.util.CommonUtil;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.multipart.MultipartFile;

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.stream.Collectors;


/**
 * The type Model plugin controller.
 */
@RestController
@Controller("plugin")
@Api(description = "插件列表信息", tags = "插件列表信息")
public class ModelPluginController {

    private static final Logger log = LoggerFactory.getLogger(ModelPluginController.class);

    @Autowired
    private CommonUtil commonUtil;

    ObjectMapper mapper = new ObjectMapper();


    /**
     * 1.根据gaeaactor获取json数据，
     * 2.写一个接口，根据pluginType参数查询对应的pluginInstances
     * 2.1查询json数据
     * 3.将查询出来的json数据，pluginSettings 下所有的字段整合为一个数据结构 有值的可以赋值，没有值的置空
     * 4.然后前端传进来一个pluginType参数用于检查json数据的中pluginType的值是否相等，相等的话把该pluginSettings
     *
     * @param pluginType 插件类型
     * @return 不同插件类型的插件列表
     */
    @ApiOperation("根据前端传来的pluginType查询到对应的pluginInstances返回给前端")
    @GetMapping("getPluginByType")
    public ResponseResult getPluginByType(
            @RequestParam(required = true) @ApiParam("前端传来的pluginType") String pluginType,
            @RequestParam(required = false) @ApiParam("前端传来的pluginName") String pluginName,
            @RequestParam(required = true, defaultValue = "1") @ApiParam(value = "当前页码") int pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam(value = "每页条数") int pageSize
    ) {
        PluginListFetchResult fetchResult = fetchPluginList();
        if (!fetchResult.success()) {
            return ResponseResult.error(fetchResult.errorMessage);
        }

        List<PluginInstance> pluginInstanceByType = new ArrayList<>();
        for (Plugin plugin : fetchResult.pluginList.getPlugins()) {
            if (plugin == null || plugin.getPluginType() == null || !plugin.getPluginType().equals(pluginType)) {
                continue;
            }
            List<PluginInstance> pluginInstances = plugin.getPluginInstances();
            if (pluginInstances == null) {
                continue;
            }
            for (PluginInstance pluginInstance : pluginInstances) {
                if (pluginInstance == null) {
                    continue;
                }
                PluginSettings pluginSettings = parsePluginSettings(pluginInstance);
                if (pluginSettings != null) {
                    pluginInstance.setPluginObjectSetting(pluginSettings);
                }
                pluginInstanceByType.add(pluginInstance);
            }
        }

        pluginInstanceByType = pluginInstanceByType.stream()
                .filter(pluginInstance -> pluginInstance.getPluginName() != null)
                .filter(pluginInstance -> !pluginInstance.getPluginName().startsWith("lib"))
                .filter(pluginInstance -> !pluginInstance.getPluginName().endsWith("foo"))
                .collect(Collectors.toList());


        if(pluginName!=null && !pluginName.equals("")){
            pluginInstanceByType = pluginInstanceByType.stream()
                    .filter(pluginInstance -> pluginInstance.getPluginName().contains(pluginName))
                    .collect(Collectors.toList());
        }

        // 分页逻辑
        pageNum = Math.max(pageNum, 1);
        pageSize = Math.max(pageSize, 1);
        int total = pluginInstanceByType.size(); // 总记录数
        int start = (pageNum - 1) * pageSize; // 起始位置
        if (start >= total) {
            Pageable pageable = PageRequest.of(pageNum - 1, pageSize);
            return ResponseResult.success(new PageImpl<>(Collections.emptyList(), pageable, total));
        }

        int end = Math.min(start + pageSize, total); // 结束位置
        List<PluginInstance> pageData = pluginInstanceByType.subList(start, end);

        Pageable pageable = PageRequest.of(pageNum - 1, pageSize);

        return ResponseResult.success(new PageImpl<>(pageData,pageable,total));
    }


    /**
     * 1.根据gaeaactor获取json数据，
     * 2.写一个接口，根据pluginType参数查询对应的pluginInstances
     * 2.1查询json数据
     * 3.将查询出来的json数据，pluginSettings 下所有的字段整合为一个数据结构 有值的可以赋值，没有值的置空
     * 4.然后前端传进来一个pluginType参数用于检查json数据的中pluginType的值是否相等，相等的话把该pluginSettings
     *
     * @param pluginType 插件类型
     * @return 不同插件类型的插件列表
     */
    @ApiOperation("根据pluginType和PluginName查询到对应的pluginInstances返回给前端")
    @GetMapping("getPluginByTypeAndName")
    public ResponseResult getPluginByTypeAndName(
            @RequestParam @ApiParam("前端传来的pluginType") String pluginType,
            @RequestParam @ApiParam("pluginName") String pluginName

    ) {
        PluginListFetchResult fetchResult = fetchPluginList();
        if (!fetchResult.success()) {
            return ResponseResult.error(fetchResult.errorMessage);
        }

        for (Plugin plugin : fetchResult.pluginList.getPlugins()) {
            if (plugin == null || plugin.getPluginType() == null || !plugin.getPluginType().equals(pluginType)) {
                continue;
            }
            List<PluginInstance> pluginInstances = plugin.getPluginInstances();
            if (pluginInstances == null) {
                continue;
            }
            for (PluginInstance pluginInstance : pluginInstances) {
                if (pluginInstance == null || pluginInstance.getPluginName() == null || !pluginInstance.getPluginName().equals(pluginName)) {
                    continue;
                }
                PluginSettings pluginSettings = parsePluginSettings(pluginInstance);
                if (pluginSettings != null) {
                    pluginInstance.setPluginObjectSetting(pluginSettings);
                }
                return ResponseResult.success(pluginInstance);
            }
        }
        return ResponseResult.none(null);
    }

    private PluginListFetchResult fetchPluginList() {
        String responseBody;

        try {
            responseBody = HttpClient.linkGaeactor(null, commonUtil.getPlugins, "GET");
        } catch (Exception e) {
            log.warn("Failed to connect to gaeactor plugin endpoint {}", commonUtil.getPlugins, e);
            return PluginListFetchResult.error("连接Gaeactor获取插件失败");
        }

        if (responseBody == null || responseBody.trim().isEmpty()) {
            log.warn("Empty plugin list response from {}", commonUtil.getPlugins);
            return PluginListFetchResult.error("获取插件列表失败");
        }

        try {
            mapper.configure(MapperFeature.ACCEPT_CASE_INSENSITIVE_PROPERTIES, true);
            PluginList pluginList = mapper.readValue(responseBody, PluginList.class);
            if (pluginList == null || pluginList.getPlugins() == null) {
                log.warn("Invalid plugin list payload from {}: missing plugins field", commonUtil.getPlugins);
                return PluginListFetchResult.error("解析插件列表失败");
            }
            return PluginListFetchResult.success(pluginList);
        } catch (JsonProcessingException e) {
            log.warn("Failed to parse plugin list payload from {}", commonUtil.getPlugins, e);
            return PluginListFetchResult.error("解析插件列表失败");
        }
    }

    private PluginSettings parsePluginSettings(PluginInstance pluginInstance) {
        String pluginSettingsRaw = pluginInstance.getPluginSettings();
        if (pluginSettingsRaw == null || pluginSettingsRaw.trim().isEmpty()) {
            return null;
        }

        try {
            return mapper.readValue(pluginSettingsRaw, PluginSettings.class);
        } catch (JsonProcessingException e) {
            log.warn("Skipping invalid pluginSettings for plugin {}", pluginInstance.getPluginName(), e);
            return null;
        }
    }

    private static final class PluginListFetchResult {
        private final PluginList pluginList;
        private final String errorMessage;

        private PluginListFetchResult(PluginList pluginList, String errorMessage) {
            this.pluginList = pluginList;
            this.errorMessage = errorMessage;
        }

        private static PluginListFetchResult success(PluginList pluginList) {
            return new PluginListFetchResult(pluginList, null);
        }

        private static PluginListFetchResult error(String errorMessage) {
            return new PluginListFetchResult(null, errorMessage);
        }

        private boolean success() {
            return pluginList != null;
        }
    }


    /**
     * 上传插件
     *
     * @return
     */
    @PostMapping("/inputPlugin")
    public ResponseResult inputPlugin(@RequestPart("pluginFile") MultipartFile pluginFile,
                                      @RequestPart("jsonFile") MultipartFile jsonFile,
                                      @RequestParam("pluginType") String pluginType) {
        //获取ddl文件的保存路径
        String ddlPath = commonUtil.ddlPath;

        String path = ddlPath + File.separator + pluginType + File.separator + "plugins";

        Path directoryPath = Paths.get(path);
        try {
            Files.createDirectories(directoryPath);
        } catch (IOException e) {
            e.printStackTrace();
            return ResponseResult.warn("创建目录异常：" + e.getMessage());
        }


        try {
            // 检查文件是否为空
            if (pluginFile.isEmpty() || jsonFile.isEmpty()) {
                return ResponseResult.notFound("有文件为空");
            }
            if (pluginType == null || pluginType.isEmpty()) {
                return ResponseResult.notFound("插件类型为空");
            }
            // 保存DlL文件
            Path dllFilePath = directoryPath.resolve(pluginFile.getOriginalFilename());
            pluginFile.transferTo(dllFilePath.toFile());

            // 保存JSON文件
            Path jsonFilePath = directoryPath.resolve(jsonFile.getOriginalFilename());
            jsonFile.transferTo(jsonFilePath.toFile());
            // 解析json文件
            return ResponseResult.success("Files uploaded successfully");
        } catch (IOException e) {
            e.printStackTrace();
            return ResponseResult.warn("dll文件保存异常");
        }
    }


}
