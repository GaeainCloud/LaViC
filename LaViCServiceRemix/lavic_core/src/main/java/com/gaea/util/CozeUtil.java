package com.gaea.util;

import com.coze.openapi.client.auth.LoadAuthConfig;
import com.coze.openapi.client.auth.OAuthToken;
import com.coze.openapi.client.chat.CreateChatReq;
import com.coze.openapi.client.chat.model.ChatEvent;
import com.coze.openapi.client.chat.model.ChatEventType;
import com.coze.openapi.client.connversations.message.model.Message;
import com.coze.openapi.service.auth.JWTOAuthClient;
import com.coze.openapi.service.auth.TokenAuth;
import com.coze.openapi.service.service.CozeAPI;
import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.ai.pojo.Bot;
import com.google.gson.Gson;
import io.reactivex.Flowable;
import io.reactivex.schedulers.Schedulers;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.stereotype.Component;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;

import javax.annotation.PostConstruct;
import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.concurrent.Callable;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.atomic.AtomicBoolean;

@Component
public class CozeUtil {
    private static final Logger log = LoggerFactory.getLogger(CozeUtil.class);
    private static final String DISABLED_MESSAGE = "Coze integration is disabled or not configured";

    @Value("${coze.configFilePath}")
    private String configFilePath;
    @Value("${coze.uId}")
    private String uId;
    @Autowired
    private MongoTemplate mongoTemplate;

//    sudo docker run --network host --name agent -v /home/node1/lavic/agent:/home/lavic/agent  -p 7992:7992 --restart always -d agent:1.0

    private static ExecutorService executorService = Executors.newFixedThreadPool(2);
    ObjectMapper objectMapper = new ObjectMapper();

    // 全局变量，存储 JWT OAuth 客户端
    private JWTOAuthClient oauthClient;
    private boolean cozeEnabled = false;
    private String cozeDisabledReason = DISABLED_MESSAGE;

    /**
     * 使用 @PostConstruct 初始化 oauthClient
     * 这样可以避免在构造函数中进行复杂的初始化逻辑
     */
    @PostConstruct
    public void init() {
        String configIssue = getConfigIssue();
        if (configIssue != null) {
            disableCoze(configIssue);
            return;
        }
        try {
            oauthClient = JWTOAuthClient.loadFromConfig(new LoadAuthConfig(configFilePath));
            cozeEnabled = true;
            cozeDisabledReason = null;
            log.info("Coze integration enabled using config {}", configFilePath);
        } catch (Exception e) {
            disableCoze("Coze config is invalid: " + e.getMessage());
        }
    }

    private String getConfigIssue() {
        if (configFilePath == null || configFilePath.trim().isEmpty()) {
            return "Coze config path is blank";
        }

        Path path = Paths.get(configFilePath);
        if (!Files.isRegularFile(path)) {
            return "Coze config file not found: " + configFilePath;
        }

        try {
            JsonNode root = objectMapper.readTree(path.toFile());
            String clientId = root.path("client_id").asText("");
            String privateKey = root.path("private_key").asText("");
            String publicKeyId = root.path("public_key_id").asText("");

            if (isPlaceholder(clientId)) {
                return "Coze client_id is blank or still set to a placeholder";
            }
            if (isPlaceholder(publicKeyId)) {
                return "Coze public_key_id is blank or still set to a placeholder";
            }
            if (isPlaceholder(privateKey)) {
                return "Coze private_key is blank or still set to a placeholder";
            }
        } catch (Exception e) {
            return "Coze config file could not be parsed: " + e.getMessage();
        }

        return null;
    }

    private boolean isPlaceholder(String value) {
        if (value == null) {
            return true;
        }
        String normalized = value.trim();
        return normalized.isEmpty() || normalized.startsWith("REPLACE_WITH_");
    }

    private void disableCoze(String reason) {
        oauthClient = null;
        cozeEnabled = false;
        cozeDisabledReason = reason;
        log.warn("Coze integration disabled for this runtime. {}", reason);
    }

    private void ensureAvailable() {
        if (!cozeEnabled || oauthClient == null) {
            throw new IllegalStateException(DISABLED_MESSAGE + ". " + cozeDisabledReason);
        }
    }


