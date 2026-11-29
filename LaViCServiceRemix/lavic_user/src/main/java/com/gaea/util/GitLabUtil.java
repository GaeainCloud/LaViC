package com.gaea.util;

import cn.hutool.json.JSONObject;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.user.pojo.LoginUser;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.MalformedURLException;
import java.net.ProtocolException;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.time.LocalDate;
import java.time.format.DateTimeFormatter;
import java.util.Arrays;
import java.util.List;
import java.util.Scanner;

/**
 * The type Git lab util.
 */
@Component
public class GitLabUtil {

    @Value("${gitlab.url}")
    private String gitLabUrl;
    @Value("${gitlab.accessToken}")
    private String accessToken;

//    @Value("${gitlab.url}")
//    public static String url;
//    @Value("${gitlab.accessToken}")
//    public static String token ;
//
//
//    @PostConstruct
//    private void init() {
//        gitLabUrl = url;
//        accessToken = token;
//    }


//    public static void main(String[] args) {
//        String gitLabUrl = "http://gitlab.example.com"; // GitLab实例的URL
////        String accessToken = "REPLACE_WITH_GITLAB_ACCESS_TOKEN"; // 你的GitLab访问令牌
//        String accessToken = "REPLACE_WITH_GITLAB_ACCESS_TOKEN"; // 你的GitLab访问令牌
//        String username = "example-user"; // 要创建的新用户的用户名
//        String name = "Example User"; // 新用户的姓名
//        String email = "example@example.com"; // 新用户的邮箱
//        String password = "REPLACE_WITH_USER_PASSWORD"; // 新用户的密码
//
//
//        try {
////            LoginUser user = new LoginUser();
////            user.setUsername("example-user");
////            user.setEmail("example@example.com");
////            user.setPassword("REPLACE_WITH_USER_PASSWORD");
////            user.setName("Example User");
////            addUserToGroup("9", "9");
////            createUser(user);
//
////            deleteUser(8);
////            getAllUsers();
////            CreateTokenExample(4,"LiuRongRong");
//
////            createGroup("test","test");
////            getAllGroups();
////            System.out.println("-----------------------------");
//////            createProject("agent_Data" ,"111");
////            getAllProject();
////            getAllBranches("6");
////            createBranches("6","aaa");
//
//            System.out.println("-----------------------------");
////            pushFile();
//
////            addProjectToGroup("1", "9");
////            setProjectVisibility("1");
////            getAllGroups();
//            String gitTest = createGroupToken("5", "gitTest");
//
//            System.out.println(gitTest);
//
//
//        } catch (Exception e) {
//            e.printStackTrace();
//        }
//    }

    /**
     * * 创建用户
     *
     * @param user the user
     * @return the string
     */
    public String createUser(LoginUser user) {
        System.out.println("创建gitLab用户");
        System.out.println(user);
        String username = user.getUsername();
        String email = user.getEmail();
        String password = user.getPassword();

        // 构建请求体
        String requestBody = String.format("?skip_confirmation=1&reset_password=0&email=%s&username=%s&name=%s&password=%s",
                email, username, username, password);

        // 创建URL对象
        URL url = null;
        HttpURLConnection conn = null;
        try {
            url = new URL(gitLabUrl + "api/v4/users" + requestBody);
            conn = (HttpURLConnection) url.openConnection();

            // 设置请求方法为POST
            conn.setRequestMethod("POST");

            // 设置Authorization头部
            conn.setRequestProperty("Authorization", "Bearer " + accessToken);

            // 启用输出流，并写入请求体数据
            conn.setDoOutput(true);

            int responseCode = conn.getResponseCode();

            if (responseCode == HttpURLConnection.HTTP_CREATED) {
                // 读取响应体数据
                StringBuilder response = new StringBuilder();
                try (BufferedReader br = new BufferedReader(new InputStreamReader(conn.getInputStream(), "utf-8"))) {
                    String responseLine;
                    while ((responseLine = br.readLine()) != null) {
                        response.append(responseLine.trim());
                    }
                }

                // 解析JSON响应
                JSONObject jsonResponse = new JSONObject(response.toString());
                String userId = jsonResponse.getStr("id");

                System.out.println(userId);

                return userId;
            } else {
                System.out.println("创建用户失败: " + responseCode);
                return "创建用户失败: " + responseCode;
            }
        } catch (MalformedURLException e) {
            e.printStackTrace();
        } catch (ProtocolException e) {
            e.printStackTrace();
        } catch (IOException e) {
            e.printStackTrace();
        } finally {
            conn.disconnect();
        }
        return null;
    }


