package com.gaea.util;

import cn.hutool.json.JSONArray;
import cn.hutool.json.JSONObject;
import lombok.Data;
import okhttp3.*;
import org.eclipse.jgit.api.Git;
import org.eclipse.jgit.api.PullResult;
import org.eclipse.jgit.api.RemoteListCommand;
import org.eclipse.jgit.api.Status;
import org.eclipse.jgit.api.errors.GitAPIException;
import org.eclipse.jgit.lib.Repository;
import org.eclipse.jgit.lib.StoredConfig;
import org.eclipse.jgit.storage.file.FileRepositoryBuilder;
import org.eclipse.jgit.transport.URIish;
import org.eclipse.jgit.transport.UsernamePasswordCredentialsProvider;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

import java.io.*;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.Date;

/**
 * The type Git lab util.
 */
@Component
@Data
public class GitLabUtil {
    @Value("${gitlab.url}")
    private String gitLabUrl;
    @Value("${gitlab.accessToken}")
    private String accessToken;
    @Value("${gitlab.localPath}")
    private String localPath;


    /**
     * Gets local repo.
     *
     * @return the local repo
     */
    public String getLocalRepo() {
        return localPath;
    }

    /**
     * *创建仓库
     *
     * @param projectName the project name
     * @param projectPath the project path
     * @param token       the token
     * @param username    the username
     * @return the json object
     */
    public JSONObject createProject(String projectName, String projectPath, String token, String username) {

        try {
            URL url = new URL(gitLabUrl + "api/v4/projects");
            HttpURLConnection conn = (HttpURLConnection) url.openConnection();
            conn.setRequestMethod("POST");
            conn.setRequestProperty("Content-Type", "application/json");
            conn.setRequestProperty("Authorization", "Bearer " + token);
            conn.setDoOutput(true);

            String jsonInputString = "{\"name\": \"" + projectName + "\", \"path\": \"" + projectPath + "\"}";

            try (OutputStream os = conn.getOutputStream()) {
                byte[] input = jsonInputString.getBytes("utf-8");
                os.write(input, 0, input.length);
            }

            StringBuilder response = new StringBuilder();
            try (BufferedReader br = new BufferedReader(
                    new InputStreamReader(conn.getInputStream(), "utf-8"))) {
                String responseLine = null;
                while ((responseLine = br.readLine()) != null) {
                    response.append(responseLine.trim());
                }
            }

            conn.disconnect();

            // Parse JSON response
            JSONObject jsonResponse = new JSONObject(response.toString());
            String projectId = jsonResponse.getStr("id");


            //创建项目后立马创建一个默认的保护分支
            createDefaultBranch(projectId, token);

            //创建一个用户名为分支名的分支
            createBranch(projectId, username, token);

            return jsonResponse;

        } catch (IOException e) {
            e.printStackTrace();
        }
        return null;
    }

    /**
     * * 将某个项目拉进某个用户组中
     *
     * @param projectId the project id
     * @param groupId   the group id
     * @throws IOException
     */
    public void addProjectToGroup(String projectId, String groupId) {
        try {
            URL url = new URL(gitLabUrl + "api/v4/projects/" + projectId + "/share");
            HttpURLConnection conn = (HttpURLConnection) url.openConnection();

            // Set the request method and headers
            conn.setRequestMethod("POST");
            conn.setRequestProperty("Authorization", "Bearer " + accessToken);
            conn.setRequestProperty("Content-Type", "application/json");
            conn.setDoOutput(true);

            // Construct JSON data for the request body
            String jsonInputString = "{\"group_id\": " + groupId + ", \"group_access\": 30}"; // group_access can be adjusted as needed

            // Send the request
            try (OutputStream os = conn.getOutputStream()) {
                byte[] input = jsonInputString.getBytes("utf-8");
                os.write(input, 0, input.length);
            }

            // Handle the response
            int responseCode = conn.getResponseCode();
            if (responseCode == HttpURLConnection.HTTP_CREATED) {
                System.out.println("Group access granted to project successfully");
            } else {
                System.out.println("Failed to grant group access to project. HTTP error code: " + responseCode);
                // Print response message for debugging
                try (BufferedReader br = new BufferedReader(new InputStreamReader(conn.getErrorStream(), "utf-8"))) {
                    String responseLine = null;
                    while ((responseLine = br.readLine()) != null) {
                        System.out.println(responseLine);
                    }
                }
            }
        } catch (IOException e) {
            e.printStackTrace();
        }
    }

