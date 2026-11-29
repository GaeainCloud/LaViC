package com.gaea.service.log.impl;

import com.gaea.service.log.LogService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.stereotype.Service;

/**
 * LogServiceImpl
 * <p>
 *
 * @author LRR
 * @since 2025/3/26
 */
@Service
public class LogServiceImpl implements LogService {
    @Autowired
    private MongoTemplate mongoTemplate;





}
