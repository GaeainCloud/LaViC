package com.gaea.service.ai.impl;


import com.gaea.ai.dto.*;
import com.gaea.ai.pojo.Bot;
import com.gaea.ai.pojo.Message;
import com.gaea.ai.pojo.SourceFile;
import com.gaea.ai.vo.MessageVo;
import com.gaea.service.ai.BotService;
import com.gaea.service.ai.ConversationService;
import com.gaea.service.ai.MessageService;
import com.gaea.service.model.ModelService;
import com.gaea.user.pojo.LoginUser;
import com.gaea.util.CozeUtil;
import com.gaea.util.DirectoryUtil;
import com.gaea.util.model.ModelMinioUtils;
import com.google.gson.Gson;
import com.google.gson.GsonBuilder;
import com.google.gson.JsonObject;
import io.minio.http.Method;
import org.apache.http.Header;
import org.apache.http.HttpEntity;
import org.apache.http.HttpResponse;
import org.apache.http.client.methods.HttpGet;
import org.apache.http.client.methods.HttpPost;
import org.apache.http.client.utils.URIBuilder;
import org.apache.http.entity.ContentType;

import org.apache.http.entity.StringEntity;
import org.apache.http.entity.mime.HttpMultipartMode;
import org.apache.http.entity.mime.MultipartEntityBuilder;
import org.apache.http.entity.mime.content.FileBody;
import org.apache.http.impl.client.CloseableHttpClient;
import org.apache.http.impl.client.HttpClients;
import org.apache.http.util.EntityUtils;
import org.renjin.gnur.api.R;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.beans.factory.annotation.Qualifier;
import org.springframework.context.annotation.Bean;
import org.springframework.core.convert.ConversionService;
import org.springframework.data.domain.Sort;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.http.MediaType;
import org.springframework.stereotype.Service;
import org.springframework.web.multipart.MultipartFile;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;

import javax.ws.rs.core.Response;
import java.io.BufferedReader;
import java.io.File;
import java.io.IOException;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.Callable;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;

/**
 * MessageServiceImpl
 * <p>
 *
 * @author LRR
 * @since 2025/2/28
 */
@Service
public class MessageServiceImpl implements MessageService {
    @Autowired
    private MongoTemplate mongoTemplate;

    @Autowired
    private CozeUtil cozeUtil;

    @Autowired
    private BotService botService;

    @Autowired
    private ModelMinioUtils modelMinioUtils;

    @Autowired
    private DirectoryUtil directoryUtil;

    private static ExecutorService executorService = Executors.newFixedThreadPool(2);

    @Autowired
    private ConversationService conversionService;


    /**
     * 获取当前登录的用户
     *
     * @param userId
     * @return
     */
    public LoginUser getCurrentUser(String userId) {
        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
        assert user != null;
        return user;
    }


    // 辅助方法：获取文件扩展名
    private String getFileExtension(String fileName) {
        if (fileName == null || fileName.isEmpty()) {
            return "";
        }
        int dotIndex = fileName.lastIndexOf('.');
        if (dotIndex > 0 && dotIndex < fileName.length() - 1) {
            return fileName.substring(dotIndex + 1);
        }
        return "";
    }