    /**
     * * 获取所有仓库
     */
    public static void getAllProject() {

        String gitLabUrl = System.getenv().getOrDefault("GITLAB_URL", "http://127.0.0.1:8928/");

        String accessToken = System.getenv("GITLAB_TOKEN");
        if (accessToken == null || accessToken.trim().isEmpty()) {
            throw new IllegalStateException("GITLAB_TOKEN is required to list GitLab projects");
        }

        try {
            URL url = new URL(gitLabUrl + "api/v4/projects");
            HttpURLConnection conn = (HttpURLConnection) url.openConnection();
            conn.setRequestMethod("GET");
            conn.setRequestProperty("Authorization", "Bearer " + accessToken);

            BufferedReader reader = new BufferedReader(new InputStreamReader(conn.getInputStream()));
            StringBuilder response = new StringBuilder();
            String line;

            while ((line = reader.readLine()) != null) {
                response.append(line);
            }
            System.out.println(response);
            reader.close();


            conn.disconnect();
        } catch (IOException e) {
            e.printStackTrace();
        }
    }


    /**
     * 判断是否存在该AgentKey的远程仓库
     *
     * @param agentKey the agent key
     * @return the json object
     */
    public JSONObject isExistRemote(String agentKey) {
        try {
            URL url = new URL(gitLabUrl + "api/v4/projects");
            HttpURLConnection conn = (HttpURLConnection) url.openConnection();
            conn.setRequestMethod("GET");
            conn.setRequestProperty("Authorization", "Bearer " + accessToken);

            BufferedReader reader = new BufferedReader(new InputStreamReader(conn.getInputStream()));
            StringBuilder response = new StringBuilder();
            String line;

            while ((line = reader.readLine()) != null) {
                response.append(line);
            }
            reader.close();

            JSONArray jsonArray = new JSONArray(response.toString());
            // 遍历 JSONArray
            for (int i = 0; i < jsonArray.size(); i++) {
                JSONObject obj = jsonArray.getJSONObject(i);
                String name = obj.getStr("name");
                if (agentKey.equals(name)) {
                    return obj;
                }
            }
            conn.disconnect();
            return null;
        } catch (IOException e) {
            e.printStackTrace();
        }
        return null;
    }


    /**
     * 将本地仓库中的文件推送到远程仓库
     *
     * @param localRepoPath the local repo path
     * @param username      the username
     * @param password      the password
     * @param remoteUrl     the remote url
     * @return string
     */
    public String pushFileToGitLab(String localRepoPath, String username, String password, String remoteUrl) {
        File repoDir = new File(localRepoPath + File.separator + ".git");
        try {
            Git git = Git.open(repoDir);
            // 检查分支是否存在
            try {
                git.checkout().setName(username).call();
            } catch (GitAPIException e) {
                git.checkout()
                        .setCreateBranch(true)
                        .setName(username)
                        .setStartPoint("main")
                        .call();
            }

            Repository repository = git.getRepository();

            StoredConfig config = git.getRepository().getConfig();


            //获取未提交的信息
            Status status = git.status().call();

            // 打印未跟踪的文件
            status.getUntracked().forEach(file -> System.out.println("Untracked: " + file));

            // 打印已修改但未暂存的文件
            status.getModified().forEach(file -> System.out.println("Modified: " + file));

            // 添加修改后的文件到仓库
            git.add().addFilepattern(".").call();

            //提交更改
            git.commit().setMessage("commit agent" + new Date()).call();


            // 添加远程仓库
            git.remoteAdd().setName("origin").setUri(new URIish(remoteUrl)).call();

            // 推送到远程仓库
            UsernamePasswordCredentialsProvider credentialsProvider = new UsernamePasswordCredentialsProvider(username, password);
            git.push()
                    .setRemote("origin")  //设置远程仓库分支
                    .setCredentialsProvider(credentialsProvider)
                    .call();


            // 获取最新提交的哈希值
//            ObjectId lastCommitId = repo.resolve("HEAD");
//            String lastCommitHash = lastCommitId.getName();
//            System.out.println(lastCommitHash);

            return "";

        } catch (Exception e) {
            System.err.println("报错");
            e.printStackTrace();
        }
        return null;
    }


