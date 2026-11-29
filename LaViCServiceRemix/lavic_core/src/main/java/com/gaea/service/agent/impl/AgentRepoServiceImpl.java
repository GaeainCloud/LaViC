package com.gaea.service.agent.impl;

import cn.hutool.json.JSONObject;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.agent.pojo.Agent;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.agent.AgentRepoService;
import com.gaea.service.agent.AgentService;
import com.gaea.service.agent.TenantAgentService;
import com.gaea.user.pojo.LoginUser;
import com.gaea.user.pojo.Tenant;
import com.gaea.user.pojo.TenantAgent;
import com.gaea.util.CenterUtil;
import com.gaea.util.DirectoryUtil;
import com.gaea.util.ExportUtil;
import com.gaea.util.GitLabUtil;
import com.jayway.jsonpath.Criteria;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.stereotype.Service;

import javax.management.Query;
import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;

/**
 * The type Agent repo service.
 */
@Service
public class AgentRepoServiceImpl implements AgentRepoService {
    @Autowired
    private ExportUtil exportUtil;
    @Autowired
    private AgentService agentService;
    @Autowired
    private GitLabUtil gitLabUtil;
    @Autowired
    private DirectoryUtil directoryUtil;

    @Autowired
    private MongoTemplate mongoTemplate;

    ObjectMapper mapper = new ObjectMapper();



    /**
     * 获取当前登录的用户
     *
     * @param userId
     * @return
     */
    public LoginUser getLoginUser(String userId) {
        try {
            return mongoTemplate.findById(userId, LoginUser.class);
        } catch (IllegalArgumentException e) {
            e.printStackTrace();
            return null;
        }
    }


    @Override
    public String pushAgent(String agentKey, String userId, boolean isMerge) {
        Agent agent = agentService.getAgent(agentKey);

        //获取本地仓库地址
        String localRepo = gitLabUtil.getLocalRepo() + agentKey;
        // 创建 File 对象
        File directory = new File(localRepo);

        // 检查目录是否存在，如果不存在则创建
        if (!directory.exists()) {
            directory.mkdirs(); // 创建多级目录
        }

        //获取用户名和密码
        LoginUser loginUser = getLoginUser(userId);
        String gitLabUserId = loginUser.getGitLabUserId();
        if (gitLabUserId == null) {
            return "当前用户未绑定gitlab账号，请联系管理员处理！";
        }
        String username = loginUser.getUsername();
        String token = loginUser.getGitLabToken();

        //判断远程仓库和本地仓库是否存在如果不存在则创建
        String projectUrl = "";
        String projectId = "";
        JSONObject existRemote = gitLabUtil.isExistRemote(agentKey);

        if (existRemote == null) {
            JSONObject project = gitLabUtil.createProject(agentKey, agentKey, token, loginUser.getUsername());
            projectId = project.getStr("id");
            projectUrl = gitLabUtil.getGitLabUrl() + username + "/" + agentKey + ".git";
            List<String> tenantIds = loginUser.getTenantId();
            //将项目设置在创建项目的用户组下
            for (String id : tenantIds) {
                Tenant tenant =  mongoTemplate.findById(id,Tenant.class);
                gitLabUtil.addProjectToGroup(projectId, tenant.getGitLabGroupId());
            }
        } else {
            projectId = existRemote.getStr("id");
            projectUrl = gitLabUtil.getRemoteUrl(localRepo);
        }

        System.out.println(gitLabUtil.isGitRepository(localRepo));
        if (!gitLabUtil.isGitRepository(localRepo)) {
            gitLabUtil.cloneFile(localRepo, projectUrl, username, token);
        }

        //导出AgentJson到指定文件并获取本地仓库
        exportUtil.convertAgentToFile(directoryUtil.agentDir,agent);
        //将本地AgentJson推到云上
        String commitHash = gitLabUtil.pushFileToGitLab(localRepo, username, token, projectUrl);

        //推送之后同时建立和并请求
        if (isMerge) {
            System.out.println(projectId);
            gitLabUtil.mergeRequest(projectId, username, token, "main");
            gitLabUtil.mergeRequest(projectId, "main", token, username);
        }

        return "发布成功";

    }

