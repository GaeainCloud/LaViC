package com.gaea.controller.ai;

import com.gaea.ai.pojo.Message;
import com.gaea.ai.vo.MessageVo;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.ai.MessageService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;

import java.util.List;

/**
 * MessageController
 * <p>
 *
 * @author LRR
 * @since 2025/2/28
 */
@RestController
@Controller("message")
@Api(description = "消息控制器",tags = "消息控制器")
public class MessageController {
    @Autowired
    private MessageService messageService;


    /**
     * 聊天
     * @return
     */
    @PostMapping("chat")
    @ApiOperation("聊天")
    public SseEmitter chat(
            @RequestHeader("X-UserId") String userId,
            @RequestHeader("X-token") String token,
            @ModelAttribute  @ApiParam("机器人Id和要发送的消息") MessageVo msgVo
    ){
        SseEmitter emitter = new SseEmitter(0L);
        messageService.chat(emitter,msgVo,token,userId);
        return emitter;
    }


    /**
     * 根据会话Id获取消息
     * @param conversationId
     * @return
     */
    @GetMapping("getMsgByConversationId")
    @ApiOperation("根据会话Id获取消息")
    public ResponseResult getMsgByConversationId(@RequestParam(required = true) @ApiParam("会话id") String conversationId){
        List<Message> messages = messageService.getMsgByConversationId(conversationId);
        return ResponseResult.success(messages);
    }
}
