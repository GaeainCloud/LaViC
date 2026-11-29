package com.gaea.service.ai;


import com.gaea.ai.pojo.Bot;
import com.gaea.cmo.util.ResponseResult;
import org.springframework.data.domain.Page;

/**
 * BotService
 * <p>
 *
 * @author LRR
 * @since 2025/2/28
 */
public interface BotService {


    ResponseResult saveBot(String botId);

    Page<Bot> getAllBot(String pageNum, String pageSize, String name);

    Bot getBotById(String botId);
}
