package com.gaea.controller.agent;

import com.gaea.build.BuildAgent;
import com.gaea.cmo.exception.BusinessException;
import com.gaea.cmo.exception.ErrorCode;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.cmo.util.ZipUtil;
import com.gaea.service.agent.BuildService;
import com.gaea.util.DirectoryUtil;
import com.gaea.util.ExportUtil;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.multipart.MultipartFile;

import java.io.IOException;
import java.io.InputStream;
import java.nio.file.StandardCopyOption;
import java.nio.file.Paths;
import java.nio.file.Path;
import java.nio.file.Files;
import java.util.List;

/**
 * BuildController
 * <p>
 * @author LRR
 * @since 2026/1/29
 */
@RestController
@Controller("build")
@Api(description = "建筑管理", tags = "建筑管理")
public class BuildController {
    private static final Logger log = LoggerFactory.getLogger(BuildController.class);

    @Autowired
    private BuildService buildService;

    @Autowired
    private ExportUtil exportUtil;

    @Autowired
    private DirectoryUtil directoryUtil;

    /**
     * 新增建筑模型
     */
    @PostMapping("saveBuild")
    @ApiOperation("新增建筑模型")
    public ResponseResult saveBuild(
            @RequestBody @ApiParam("建筑模型对象") BuildAgent build,
            @RequestHeader("X-UserId") String userId) {
        System.out.println(userId);
        BuildAgent  features = buildService.saveBuild(build, userId);
        // 未匹配到对应位置的建筑空
        if (features == null) {
            return ResponseResult.notFound("未找到对应位置的建筑");
        }
        return ResponseResult.success(features);
    }

    /**
     * 更新建筑模型
     */
    @PostMapping("updateBuild")
    @ApiOperation("更新建筑模型")
    public ResponseResult updateBuild(
            @RequestBody @ApiParam("建筑模型对象") BuildAgent build,
            @RequestHeader("X-UserId") String userId) {
        if (build.getBuildAgentKey() == null) {
            return ResponseResult.error("id不能为空");
        }
        BuildAgent updated = buildService.updateBuild(build, userId);
        if (updated == null) {
            return ResponseResult.none("只允许编辑自己创建的模型");
        }
        return ResponseResult.success(updated);
    }

    /**
     * 删除建筑模型
     */
    @PostMapping("deleteBuildById")
    @ApiOperation("删除建筑模型")
    public ResponseResult deleteBuildById(
            @RequestParam @ApiParam("建筑模型id") String id,
            @RequestHeader("X-UserId") String userId) {
        boolean deleted = buildService.deleteBuild(id, userId);
        if (!deleted) {
            return ResponseResult.none("只允许删除自己创建的模型");
        }
        return ResponseResult.success("删除成功");
    }

    /**
     * 根据ID查询建筑模型
     */
    @GetMapping("getBuildById")
    @ApiOperation("查询建筑模型详情")
    public ResponseResult getBuildById(
            @RequestParam @ApiParam("建筑模型id") String id) {
        BuildAgent build = buildService.getBuildById(id);
        if (build == null) {
            return ResponseResult.notFound("暂无数据或无权限");
        }
        return ResponseResult.success(build);
    }

    /**
     * 查询建筑模型列表
     */
    @GetMapping("getAllBuild")
    @ApiOperation("查询建筑模型列表")
    public ResponseResult getAllBuild(
            @RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") String pageSize,
            @RequestParam(required = false, defaultValue = "") @ApiParam("模型名称") String modelName,
            @RequestParam(required = false, defaultValue = "") @ApiParam("人员id") String createdById) {
        Page<BuildAgent> page = buildService.selectAllBuild(pageNum, pageSize, modelName, createdById);
        return ResponseResult.success(page);
    }



    /**
     * 导出建筑模型
     */
    @PostMapping("exportBuild")
    @ApiOperation("导出建筑模型")
    public ResponseEntity exportBuild(
            @RequestParam @ApiParam("建筑模型id列表") List<String> buildIds,
            @RequestHeader("X-UserId") String userId) {
        for (String id : buildIds) {
            BuildAgent build = buildService.getBuildById(id);
            if (build == null) {
                return ResponseEntity.status(403).build();
            }
        }
        return buildService.exportBuild(buildIds, userId);
    }

