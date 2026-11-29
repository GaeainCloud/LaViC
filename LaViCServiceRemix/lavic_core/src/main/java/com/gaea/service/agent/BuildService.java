package com.gaea.service.agent;

import com.gaea.build.BuildAgent;
import org.springframework.data.domain.Page;
import org.springframework.http.ResponseEntity;

import java.io.IOException;
import java.util.List;

/**
 * BuildService
 * <p>
 * @author LRR
 * @since 2026/1/29
 */
public interface BuildService {
    /**
     * 新增建筑模型
     */
    BuildAgent saveBuild(BuildAgent build, String userId);

    /**
     * 更新建筑模型
     */
    BuildAgent updateBuild(BuildAgent build, String userId);

    /**
     * 删除建筑模型
     */
    boolean deleteBuild(String id, String userId);

    /**
     * 根据ID查询建筑模型
     */
    BuildAgent getBuildById(String id);

    /**
     * 查询建筑模型列表
     */
    Page<BuildAgent> selectAllBuild(String pageNum, String pageSize, String modelName, String createdById);

    /**
     * 导出建筑模型
     */
    ResponseEntity exportBuild(List<String> buildIds, String userId);

    /**
     * 导入LaViC环境模型
     */
    List<BuildAgent> importBuild(String unzipUrl, String userId) throws IOException;

    /**
     * 判断是否为本人创建的
     */
    boolean isAccess(BuildAgent build, String userId);
}

