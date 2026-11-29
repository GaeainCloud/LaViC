package com.gaea.service.doe.impl;
import com.gaea.doe.pojo.UserRecord;
import com.gaea.service.doe.UserRecordService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.stereotype.Service;

/**
 * UserRecordServiceImpl
 * <p>
 *
 * @author LRR
 * @since 2025/3/12
 */
@Service
public class UserRecordServiceImpl implements UserRecordService {
    @Autowired
    private MongoTemplate mongoTemplate;

    /**
     * 根据Id查询用户启动记录
     * @param userId
     * @return
     */
    @Override
    public UserRecord findByUserId(String userId) {
        return mongoTemplate.findById(userId,UserRecord.class);
    }


    /**
     * 保存用户运行记录
     * @param record
     * @return
     */
    @Override
    public UserRecord saveUserRecord(UserRecord record) {
        return mongoTemplate.save(record);
    }
}