    /**
     * 导入LaViC环境模型
     */
    @PostMapping("importBuild")
    @ApiOperation("导入LaViC环境模型")
    public ResponseResult importBuild(
            @RequestBody @ApiParam("环境模型文件") MultipartFile file,
            @RequestHeader("X-UserId") String userId) {
        if (file == null || file.isEmpty()) {
            return ResponseResult.none("上传的文件为空");
        }
        String zipFile = file.getOriginalFilename();
        if (zipFile == null || zipFile.isEmpty()) {
            return ResponseResult.none("上传的文件为空");
        }

        Path repoPath = Paths.get(directoryUtil.agentDir).resolve("build");
        Path sourceFilePath = repoPath.resolve(zipFile);
        Path destDirectoryPath = repoPath.resolve(zipFile.substring(0, zipFile.lastIndexOf('.')));
        try {
            if (sourceFilePath.toFile().exists()) {
                sourceFilePath.toFile().delete();
                exportUtil.deleteFolder(destDirectoryPath.toFile());
            }
            if (!repoPath.toFile().exists()) {
                repoPath.toFile().mkdirs();
            }

            try (InputStream inputStream = file.getInputStream()) {
                Files.copy(inputStream, sourceFilePath, StandardCopyOption.REPLACE_EXISTING);
                if (zipFile.toLowerCase().endsWith(".zip")) {
                    ZipUtil.unzipWithDirectories(sourceFilePath.toString(), destDirectoryPath.toString());
                } else {
                    if (!destDirectoryPath.toFile().exists()) {
                        destDirectoryPath.toFile().mkdirs();
                    }
                    Files.copy(sourceFilePath, destDirectoryPath.resolve(zipFile), StandardCopyOption.REPLACE_EXISTING);
                }
            }

            List<BuildAgent> build = buildService.importBuild(destDirectoryPath.toString(), userId);
            return ResponseResult.success(build);
        } catch (IOException e) {
            log.error("Failed to import build model, userId={}, file={}", userId, zipFile, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "环境模型导入失败", e);
        } finally {
            sourceFilePath.toFile().delete();
            exportUtil.deleteFolder(destDirectoryPath.toFile());
        }
    }

    /**
     * 导入外部GIS建筑模型
     */
    @PostMapping("importGeoJsonBuild")
    @ApiOperation("导入外部GIS建筑模型")
    public ResponseResult importGeoJsonBuild(
            @RequestBody @ApiParam("GeoJSON文件") MultipartFile file,
            @RequestHeader("X-UserId") String userId) {
        if (file == null || file.isEmpty()) {
            return ResponseResult.none("上传的文件为空");
        }
        String fileName = file.getOriginalFilename();
        if (fileName == null || fileName.isEmpty()) {
            return ResponseResult.none("上传的文件为空");
        }

        Path repoPath = Paths.get(directoryUtil.agentDir).resolve("build");
        Path sourceFilePath = repoPath.resolve(fileName);
        Path destDirectoryPath = repoPath.resolve(fileName.substring(0, fileName.lastIndexOf('.')));
        try {
            if (sourceFilePath.toFile().exists()) {
                sourceFilePath.toFile().delete();
                exportUtil.deleteFolder(destDirectoryPath.toFile());
            }
            if (!repoPath.toFile().exists()) {
                repoPath.toFile().mkdirs();
            }

            try (InputStream inputStream = file.getInputStream()) {
                Files.copy(inputStream, sourceFilePath, StandardCopyOption.REPLACE_EXISTING);
                if (fileName.toLowerCase().endsWith(".zip")) {
                    ZipUtil.unzipWithDirectories(sourceFilePath.toString(), destDirectoryPath.toString());
                } else {
                    if (!destDirectoryPath.toFile().exists()) {
                        destDirectoryPath.toFile().mkdirs();
                    }
                    Files.copy(sourceFilePath, destDirectoryPath.resolve(fileName), StandardCopyOption.REPLACE_EXISTING);
                }
            }

            List<BuildAgent> build = buildService.importBuild(destDirectoryPath.toString(), userId);
            return ResponseResult.success(build);
        } catch (IOException e) {
            log.error("Failed to import geojson build model, userId={}, file={}", userId, fileName, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "GeoJSON导入失败", e);
        } finally {
            sourceFilePath.toFile().delete();
            exportUtil.deleteFolder(destDirectoryPath.toFile());
        }
    }
}
