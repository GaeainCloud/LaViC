package com.gaea.controller.ai;

import com.gaea.ai.pojo.Bot;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.ai.BotService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.RequestParam;
import org.springframework.web.bind.annotation.RestController;

/**
 * BotController
 * <p>
 *
 * @author LRR
 * @since 2025/2/28
 */
@RestController
@Controller("bot")
@Api(description = "cozeBot控制器",tags = "cozeBot控制器")
public class BotController {
    @Autowired
    private BotService botService;


    /**
     * 添加机器人
     * 此处只需要添机器人的Id,
     * 根据机器人的Id去Coze中查询该机器人的详细信息添加到数据库中
     * @param botId 机器人ID
     * @return 添加结果
     */
    @PostMapping("saveBot")
    @ApiOperation("添加机器人")
    public ResponseResult saveBot(@RequestParam @ApiParam("机器人Id") String botId){
        return  botService.saveBot(botId);
    }


    /**
     * 分页获取所有的机器人
     * @return
     */
    @GetMapping("getAllBot")
    @ApiOperation("分页获取所有的机器人")
    public ResponseResult getAllBot(@RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") String pageNum,
                                    @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") String pageSize,
                                    @RequestParam(required = false) @ApiParam("机器人名称") String name){
        Page<Bot> botList = botService.getAllBot(pageNum,pageSize,name);
        return ResponseResult.success(botList);
    }
}
