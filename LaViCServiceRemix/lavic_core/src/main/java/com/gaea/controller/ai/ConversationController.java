package com.gaea.controller.ai;

import com.gaea.ai.pojo.Conversation;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.ai.ConversationService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.List;
import java.util.Map;

/**
 * ConversationController
 * <p>
 *
 * @author LRR
 * @since 2025/4/22
 */
@RestController
@Controller("conversation")
@Api(description = "聊天会话", tags = "聊天会话")
public class ConversationController {
    @Autowired
    private ConversationService conversationService;


    /**
     * 新建会话
     *
     * @param userId
     * @return
     */
    @PostMapping("saveConversation")
    @ApiOperation("新建会话")
    public ResponseResult saveConversation(@RequestHeader("X-UserId") String userId,
                                           @RequestParam @ApiParam("botId")String botId) {
        Conversation conversation = conversationService.saveConversation(userId,botId);
        return ResponseResult.success(conversation);
    }


    /**
     * 获取当前登录的用户创建的所有会话
     *
     * @param userId
     * @return
     */
    @GetMapping("getAllConversation")
    @ApiOperation("获取当前登录的用户创建的所有会话")
    public ResponseResult getAllConversation(@RequestHeader("X-UserId") String userId,
                                             @RequestParam @ApiParam("botId")String botId) {
        Map<String, List<Conversation>> conversations = conversationService.getAllConversation(userId,botId);
        return ResponseResult.success(conversations);
    }


    /**
     * 根据想定id和用户查询会话
     *
     * @param userId
     * @return
     */
    @GetMapping("getConversationBySimulation")
    @ApiOperation("根据想定id和用户查询会话")
    public ResponseResult getConversationBySimulation(@RequestHeader("X-UserId") String userId,
                                             @RequestParam @ApiParam("botId")String simulationId,
                                             @RequestParam @ApiParam("botId")String botId
                                                      ) {
        Conversation conversation = conversationService.getConversationBySimulation(userId,simulationId,botId);
        return ResponseResult.success(conversation);
    }

    /**
     * 重命名会话
     * @param conversationId
     * @param newName
     * @return
     */
    @GetMapping("rename")
    @ApiOperation("重命名")
    public  ResponseResult rename(@RequestParam @ApiParam("会话Id")String conversationId,
                                  @RequestParam @ApiParam("会话名称")String newName){
        Conversation conversation = conversationService.rename(conversationId,newName);
        return ResponseResult.success(conversation);
    }


    /**
     * 删除指定会话
     *
     * @param conversationId
     * @return
     */
    @PostMapping("deleteConversation")
    @ApiOperation("删除指定会话")
    public ResponseResult deleteConversation(@RequestParam(required = true) @ApiParam("会话id") String conversationId) {
        boolean flag = conversationService.deleteConversation(conversationId);
        if (flag) {
            return ResponseResult.success("删除成功");
        }
        return ResponseResult.none("删除失败");
    }

}