    /**
     * 判断本地仓库是否存在
     *
     * @param path the path
     * @return boolean
     */
    public boolean isGitRepository(String path) {
        FileRepositoryBuilder builder = new FileRepositoryBuilder();
        try {
            builder.setGitDir(new File(path + File.separator + ".git"));
            Repository repository = builder.readEnvironment().findGitDir().build();
            return repository.getObjectDatabase().exists();
        } catch (IOException e) {
            return false; // 无法读取.git目录，视为非Git仓库
        }
    }


    /**
     * 从指定分支拉取文件
     *
     * @param localRepoPath the local repo path
     * @param username      the username
     * @param password      the password
     * @param branchName    the branch name
     * @return boolean
     */
    public static boolean pullFile(String localRepoPath, String username, String password,String branchName) {
        File repoDir = new File(localRepoPath + File.separator + ".git");

        try {
            Git git = Git.open(repoDir);
            UsernamePasswordCredentialsProvider credentialsProvider = new UsernamePasswordCredentialsProvider(username, password);
            // 拉取远程仓库到本地
            PullResult call = null;
            if(branchName!=null){
                 call = git.pull()
                        .setRemote("origin")
                        .setCredentialsProvider(credentialsProvider)
                        .setRemoteBranchName(branchName)
                        .call();
            }else{
                 call = git.pull()
                        .setRemote("origin")
                        .setCredentialsProvider(credentialsProvider)
                        .setRemoteBranchName("main")
                        .call();
            }

            return call.isSuccessful();
        } catch (Exception e) {
            e.printStackTrace();
        }
        return false;
    }


    /**
     * 克隆仓库到本地
     *
     * @param localRepoPath the local repo path
     * @param remoteRepoUrl the remote repo url
     * @param username      the username
     * @param password      the password
     * @return boolean
     */
    public boolean cloneFile(String localRepoPath, String remoteRepoUrl, String username, String password) {
//        String localRepoPath = localPath + "/" + agentKey;

        System.out.println("克隆仓库");
        try {
            UsernamePasswordCredentialsProvider credentialsProvider = new UsernamePasswordCredentialsProvider(username, password);
            // 克隆远程仓库到本地
            Git call = Git.cloneRepository()
                    .setCredentialsProvider(credentialsProvider)
                    .setURI(remoteRepoUrl)
                    .setDirectory(new File(localRepoPath))
                    .call();

            System.out.println("Repository cloned successfully to " + localRepoPath);
            RemoteListCommand remoteListCommand = call.remoteList();
            return true;
        } catch (Exception e) {
            System.out.println("仓库不存在");
            e.printStackTrace();
            return false;
        }
    }


    /**
     * 获取远程仓库地址
     *
     * @param localPath the local path
     * @return remote url
     */
    public String getRemoteUrl(String localPath) {
        String repositoryPath = localPath + "/.git"; // 替换成你本地仓库的路径

        FileRepositoryBuilder builder = new FileRepositoryBuilder();
        Repository repository = null;
        try {
            repository = builder.setGitDir(new File(repositoryPath))
                    .readEnvironment()
                    .findGitDir()
                    .build();
        } catch (IOException e) {
            e.printStackTrace();
        }

        // 获取远程仓库的 HTTP 路径
        String remoteUrl = repository.getConfig().getString("remote", "origin", "url");

        repository.close();

        return remoteUrl;
    }