    /**
     * 转换文件为Markdown格式
     */
    private String convertFileToMarkdown(String localPath, String markItDownUrl) throws IOException {
        try (CloseableHttpClient httpClient = HttpClients.createDefault()) {
            HttpPost httpPost = new HttpPost(markItDownUrl);

            // 创建文件对象
            File file = new File(localPath);

            // 创建 MultipartEntityBuilder
            MultipartEntityBuilder builder = MultipartEntityBuilder.create();
            builder.setMode(HttpMultipartMode.BROWSER_COMPATIBLE);

            // 添加文件，使用 UTF-8 编码处理文件名
            String encodedFilename = new String(file.getName().getBytes(StandardCharsets.UTF_8), StandardCharsets.ISO_8859_1);
            builder.addBinaryBody("file", file, ContentType.APPLICATION_OCTET_STREAM, encodedFilename);

            // 构建请求实体
            HttpEntity requestEntity = builder.build();
            httpPost.setEntity(requestEntity);

            // 设置请求头
            httpPost.setHeader("Accept", "application/json");
            httpPost.setHeader("Accept-Encoding", "gzip, deflate");

            HttpResponse response = httpClient.execute(httpPost);
            if (response.getStatusLine().getStatusCode() != 200) {
                throw new IOException("文件转换失败，状态码: " + response.getStatusLine().getStatusCode());
            }


            // 读取响应内容并解析JSON
            String responseText = EntityUtils.toString(response.getEntity(), StandardCharsets.UTF_8);

            // 使用Gson解析JSON
            Gson gson = new Gson();
            JsonObject jsonResponse = gson.fromJson(responseText, JsonObject.class);

            // 提取markdown内容
            if (jsonResponse.has("markdown_content")) {
                String markdownContent = jsonResponse.get("markdown_content").getAsString();
                return markdownContent;
            } else {
                throw new IOException("响应中未找到markdown_content字段");
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
        return "";
    }

    /**
     * 聊天
     *
     * @param emitter
     * @param msgVo   7457811688717746216
     */
    @Override
    public void chat(SseEmitter emitter, MessageVo msgVo, String token, String userId) {

        LoginUser currentUser = getCurrentUser(userId);
        try {
            // 获取bot信息
            Bot bot = botService.getBotById(msgVo.getBotId());
            String markItDownUrl = bot.getMarkItDownUrl();

            // 处理文件
            List<MultipartFile> files = msgVo.getFiles();
            List<SourceFile> sourceFiles = new ArrayList<>();
            List<SourceFile> answerFiles = new ArrayList<>();
            List<SourceFile> tempAnswerFiles = new ArrayList<>();
            List<Object> think = new ArrayList<>();

            if (files != null){
                for (MultipartFile file : files) {
                    MsgResponse readPrompt = new MsgResponse("step_info", "assistant", "正在解析上传的文件...","");
                    emitter.send(readPrompt);
                    think.add(readPrompt);

                    String markItDown = directoryUtil.markItDown;
                    Path path = Paths.get(markItDown);

                    //保存到本地
                    String originalFilename = file.getOriginalFilename();
                    String localPath = Paths.get(markItDown).resolve(originalFilename).toString();
                    file.transferTo(new File(localPath));

                    // 保存文件到minio并获取预览链接
                    Long fileSize = file.getSize();
                    // 先上传文件
                    String url = modelMinioUtils.upload(originalFilename, localPath);

                    String fileExtension = getFileExtension(originalFilename);

                    // 创建源文件记录，使用预览链接
                    SourceFile sourceFile = new SourceFile(originalFilename, url, fileExtension, fileSize.toString(), "");

                    MsgResponse readFile = new MsgResponse("step_file", "assistant", sourceFile,"");
                    emitter.send(readFile);
                    think.add(readFile);

                    MsgResponse cconvertPrompt = new MsgResponse("step_info", "assistant", "正在转换为markdown格式...","");
                    emitter.send(cconvertPrompt);
                    think.add(cconvertPrompt);

                    sourceFiles.add(sourceFile);

                    // 转换文件
                    String mdText = convertFileToMarkdown(localPath, markItDownUrl);

                    // 保存转换后的文件
                    Path answerPath = path.resolve(originalFilename + ".md");

                    // 确保内容是标准的Markdown格式
                    String standardMarkdown = mdText
                            .replace("\\n", "\n")  // 替换转义的换行符
                            .replace("\\t", "\t")  // 替换转义的制表符
                            .replace("\\\"", "\"") // 替换转义的引号
                            .replace("\\\\", "\\") // 替换转义的反斜杠
                            .trim(); // 移除首尾空白

                    // 写入文件
                    Files.write(answerPath, standardMarkdown.getBytes(StandardCharsets.UTF_8));

                    String mdFilename = originalFilename.substring(0, originalFilename.lastIndexOf('.')) + ".md";

                    // 上传到MinIO并获取预览链接
                    String upload = modelMinioUtils.upload(mdFilename, answerPath.toString());

                    // 创建答案文件记录，使用预览链接
                    Long length = answerPath.toFile().length();
                    mdText = mdText.replace(" ", "");
                    SourceFile answerFile = new SourceFile(mdFilename, upload, "md", length.toString(), "");
                    SourceFile tempAnswerFile = new SourceFile(mdFilename, upload, "md", length.toString(), mdText);

                    MsgResponse convertFile = new MsgResponse("step_file", "assistant", answerFile,"");
                    emitter.send(convertFile);
                    think.add(convertFile);
                    answerFiles.add(answerFile);
                    tempAnswerFiles.add(tempAnswerFile);
                }
            }


            // 保存用户问题
            Message question = new Message();
            question.setCreateBy(userId);
            question.setRole("user");
            BeanUtils.copyProperties(msgVo, question);
            question.setSourceFiles(sourceFiles);
            mongoTemplate.save(question);

            // 准备助手回答
            Message answer = new Message();
            answer.setCreateBy(userId);
            answer.setRole("assistant");
            BeanUtils.copyProperties(msgVo, answer);
            answer.setSourceFiles(answerFiles);

            // 获取历史消息
            List<Message> msgs = getMsgByConversationId(msgVo.getConversationId());
            int size = msgs.size();
            int start = Math.max(0, size - 20);
            List<Message> last20Messages = msgs.subList(start, size);


            // 异步处理不同类型的请求
            Callable<Void> subscribe = new Callable<Void>() {
                @Override
                public Void call() throws Exception {
                    try {
                        switch (bot.getRequestType()) {
                            case "coze":
                                cozeUtil.chat(emitter, msgVo.getBotId(), msgVo.getContent(), answer);
                                break;
                            case "Decision":
                                handleDecisionRequest(emitter, bot, msgVo, token, answer);
                                break;
                            case "Create":
                                MsgDto msgDto = new MsgDto();
                                msgDto.setAuthToken(token);
                                msgDto.setUserId(userId);
                                msgDto.setRequestType(msgVo.getRequestType());
                                msgDto.setTenantId(currentUser.getTenantId().get(0));

                                List<ChatMessageDto> chatMessageDtos = new ArrayList<>();

                                for (Message message : last20Messages) {
                                    List<ContentDto> msgContentDtos = new ArrayList<>();
                                    if (message.getMsgId().equals(question.getMsgId())) {
                                        for (SourceFile sourceFile : tempAnswerFiles) {
                                            ContentDto contentDto = new ContentDto();
                                            contentDto.setFileContent(sourceFile.getSourceFileContent());
                                            contentDto.setType("input_file");
                                            msgContentDtos.add(contentDto);
                                        }
                                    }
                                        ContentDto msgContentDto = new ContentDto();
                                        msgContentDto.setText(message.getContent());
                                        msgContentDto.setType("input_text");
                                        msgContentDtos.add(msgContentDto);
                                        ChatMessageDto msgChatMessageDto = new ChatMessageDto();
                                        msgChatMessageDto.setRole(message.getRole());
                                        msgChatMessageDto.setContent(msgContentDtos);
                                        chatMessageDtos.add(msgChatMessageDto);

                                }


                                msgDto.setMessages(chatMessageDtos);

                                handleCreateRequest(emitter, bot.getRequestUrl(), msgDto, answer, think);
                                break;
                            default:
                                throw new IllegalArgumentException("不支持的请求类型: " + bot.getRequestType());
                        }
                    } catch (Exception e) {
                        e.printStackTrace();
                        String errorMessage = "发生错误 ";
                        if (e instanceof IllegalStateException) {
                            errorMessage = e.getMessage();
                        }
                        emitter.send(errorMessage);
                    } finally {
                        emitter.complete();
                    }
                    return null;
                }
            };
            executorService.submit(subscribe);
            System.gc();
        } catch (Exception e) {
            e.printStackTrace();
        }
    }


    private void handleDecisionRequest(SseEmitter emitter, Bot bot, MessageVo msgVo, String token, Message answer) throws Exception {
        try (CloseableHttpClient httpClient = HttpClients.createDefault()) {
            URIBuilder uriBuilder = new URIBuilder(bot.getRequestUrl());
            uriBuilder.addParameter("token", token);
            uriBuilder.addParameter("copyNo", msgVo.getCopyNo());
            uriBuilder.addParameter("doeInstanceSig", msgVo.getDoeInstanceSig());
            uriBuilder.addParameter("question", msgVo.getContent());

            HttpGet httpGet = new HttpGet(uriBuilder.build());
            HttpResponse response = httpClient.execute(httpGet);

            if (response.getStatusLine().getStatusCode() == 200) {
                String responseContent = EntityUtils.toString(response.getEntity());
                emitter.send(responseContent);
                answer.setTimestamp(System.currentTimeMillis());
                answer.setContent(responseContent);
                mongoTemplate.save(answer);
            } else {
                throw new IOException("请求失败，状态码: " + response.getStatusLine().getStatusCode());
            }
        }
    }

    private void handleCreateRequest(SseEmitter emitter, String requestUrl, MsgDto msgDto, Message answer, List<Object> think) throws Exception {
        try (CloseableHttpClient httpClient = HttpClients.createDefault()) {
            HttpPost httpPost = new HttpPost(requestUrl);
            httpPost.setHeader("Content-Type", "application/json");
            Gson gson = new Gson();
//            System.out.println(gson.toJson(msgDto));
            httpPost.setEntity(new StringEntity(gson.toJson(msgDto), ContentType.APPLICATION_JSON));

            HttpResponse response = httpClient.execute(httpPost);
            if (response.getStatusLine().getStatusCode() == 200) {
                processCreateResponse(response, emitter, answer, think);
            } else {
                throw new IOException("请求失败，状态码: " + response.getStatusLine().getStatusCode());
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    private void processCreateResponse(HttpResponse response, SseEmitter emitter, Message answer, List<Object> think) throws IOException {
        Gson gson = new Gson();

        MsgResponse finalResponse = null;
        String title =null;

        try (BufferedReader reader = new BufferedReader(
                new InputStreamReader(response.getEntity().getContent(), StandardCharsets.UTF_8))) {
            String line;
            while ((line = reader.readLine()) != null) {
//                System.out.println(line);
                if (line.startsWith("data: ")) {
                    line = line.substring("data: ".length());
                }

                MsgResponse msgResult = gson.fromJson(line, MsgResponse.class);
                if (msgResult != null) {
                    if ("final_result".equals(msgResult.getType())) {
                        finalResponse = msgResult;
                    } else if("title".equals(msgResult.getType())){
                        title= msgResult.getContent().toString();
                    } else if("step_info".equals(msgResult.getType())){
                        think.add(msgResult);
                    }
                    emitter.send(msgResult);
                }
            }
        }

        if(title!=null) {
            conversionService.setTitle(answer.getConversationId(), title);
        }

        if (finalResponse != null) {
            answer.setTimestamp(System.currentTimeMillis());
            answer.setContent(finalResponse.getContent().toString());
            answer.setThink(think);
            mongoTemplate.save(answer);
        }
    }

    /**
     * 根据会话id获取消息
     *
     * @param conversationId
     * @return
     */
    @Override
    public List<Message> getMsgByConversationId(String conversationId) {
        //删除该会话下的历史聊天记录
        Query query = new Query(Criteria.where("conversationId").is(conversationId));
        query.with(Sort.by(Sort.Direction.ASC, "timestamp"));
        return mongoTemplate.find(query, Message.class);
    }
}
