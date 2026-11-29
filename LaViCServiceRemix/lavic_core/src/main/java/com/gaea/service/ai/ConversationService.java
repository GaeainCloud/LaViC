package com.gaea.service.ai;

import com.gaea.ai.pojo.Conversation;
import com.gaea.cmo.util.ResponseResult;

import java.util.List;
import java.util.Map;

/**
 * ConversationService
 * <p>
 *
 * @author LRR
 * @since 2025/4/22
 */
public interface ConversationService {
    /**
     * 新建会话
     * @param userId
     * @return
     */
    Conversation saveConversation(String userId,String botId);

    /**
     * 按照创建日期返回指定用户创建的所有会话
     * @param userId
     * @return
     */
    Map<String, List<Conversation>> getAllConversation(String userId,String botId);


    /**
     * 删除指定会话
     * @param conversationId
     * @return
     */
    boolean deleteConversation(String conversationId);

    /**
     * 为会话重命名
     * @param conversationId
     * @param newName
     * @return
     */
    Conversation rename(String conversationId, String newName);

    /**
     * 获取指定模拟的会话
     * @param userId
     * @param simulationId
     * @return
     */
    Conversation getConversationBySimulation(String userId, String simulationId,String botId);

    /**
     * 修改会话的标题
     * @param conversationId
     * @param title
     */
    void setTitle(String conversationId, String title);
}
