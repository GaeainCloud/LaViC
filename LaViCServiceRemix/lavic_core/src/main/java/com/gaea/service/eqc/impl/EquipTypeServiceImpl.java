package com.gaea.service.eqc.impl;

import cn.hutool.json.JSONObject;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.eqc.EquipInfo;
import com.gaea.eqc.pojo.EquipType;
import com.gaea.eqc.pojo.EquipUsage;
import com.gaea.eqc.pojo.InstallPosition;
import com.gaea.service.eqc.EquipTypeService;
import com.gaea.service.eqc.EquipUsageService;
import com.gaea.service.eqc.InstallPositionService;
import com.gaea.user.pojo.LoginUser;
import com.gaea.util.DirectoryUtil;
import com.gaea.util.ExportUtil;
import com.gaea.util.GitLabUtil;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.io.File;
import java.io.IOException;
import java.util.List;

/**
 * The type Equip type service.
 */
@Service
public class EquipTypeServiceImpl implements EquipTypeService {
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private ExportUtil exportUtil;
    @Autowired
    private DirectoryUtil directoryUtil;
    @Autowired
    private GitLabUtil gitLabUtil;
    @Autowired
    private EquipUsageService equipUsageService;
    @Autowired
    private InstallPositionService installPositionService;

    ObjectMapper mapper =  new ObjectMapper();




    @Override
    public EquipType saveEquipType(EquipType equipType) {
        return mongoTemplate.save(equipType);
    }

    @Override
    public Page<EquipType> getAllEquipType(String pageNum, String pageSize) {

        Pageable pageable  = PageRequest.of(Integer.parseInt(pageNum)-1,Integer.parseInt(pageSize));
        Query query = new Query().with(pageable);
        List<EquipType> equipTypes = mongoTemplate.find(query, EquipType.class);
        // 查询总记录数
        long total = mongoTemplate.count(Query.of(query).limit(-1).skip(-1), EquipType.class);

        return new PageImpl<>(equipTypes, pageable, total);
    }

    @Override
    public EquipType getEquipTypeById(String id) {
        return mongoTemplate.findById(id, EquipType.class);
    }

    @Override
    public boolean deleteEquipType(String ispSig) {
        Query query = new Query(Criteria.where("_id").is(ispSig));
        DeleteResult result = mongoTemplate.remove(query, EquipType.class);
        return result.getDeletedCount()>0;
    }


    @Override
    public EquipInfo publishEquipType(String userId, boolean isMerge) {
        List<EquipType> equipTypes = mongoTemplate.findAll(EquipType.class);
        List<EquipUsage> equipUsages = mongoTemplate.findAll(EquipUsage.class);
        List<InstallPosition> installPositions = mongoTemplate.findAll(InstallPosition.class);
        EquipInfo equipInfo = new EquipInfo();
        equipInfo.setEquipTypes(equipTypes);
        equipInfo.setEquipUsages(equipUsages);
        equipInfo.setInstallPositions(installPositions);


        //获取本地仓库地址
        String localRepo = gitLabUtil.getLocalRepo() + "equipInfo";
        // 创建 File 对象
        File directory = new File(localRepo);

        // 检查目录是否存在，如果不存在则创建
        if (!directory.exists()) {
            directory.mkdirs(); // 创建多级目录
        }


        //获取用户名和密码
        LoginUser loginUser = getLoginUser(userId);
        String username = loginUser.getUsername();
        String token = loginUser.getGitLabToken();

        //判断远程仓库和本地仓库是否存在如果不存在则创建
        String projectUrl = "";
        String projectId = "";
        JSONObject existRemote = gitLabUtil.isExistRemote("equipInfo");

        if (existRemote == null) {
            JSONObject project = gitLabUtil.createProject("equipInfo", "equipInfo", token, loginUser.getUsername());
            projectId = project.getStr("id");
            projectUrl = gitLabUtil.getGitLabUrl() + username + "/" + "equipInfo.git";
            System.out.println(gitLabUtil.isGitRepository(localRepo));
        }else{
            projectId = existRemote.getStr("id");
            projectUrl = gitLabUtil.getRemoteUrl(localRepo);
        }

        if (!gitLabUtil.isGitRepository(localRepo)) {
            gitLabUtil.cloneFile(localRepo, projectUrl, username, token);
        }

        //导出AgentJson到指定文件并获取本地仓库
        exportUtil.convertEquipToFile(directoryUtil.agentDir,equipInfo);

        //将本地AgentJson推到云上
        String commitHash = gitLabUtil.pushFileToGitLab(localRepo, username, token, projectUrl);

        //推送之后同时建立和并请求
        if (isMerge) {
            System.out.println(projectId);
            gitLabUtil.mergeRequest(projectId, username, token, "main");
            gitLabUtil.mergeRequest(projectId, "main", token, username);
        }

        return equipInfo;
    }

    private LoginUser getLoginUser(String userId) {
        return mongoTemplate.findById(userId, LoginUser.class);
    }

    @Override
    public EquipInfo subscribeEquipType(String userId) {
        //获取本地仓库地址
        String localRepo = gitLabUtil.getLocalRepo() + "equipInfo";
        // 创建 File 对象
        File directory = new File(localRepo);

        // 检查目录是否存在，如果不存在则创建
        if (!directory.exists()) {
            directory.mkdirs(); // 创建多级目录
        }


        //获取用户名和密码
        LoginUser  loginUser = getLoginUser(userId);
        String username = loginUser.getUsername();
        String token = loginUser.getGitLabToken();

        //判断远程仓库和本地仓库是否存在如果不存在则创建
        String projectUrl = "";
        JSONObject existRemote = gitLabUtil.isExistRemote("equipInfo");

        if (existRemote == null) {
            gitLabUtil.createProject("equipInfo", "equipInfo", token, loginUser.getUsername());
            projectUrl = gitLabUtil.getGitLabUrl() + username + "/" + "equipInfo.git";
            System.out.println(gitLabUtil.isGitRepository(localRepo));
        }else{
            projectUrl = gitLabUtil.getRemoteUrl(localRepo);
        }

        if (!gitLabUtil.isGitRepository(localRepo)) {
            gitLabUtil.cloneFile(localRepo, projectUrl, username, token);
        }


        boolean isSuccess = gitLabUtil.pullFile(localRepo, username, token,username);

        try {
            if (isSuccess) {
                File file = new File(localRepo + File.separator + "equipInfo.json");
                if (!file.exists()) {
                    return null;
                }
                EquipInfo equipInfo = mapper.readValue(file, EquipInfo.class);

                List<EquipType> equipTypes = equipInfo.getEquipTypes();
                for (EquipType equipType : equipTypes) {
                    mongoTemplate.save(equipType);
                }
                
                List<EquipUsage> equipUsages = equipInfo.getEquipUsages();
                for (EquipUsage equipUsage : equipUsages) {
                    equipUsageService.saveEquipUsage(equipUsage);
                }

                List<InstallPosition> installPositions = equipInfo.getInstallPositions();
                for (InstallPosition installPosition : installPositions) {
                    installPositionService.saveInstallPosition(installPosition);
                }
                return equipInfo;
            } else {
                return null;
            }
        } catch (IOException e) {
            throw new RuntimeException(e);
        }
    }
}