    /**
     * 创建保护分支  默认main
     *
     * @param projectId the project id
     * @param token     the token
     */
    public void createDefaultBranch(String projectId, String token) {
        String labUrl = gitLabUrl + "api/v4/projects/" + projectId + "/protected_branches";
        String branchName = "main"; // 受保护分支的名称
        int pushAccessLevel = 30; // 推送访问级别
        int mergeAccessLevel = 30; // 合并访问级别
        int unprotectAccessLevel = 40; // 解除保护的访问级别

        try {
            URL url = new URL(labUrl);
            HttpURLConnection conn = (HttpURLConnection) url.openConnection();

            // 设置请求方法为POST
            conn.setRequestMethod("POST");
            // 设置请求头
            conn.setRequestProperty("PRIVATE-TOKEN", token);
            // 启用输出
            conn.setDoOutput(true);

            // 创建请求体
            String params = String.format(
                    "name=%s&push_access_level=%d&merge_access_level=%d&unprotect_access_level=%d",
                    branchName, pushAccessLevel, mergeAccessLevel, unprotectAccessLevel
            );


            try (OutputStream os = conn.getOutputStream()) {
                byte[] input = params.getBytes(StandardCharsets.UTF_8);
                os.write(input, 0, input.length);
            }

            // 获取响应码
            int responseCode = conn.getResponseCode();
            System.out.println("创建默认分支  MsgResponse Code: " + responseCode);

        } catch (Exception e) {
            e.printStackTrace();
        }
    }


    /**
     * 创建普通分支
     *
     * @param projectId  the project id
     * @param branchName the branch name
     * @param token      the token
     */
    public void createBranch(String projectId, String branchName, String token) {
        String labUrl = gitLabUrl + "api/v4/projects/" + projectId + "/repository/branches";
        String ref = "main"; // 基于哪个现有分支创建新分支

        try {
            URL url = new URL(labUrl);
            HttpURLConnection conn = (HttpURLConnection) url.openConnection();

            // 设置请求方法为POST
            conn.setRequestMethod("POST");
            // 设置请求头
            conn.setRequestProperty("PRIVATE-TOKEN", token);
            // 设置内容类型
            conn.setRequestProperty("Content-Type", "application/json");
            // 启用输出
            conn.setDoOutput(true);

            // 构建请求体
            String jsonInputString = "{\"branch\": \"" + branchName + "\", \"ref\": \"" + ref + "\"}";

            // 写入请求体
            try (OutputStream os = conn.getOutputStream()) {
                byte[] input = jsonInputString.getBytes("utf-8");
                os.write(input, 0, input.length);
            }

            // 获取响应码
            int responseCode = conn.getResponseCode();
            System.out.println("POST MsgResponse Code :: " + responseCode);

            if (responseCode == HttpURLConnection.HTTP_OK || responseCode == HttpURLConnection.HTTP_CREATED) { // success
                System.out.println("创建默认用户名分支成功");
            } else {
                System.out.println("创建默认用户名分支失败");
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
    }


    /**
     * 创建合并请求
     * 将指定分支合并到main分支
     *
     * @param projectId    the project id
     * @param sourceBranch the source branch
     * @param token        the token
     * @param targetBranch the target branch
     */
    public void mergeRequest(String projectId, String sourceBranch, String token, String targetBranch) {
        String mergeRequestTitle = "Agent修改合并"; // 合并请求的标题

        // 创建JSON请求体
        String json = String.format("{\"source_branch\":\"%s\", \"target_branch\":\"%s\", \"title\":\"%s\"}",
                sourceBranch, targetBranch, mergeRequestTitle);

        // 创建请求体对象
        RequestBody body = RequestBody.create(json, MediaType.get("application/json; charset=utf-8"));

        // 创建请求对象
        Request request = new Request.Builder()
                .url(gitLabUrl + "/api/v4/projects/" + projectId + "/merge_requests")
                .post(body)
                .addHeader("PRIVATE-TOKEN", token)
                .build();

        // 创建OkHttpClient对象
        OkHttpClient client = new OkHttpClient();

        // 执行请求
        client.newCall(request).enqueue(new Callback() {
            @Override
            public void onFailure(Call call, IOException e) {
                e.printStackTrace();
            }

            @Override
            public void onResponse(Call call, Response response) throws IOException {
                if (response.isSuccessful()) {
                    System.out.println("Merge request created successfully!");
                    System.out.println(response.body().string());
                } else {
                    System.out.println("Error creating merge request: " + response.code());
                    System.out.println(response.body().string());
                }
            }
        });
    }
}
