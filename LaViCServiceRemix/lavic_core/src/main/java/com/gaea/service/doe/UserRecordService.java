package com.gaea.service.doe;

import com.gaea.doe.pojo.UserRecord;

/**
 * UserRecordService
 * <p>
 *
 * @author LRR
 * @since 2025/3/12
 */
public interface UserRecordService {

    UserRecord findByUserId(String userId);

    UserRecord saveUserRecord(UserRecord record);
}
