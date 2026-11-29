package com.gaea.service.ai.impl;

import com.gaea.ai.pojo.Conversation;
import com.gaea.ai.pojo.Message;
import com.gaea.cmo.util.TimeUtil;
import com.gaea.controller.ai.ConversationController;
import com.gaea.service.ai.ConversationService;
import com.gaea.user.pojo.LoginUser;
import com.mongodb.client.MongoClient;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Sort;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.data.mongodb.core.query.Update;
import org.springframework.stereotype.Service;

import java.time.DayOfWeek;
import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;
import java.time.temporal.TemporalAdjusters;
import java.util.*;

/**
 * ConversationServiceImpl
 * <p>
 *
 * @author LRR
 * @since 2025/4/22
 */
@Service
public class ConversationServiceImpl implements ConversationService {
    @Autowired
    private MongoTemplate mongoTemplate;

    private static final String KEY_TODAY = "今天";
    private static final String KEY_THIS_WEEK = "本周";
    private static final String KEY_THIS_MONTH = "本月";
    private static final String KEY_OLDER = "更多";
    @Autowired
    private MongoClient mongo;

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


    /**
     * 新增会话
     * @param userId
     * @return
     */
    @Override
    public Conversation saveConversation(String userId,String botId) {
        Query query = new Query(Criteria.where("status").is(true));
        // 构造更新操作，将 status 设置为 false
        Update update = new Update();
        update.set("status", false);

        // 执行更新操作，更新所有符合条件的文档
        mongoTemplate.updateMulti(query, update, Conversation.class);

        Conversation conversation = new Conversation();
        conversation.setCreateBy(userId);
        conversation.setBotId(botId);
        return mongoTemplate.save(conversation);
    }





    /**
     * 获取指定用户创建的所有会话，并按时间分组返回。
     * 分组：今天, 本周 (不含今天), 本月 (不含本周), 更多 (早于本月)。
     *
     * @param userId 用户 ID
     * @return 包含分组会话的 Map，键为分组名称，值为会话列表。
     */
    @Override
    public Map<String, List<Conversation>> getAllConversation(String userId,String botId) {

        // 1. 定义日期边界
        LocalDateTime now = LocalDateTime.now();
        LocalDateTime startOfToday = now.toLocalDate().atStartOfDay(); // 今天 00:00:00
        // 本周一 00:00:00 (本周的开始)
        LocalDateTime startOfThisMonday = now.toLocalDate()
                .with(TemporalAdjusters.previousOrSame(DayOfWeek.MONDAY))
                .atStartOfDay();
        // 本月第一天 00:00:00 (本月的开始)
        LocalDateTime startOfMonth = now.toLocalDate().withDayOfMonth(1).atStartOfDay();



        // 2. 获取所有会话，按时间倒序排列
        //    (假设 Conversation 类有 createOn 字段，类型为 LocalDateTime 或 Date)
        Query query = new Query(Criteria.where("createBy").is(userId).and("botId").is(botId));
        query.with(Sort.by(Sort.Direction.DESC, "createOn")); // Ensure sorting

        List<Conversation> allConversations;
        try {
            allConversations = mongoTemplate.find(query, Conversation.class);
        } catch (Exception e) {
            return Collections.emptyMap(); // Return empty map on error
        }


        // 3. 初始化结果 Map (使用 LinkedHashMap 保持插入顺序: 今天, 本周, 本月, 更多)
        Map<String, List<Conversation>> groupedConversations = new LinkedHashMap<>();
        groupedConversations.put(KEY_TODAY, new ArrayList<>());
        groupedConversations.put(KEY_THIS_WEEK, new ArrayList<>());
        groupedConversations.put(KEY_THIS_MONTH, new ArrayList<>());
        groupedConversations.put(KEY_OLDER, new ArrayList<>());

        // 4. 遍历并分组
        for (Conversation conv : allConversations) {
            String createOnStr = conv.getCreateOn();
            DateTimeFormatter formatter = DateTimeFormatter.ofPattern("yyyy-MM-dd HH:mm:ss");

            // *** 使用 formatter 进行解析 ***
            LocalDateTime createOn = LocalDateTime.parse(createOnStr, formatter);
            if (createOn == null) {
                groupedConversations.get(KEY_OLDER).add(conv);
                continue; // Skip to next conversation
            }

            // 进行比较 (isAfter 或 isEqual 包含边界，isBefore 不包含)
            if (!createOn.isBefore(startOfToday)) { // >= startOfToday (今天)
                groupedConversations.get(KEY_TODAY).add(conv);
            } else if (!createOn.isBefore(startOfThisMonday)) { // >= startOfThisMonday AND < startOfToday (本周剩余时间)
                groupedConversations.get(KEY_THIS_WEEK).add(conv);
            } else if (!createOn.isBefore(startOfMonth)) { // >= startOfMonth AND < startOfThisMonday (本月剩余时间)
                groupedConversations.get(KEY_THIS_MONTH).add(conv);
            } else { // < startOfMonth (更早)
                groupedConversations.get(KEY_OLDER).add(conv);
            }
        }

        return groupedConversations;
    }

    /**
     * 删除指定会话
     * @param conversationId
     * @return
     */
    @Override
    public boolean deleteConversation(String conversationId) {
        //删除该会话下的历史聊天记录
        Query query = new Query(Criteria.where("conversationId").is(conversationId));
        mongoTemplate.remove(query, Message.class);

        Conversation conversation = mongoTemplate.findById(conversationId, Conversation.class);
        DeleteResult remove = mongoTemplate.remove(conversation);
        return remove.getDeletedCount()>0;
    }

    /**
     * 为会话重命名
     * @param conversationId
     * @param newName
     * @return
     */
    @Override
    public Conversation rename(String conversationId, String newName) {
        Conversation conversation = mongoTemplate.findById(conversationId, Conversation.class);
        conversation.setName(newName);
        return mongoTemplate.save(conversation);
    }


    /**
     * 获取指定想定的会话
     * @param userId
     * @param simulationId
     * @return
     */
    @Override
    public Conversation getConversationBySimulation(String userId, String simulationId,String botId) {
        Query query = new Query(Criteria.where("createBy").is(userId).and("simulationId").is(simulationId).and("botId").is(botId));
        Conversation conversation = mongoTemplate.findOne(query, Conversation.class);

        if(conversation == null){
            conversation = new Conversation();
            conversation.setCreateBy(userId);
            conversation.setBotId(botId);
            conversation.setSimulationId(simulationId);
            conversation.setCreateOn(TimeUtil.getCurrentTime());
            mongoTemplate.save(conversation);
        }
        return  conversation;
    }

    /**
     * 修改会话的名称
     * @param conversationId
     * @param title
     */
    @Override
    public void setTitle(String conversationId, String title) {
        Conversation conversation = mongoTemplate.findById(conversationId, Conversation.class);
        conversation.setName(title);
        mongoTemplate.save(conversation);
    }
}
