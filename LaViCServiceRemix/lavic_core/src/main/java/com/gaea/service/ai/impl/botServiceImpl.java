package com.gaea.service.ai.impl;

import com.gaea.ai.pojo.Bot;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.ai.BotService;
import com.gaea.util.CozeUtil;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.*;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.List;

/**
 * botServiceImpl
 * <p>
 *
 * @author LRR
 * @since 2025/2/28
 */
@Service
public class botServiceImpl implements BotService {
    @Autowired
    private MongoTemplate mongoTemplate;

    @Autowired
    private CozeUtil cozeUtil;

    /**
     * 添加机器人
     * @param botId
     * @return
     */
    @Override
    public ResponseResult saveBot(String botId) {
        Bot bot;
        try {
            bot = cozeUtil.getBotById(botId);
        } catch (IllegalStateException e) {
            return ResponseResult.error(e.getMessage());
        }
        if(bot!=null) {
            bot = mongoTemplate.save(bot);
            return ResponseResult.success(bot);
        }else{
            return ResponseResult.error("请检查机器人是否已发布！");
        }
    }

    /**
     * 分页获取所有机器人
     * @param pageNum
     * @param pageSize
     * @param name
     * @return
     */
    @Override
    public Page<Bot> getAllBot(String pageNum, String pageSize, String name) {
        Query query = new Query();

        if (name != null && !name.equals("")) {
            query.addCriteria(Criteria.where("name").is(name));
        }

        //获取总数量
        long count = mongoTemplate.count(query, Bot.class);

        Sort.Direction direction = Sort.Direction.ASC; // 默认为正序
        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize), direction, "simulationSig");
        query.with(pageable);

        List<Bot> bots = mongoTemplate.find(query, Bot.class);
        return new PageImpl<>(bots, pageable, count);
    }

    @Override
    public Bot getBotById(String botId) {
        return mongoTemplate.findById(botId, Bot.class);
    }
}