    @Override
    public String pullAgent(String agentKey, String createUser, String userId) {
        try {
            //获取本地仓库地址
            String localRepo = gitLabUtil.getLocalRepo() + agentKey;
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
            JSONObject existRemote = gitLabUtil.isExistRemote(agentKey);

            if (existRemote == null) {
                JSONObject project = gitLabUtil.createProject(agentKey, agentKey, token, loginUser.getUsername());
                projectId = project.getStr("id");
                projectUrl = gitLabUtil.getGitLabUrl() + createUser + "/" + agentKey + ".git";
                List<String> tenantIds = loginUser.getTenantId();
                //将项目设置在创建项目的用户组下
                for (String id : tenantIds) {
                    Tenant tenant = mongoTemplate.findById(id, Tenant.class);
                    gitLabUtil.addProjectToGroup(projectId, tenant.getGitLabGroupId());
                }
            } else {
                projectUrl = gitLabUtil.getRemoteUrl(localRepo);
            }
            System.out.println(gitLabUtil.isGitRepository(localRepo));
            boolean isSuccess = false;
            if (!gitLabUtil.isGitRepository(localRepo)) {
                 isSuccess = gitLabUtil.cloneFile(localRepo, projectUrl, username, token);
            } else {
                 isSuccess = gitLabUtil.pullFile(localRepo, username, token, username);
            }

            if (isSuccess) {
                File file = new File(localRepo + File.separator + agentKey + ".json");
                if (!file.exists()) {
                    return "该仓库还未推送过任何数据!";
                }
                Agent agent = mapper.readValue(file, Agent.class);
                System.out.println(agent.getAgentName());
                agentService.saveAgent(agent, false, userId);
                return "拉取成功";
            } else {
                return "克隆本地仓库失败/拉取失败！";
            }



        } catch (IOException e) {
            throw new RuntimeException(e);
        }

    }

    @Override
    public List<String> cloneAgent(List<TenantAgent> tenantAgents, String userId) {
        List<String> response = new ArrayList<String>();

        //获取用户名和密码
        LoginUser loginUser = getLoginUser(userId);
        String gitLabUserId = loginUser.getGitLabUserId();
        if (gitLabUserId == null) {
            response.contains("当前用户未绑定gitlab账号，请联系管理员处理！");
            return response;
        }
        String username = loginUser.getUsername();
        String token = loginUser.getGitLabToken();


        try {
            for (TenantAgent tenantAgent : tenantAgents) {
                String agentKey = tenantAgent.getAgentKey();

                JSONObject existRemote = gitLabUtil.isExistRemote(agentKey);
                if (existRemote == null) {
                    response.add(tenantAgent.getAgentName() + "没有远程仓库，未能拉取！");
                    continue;
                }

                String createUser = tenantAgent.getCreateUser();

                //获取本地仓库地址
                String localRepo = gitLabUtil.getLocalRepo() + agentKey;
                String projectUrl = gitLabUtil.getGitLabUrl() + createUser + "/" + agentKey + ".git";

                boolean isSuccess = false;

                if (!gitLabUtil.isGitRepository(localRepo)) {
                     isSuccess = gitLabUtil.cloneFile(localRepo, projectUrl, username, token);
                } else {
                     isSuccess = gitLabUtil.pullFile(localRepo, username, token, null);
                }
                if (isSuccess) {
                    File file = new File(localRepo + File.separator + agentKey + ".json");
                    if (!file.exists()) {
                        response.add(tenantAgent.getAgentName() + "远程仓库为空，未能拉取任何数据！");
                        continue;
                    }
                    Agent agent = mapper.readValue(file, Agent.class);
                    System.out.println(agent.getAgentName());
                    agentService.saveAgent(agent, false, userId);
                }else{
                    response.add(tenantAgent.getAgentName() + "克隆仓库或拉取数据失败");
                }
            }
            return response;

        } catch (Exception e) {
            e.printStackTrace();
            return null;
        }


    }
}