    /**
     * 与指定机器人聊天，获取回复的信息
     *
     * @param emitter 流式输出
     * @param botId   机器人Id
     * @param msg     回复的消息
     */
    public void chat(SseEmitter emitter, String botId, String msg, com.gaea.ai.pojo.Message answer) {
        ensureAvailable();
        StringBuilder result = new StringBuilder();
        List<Object> thinkResult = new ArrayList<>();
        StringBuilder think = new StringBuilder();
        // 异步订阅任务
        Callable<Void> chat = new Callable<Void>() {
            @Override
            public Void call() throws Exception {
                try {

                    // 从类路径加载配置文件
                    OAuthToken oAuthToken = oauthClient.getAccessToken();
                    System.out.println(oAuthToken);
                    String accessToken = oAuthToken.getAccessToken();
                    System.out.println(accessToken);
                    TokenAuth authCli = new TokenAuth(accessToken);

                    // 通过 access_token 初始化 Coze 客户端
                    CozeAPI coze =
                            new CozeAPI.Builder()
                                    .baseURL("https://api.coze.cn")
                                    .auth(authCli)
                                    .readTimeout(120000)
                                    .build();

                    /*
                     * 第一步，创建聊天
                     * 调用 coze.chat().create() 方法创建聊天。create 方法是非流式聊天，
                     * 将返回一个 Chat 类。开发者需要定期检查聊天状态，并根据不同的状态分别处理。
                     * */
                    CreateChatReq req =
                            CreateChatReq.builder()
                                    .botID(botId)
                                    .userID(uId)
                                    .messages(Collections.singletonList(Message.buildUserQuestionText(msg)))
                                    .build();


                    AtomicBoolean isCollectingThink = new AtomicBoolean(false);
                    AtomicBoolean isCollectingResult = new AtomicBoolean(false);

                    Flowable<ChatEvent> resp = coze.chat().stream(req);
                    resp.subscribeOn(Schedulers.io())
                            .subscribe(
                                    event -> {
                                        if (ChatEventType.CONVERSATION_MESSAGE_DELTA.equals(event.getEvent())) {
                                            // 定义类的成员变量

                                            String messageContent = event.getMessage().getContent();

                                            if (messageContent.contains("# 深度思考")) {
                                                isCollectingThink.set(true); // 使用 AtomicBoolean 的 set 方法
                                                isCollectingResult.set(false);
                                            } else if (messageContent.contains("# 回答内容")) {
                                                isCollectingThink.set(false);
                                                isCollectingResult.set(true);
                                            } else {
                                                if (isCollectingThink.get()) { // 使用 AtomicBoolean 的 get 方法
                                                    think.append(messageContent);
                                                } else if (isCollectingResult.get()) {
                                                    result.append(messageContent);
                                                }
                                            }


                                            emitter.send(SseEmitter.event().data(event.getMessage()));
                                        }
                                        if (ChatEventType.CONVERSATION_CHAT_COMPLETED.equals(event.getEvent())) {
                                            result.append("(Token usage:" + event.getChat().getUsage().getTokenCount() + ")");
                                            emitter.send(SseEmitter.event().data("(Token usage:" + event.getChat().getUsage().getTokenCount() + ")"));
//                                            System.out.println("(Token usage:" + event.getChat().getUsage().getTokenCount()+")");
                                            coze.shutdownExecutor();
                                        }
                                    },
                                    throwable -> {
                                        System.err.println("Error occurred: " + throwable.getMessage());
                                    },
                                    () -> {
                                        System.out.println("done");
                                        emitter.complete();
                                        //储存返回的消息
                                        answer.setTimestamp(System.currentTimeMillis());
                                        answer.setContent(result.toString());
                                        thinkResult.add(think);
                                        answer.setThink(thinkResult);
                                        mongoTemplate.save(answer);
                                    });

                    // 为了防止程序立即退出，添加一个简单的等待
                    System.out.println("等待");
                    Thread.sleep(5000); // 等待5秒钟
                    coze.shutdownExecutor();
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                }
                return null;
            }
        };
        Future<Void> future = executorService.submit(chat);

    }


    /**
     * 根据机器人Id获取机器人信息
     *
     * @return 机器人详细信息
     */
    public Bot getBotById(String botId) {
        ensureAvailable();
        OAuthToken oAuthToken = oauthClient.getAccessToken();
        System.out.println(oAuthToken);
        String accessToken = oAuthToken.getAccessToken();
        System.out.println(accessToken);

        String urlString = "https://api.coze.cn/v1/bot/get_online_info?bot_id=" + botId;


        try {
            URL url = new URL(urlString);
            HttpURLConnection connection = (HttpURLConnection) url.openConnection();

            // 设置请求方法和头部信息
            connection.setRequestMethod("GET");
            connection.setRequestProperty("Authorization", "Bearer " + accessToken);
            connection.setRequestProperty("Content-Type", "application/json");

            // 获取响应码
            int responseCode = connection.getResponseCode();
            System.out.println("MsgResponse Code: " + responseCode);

            // 读取响应内容
            BufferedReader in = new BufferedReader(new InputStreamReader(connection.getInputStream()));
            String inputLine;
            StringBuilder response = new StringBuilder();

            while ((inputLine = in.readLine()) != null) {
                response.append(inputLine);
            }

            System.out.println(response);
            Gson gson = new Gson();

            // 将 JSON 字符串解析为 JsonNode
            JsonNode rootNode = objectMapper.readTree(response.toString());

            // 从根节点中提取 data 部分
            JsonNode dataNode = rootNode.path("data");

            // 将 data 部分转换为 Bot 对象
            Bot bot = objectMapper.convertValue(dataNode, Bot.class);

            System.out.println(bot);

            in.close();
            return bot;
        } catch (Exception e) {
            e.printStackTrace();
        }
        return null;
    }


}
