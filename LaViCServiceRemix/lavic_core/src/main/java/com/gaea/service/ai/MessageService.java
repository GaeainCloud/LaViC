package com.gaea.service.ai;


import com.gaea.ai.pojo.Message;
import com.gaea.ai.vo.MessageVo;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;

import java.util.List;

/**
 * MessageService
 * <p>
 *
 * @author LRR
 * @since 2025/2/28
 */
public interface MessageService {
    /**
     * ；聊天并储存聊天记录
     * @param emitter
     * @param msgVo
     * @param token
     */
    void chat(SseEmitter emitter, MessageVo msgVo,String token,String userId);

    List<Message> getMsgByConversationId(String conversationId);
}