    /**
     * 创建个人用户令牌
     *
     * @param userId the user id
     * @param name   the name
     * @return string
     */
    public String createUserToken(String userId, String name) {
        String allUrl = gitLabUrl + "api/v4/users/" + userId + "/personal_access_tokens";
        // 替换为你的访问令牌
        try {
            URL url = new URL(allUrl);
            HttpURLConnection conn = (HttpURLConnection) url.openConnection();

            // 设置请求方法为POST
            conn.setRequestMethod("POST");
            // 设置请求头
            conn.setRequestProperty("PRIVATE-TOKEN", accessToken);
            // 设置请求体
            conn.setDoOutput(true);
            String params = "name=" + name +
                    "&scopes%5B%5D=api";

            try (OutputStream os = conn.getOutputStream()) {
                os.write(params.getBytes());
                os.flush();
            }

            // 获取响应码
            int responseCode = conn.getResponseCode();
            if (responseCode == HttpURLConnection.HTTP_CREATED) {
                // 读取响应体数据
                StringBuilder response = new StringBuilder();
                try (BufferedReader br = new BufferedReader(new InputStreamReader(conn.getInputStream(), "utf-8"))) {
                    String responseLine;
                    while ((responseLine = br.readLine()) != null) {
                        response.append(responseLine.trim());
                    }
                }

                // 解析JSON响应
                JSONObject jsonResponse = new JSONObject(response.toString());
                System.out.println(jsonResponse);
                String token = jsonResponse.getStr("token");

                return token;
            } else {
                System.out.println("Failed to create user. MsgResponse code: " + responseCode);
                return null;
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
        return null;
    }


    /**
     * * 将某个用户拉进某个用户组中
     *
     * @param userId  用户Id
     * @param groupId 用户组Id
     * @throws IOException
     */
    public void addUserToGroup(String userId, String groupId) {
        try {
            // Construct the URL for adding a member to the group
            URL url = new URL(gitLabUrl + "api/v4/groups/" + groupId + "/members");
            HttpURLConnection conn = (HttpURLConnection) url.openConnection();

            // Set the request method and headers
            conn.setRequestMethod("POST");
            conn.setRequestProperty("Authorization", "Bearer " + accessToken);
            conn.setRequestProperty("Content-Type", "application/json");
            conn.setDoOutput(true);

            // Construct JSON data for the request body
            String jsonInputString = "{\"user_id\": " + userId + ", \"access_level\": 30}"; // access_level can be adjusted as needed

            // Send the request
            try (OutputStream os = conn.getOutputStream()) {
                byte[] input = jsonInputString.getBytes("utf-8");
                os.write(input, 0, input.length);
            }

            // Handle the response
            int responseCode = conn.getResponseCode();
            if (responseCode == HttpURLConnection.HTTP_CREATED) {
                System.out.println("User added to group successfully");
            } else {
                System.out.println("Failed to add user to group. HTTP error code: " + responseCode);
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
     * * 假删除用户
     *
     * @param userIdToDelete the user id to delete
     * @throws IOException the io exception
     */
    public void deleteUser(int userIdToDelete) throws IOException {
        String apiUrl = gitLabUrl + "api/v4/users/" + userIdToDelete;

        // 创建URL对象
        URL url = new URL(apiUrl);
        HttpURLConnection conn = (HttpURLConnection) url.openConnection();

        // 设置请求方法为DELETE
        conn.setRequestMethod("DELETE");

        // 设置Authorization头部
        conn.setRequestProperty("Authorization", "Bearer " + accessToken);

        // 发起请求
        int responseCode = conn.getResponseCode();

        if (responseCode == HttpURLConnection.HTTP_NO_CONTENT) {
            System.out.println("User deleted successfully.");
        } else {
            System.out.println("Failed to delete user. MsgResponse code: " + responseCode);
        }

        conn.disconnect();
    }

    /**
     * * 获取所有用户
     *
     * @return all users
     * @throws IOException the io exception
     */
    public String getAllUsers() throws IOException {

        // 创建URL对象
        URL url = new URL(gitLabUrl + "api/v4/users?active=true&blocked=false");
        HttpURLConnection conn = (HttpURLConnection) url.openConnection();

        // 设置请求方法为GET
        conn.setRequestMethod("GET");

        // 设置Authorization头部
        conn.setRequestProperty("Authorization", "Bearer " + accessToken);

        // 发起请求
        int responseCode = conn.getResponseCode();

        if (responseCode == HttpURLConnection.HTTP_OK) {
            // 读取响应内容
            BufferedReader in = new BufferedReader(new InputStreamReader(conn.getInputStream()));
            StringBuilder response = new StringBuilder();
            String line;
            while ((line = in.readLine()) != null) {
                response.append(line);
            }
            in.close();
            //转换为用户数组

            System.out.println(response);
            ObjectMapper mapper = new ObjectMapper();
            List<LoginUser> userList = Arrays.asList(mapper.readValue(response.toString(), LoginUser[].class));

//            for (LoginUser user : userList) {
//                System.out.println(user);
//            }

            return response.toString();
        } else {
            System.out.println("Failed to fetch users. MsgResponse code: " + responseCode);
            return null;
        }
    }

    /**
     * * 创建用户组
     *
     * @param groupName 用户组名称
     * @param groupPath 用户组唯一Id
     * @return the string
     */
    public String createGroup(String groupName, String groupPath) throws IOException {
        System.out.println("用户组----" + groupName + groupPath);

        URL url = new URL(gitLabUrl + "api/v4/groups");
        HttpURLConnection conn = (HttpURLConnection) url.openConnection();
        conn.setRequestMethod("POST");
        conn.setRequestProperty("Content-Type", "application/json");
        conn.setRequestProperty("Authorization", "Bearer " + accessToken);
        conn.setDoOutput(true);

        String jsonInputString = "{\"name\": \"" + groupName + "\", \"path\": \"" + groupPath + "\"}";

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
            System.out.println(response.toString());
        }

        // 解析JSON响应
        JSONObject jsonResponse = new JSONObject(response.toString());
        String groupId = jsonResponse.getStr("id");
        conn.disconnect();
        return groupId;
    }


    /**
     * 创建用户组令牌
     *
     * @param groupId the group id
     * @param name    the name
     * @return string
     */
    public String createGroupToken(String groupId, String name) throws IOException {
        String allUrl = gitLabUrl + "api/v4/groups/" + groupId + "/access_tokens";
        // 替换为你的访问令牌

        URL url = new URL(allUrl);
        HttpURLConnection conn = (HttpURLConnection) url.openConnection();

        conn.setRequestMethod("POST");
        conn.setRequestProperty("PRIVATE-TOKEN", accessToken);
        conn.setRequestProperty("Content-Type", "application/json");
        conn.setDoOutput(true);

        String expiresAt = LocalDate.now().plusDays(365).format(DateTimeFormatter.ISO_LOCAL_DATE);
        String jsonInputString = String.format("{ \"name\":\"test_token\", \"scopes\":[\"api\", \"read_repository\"], \"expires_at\":\"%s\", \"access_level\": 30 }", expiresAt);
        try (OutputStream os = conn.getOutputStream()) {
            byte[] input = jsonInputString.getBytes(StandardCharsets.UTF_8);
            os.write(input, 0, input.length);
        }

        int responseCode = conn.getResponseCode();
        System.out.println("MsgResponse Code: " + responseCode);

        if (responseCode == HttpURLConnection.HTTP_CREATED) {
            System.out.println("Access token created successfully.");
            // 这里可以添加代码来读取响应体中的令牌信息
            // 读取响应体数据
            StringBuilder response = new StringBuilder();
            try (BufferedReader br = new BufferedReader(new InputStreamReader(conn.getInputStream(), "utf-8"))) {
                String responseLine;
                while ((responseLine = br.readLine()) != null) {
                    response.append(responseLine.trim());
                }
            }

            // 解析JSON响应
            JSONObject jsonResponse = new JSONObject(response.toString());
            System.out.println(jsonResponse);
            String token = jsonResponse.getStr("token");
            return token;
        } else {
            return null;
        }

    }

    /**
     * *查询所有用户组
     */
    public void getAllGroups() {
        try {
            URL url = new URL(gitLabUrl + "api/v4/groups");
            HttpURLConnection conn = (HttpURLConnection) url.openConnection();
            conn.setRequestMethod("GET");
            conn.setRequestProperty("Authorization", "Bearer " + accessToken);

            int responseCode = conn.getResponseCode();
            if (responseCode == HttpURLConnection.HTTP_OK) {
                Scanner scanner = new Scanner(conn.getInputStream());
                StringBuilder response = new StringBuilder();
                while (scanner.hasNextLine()) {
                    response.append(scanner.nextLine());
                }
                scanner.close();

                System.out.println("MsgResponse:");
                System.out.println(response.toString());
            } else {
                System.out.println("Failed to fetch groups. HTTP error code: " + responseCode);
            }

            conn.disconnect();
        } catch (IOException e) {
            e.printStackTrace();
        }
    }


    /**
     * *创建仓库
     *
     * @param projectName the project name
     * @param projectPath the project path
     * @return the string
     */
    public String createProject(String projectName, String projectPath) {

        try {
            URL url = new URL(gitLabUrl + "api/v4/projects");
            HttpURLConnection conn = (HttpURLConnection) url.openConnection();
            conn.setRequestMethod("POST");
            conn.setRequestProperty("Content-Type", "application/json");
            conn.setRequestProperty("Authorization", "Bearer " + accessToken);
            conn.setDoOutput(true);

            String jsonInputString = "{\"name\": \"" + projectName + "\", \"path\": \"" + projectPath + "\", \"visibility\": \"public\"}";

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
            String gitProject = jsonResponse.getStr("http_url_to_repo");
            return projectId;

        } catch (IOException e) {
            e.printStackTrace();
        }
        return null;
    }

    /**
     * * 将某个用户拉进某个用户组中
     *
     * @param projectId the project id
     * @param groupId   the group id
     * @throws IOException the io exception
     */
    public void addProjectToGroup(String projectId, String groupId) throws IOException {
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
    }

    /**
     * * 获取所有仓库
     */
    public void getAllProject() {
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
     * Sets project visibility.
     *
     * @param projectId the project id
     */
    public void setProjectVisibility(String projectId) {
        try {
            URL url = new URL(gitLabUrl + "api/v4/projects/" + projectId);
            HttpURLConnection conn = (HttpURLConnection) url.openConnection();
            conn.setRequestMethod("PUT");
            conn.setRequestProperty("Content-Type", "application/json");
            conn.setRequestProperty("Authorization", "Bearer " + accessToken);
            conn.setDoOutput(true);

            // 设置项目为公开
            String jsonInputString = "{\"visibility\": \"public\"}";

            try (OutputStream os = conn.getOutputStream()) {
                byte[] input = jsonInputString.getBytes("utf-8");
                os.write(input, 0, input.length);
            }

            conn.getResponseCode(); // 发起请求

            conn.disconnect();

            System.out.println("Project visibility set to public successfully.");

        } catch (IOException e) {
            e.printStackTrace(); // Replace with proper error handling
        }
    }


    /**
     * 获取所有分支
     *
     * @param projectId the project id
     */
    public void getAllBranches(String projectId) {
        try {
            URL url = new URL(gitLabUrl + "api/v4/projects/" + projectId + "/repository/branches");
            HttpURLConnection conn = (HttpURLConnection) url.openConnection();
            conn.setRequestMethod("GET");
            conn.setRequestProperty("Authorization", "Bearer " + accessToken);

            int responseCode = conn.getResponseCode();
            if (responseCode == HttpURLConnection.HTTP_OK) {
                Scanner scanner = new Scanner(conn.getInputStream());
                StringBuilder response = new StringBuilder();
                while (scanner.hasNextLine()) {
                    response.append(scanner.nextLine());
                }
                scanner.close();

                System.out.println("MsgResponse:");
                System.out.println(response.toString());
            } else {
                System.out.println("Failed to fetch groups. HTTP error code: " + responseCode);
            }

            conn.disconnect();
        } catch (IOException e) {
            e.printStackTrace();
        }
    }


    /**
     * 创建分支
     *
     * @param projectId  the project id
     * @param branchName the branch name
     */
    public void createBranches(String projectId, String branchName) {
        String labUrl = gitLabUrl + "api/v4/projects/" + projectId + "/repository/branches";
        String ref = "main"; // 基于哪个现有分支创建新分支

        try {
            URL url = new URL(labUrl);
            HttpURLConnection conn = (HttpURLConnection) url.openConnection();

            // 设置请求方法为POST
            conn.setRequestMethod("POST");
            // 设置请求头
            conn.setRequestProperty("PRIVATE-TOKEN", accessToken);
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

            if (responseCode == HttpURLConnection.HTTP_OK) { // success
                System.out.println("Branch created successfully.");
            } else {
                System.out.println("Failed to create branch.");
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
    }
}
