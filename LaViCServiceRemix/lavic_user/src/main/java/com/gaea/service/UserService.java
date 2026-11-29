package com.gaea.service;


import com.gaea.cmo.util.ResponseResult;
import com.gaea.user.dto.PasswordDto;
import com.gaea.user.pojo.LoginUser;
import org.springframework.data.domain.Page;

import java.util.List;


/**
 * @Description: 用户服务接口
 * @Author: lrr
 * @Date: 2023/01/30 15:43
 */
public interface UserService {

    LoginUser getById(String userId);

    ResponseResult login(String userName, String password, String tenantId);

    List<LoginUser> findUserByTenant(String tenantId);

    LoginUser save(LoginUser loginUser);

    boolean findUserByName(LoginUser loginUser);

    List<LoginUser> findUserByIdAndName(String tenantId, String userName);

    LoginUser findUserById(String userId);

    LoginUser login208(String userName);

    LoginUser updateUser(LoginUser loginUser);

    boolean isSuperAdmin(String userId);

    ResponseResult createGitLabUser(String userId);

    ResponseResult updatePassword(PasswordDto passwordDto, String userId);

    int getDoeNum(List<String> tenantId);

    LoginUser updateDeleteStatus(String userId,boolean status);

    Page<LoginUser> getAllUser(String pageNum, String pageSize, String tenantId, String userName);

    ResponseResult resetPwd(String userId);

    /**
     * 根据微信openid查找或创建用户
     */
    ResponseResult findOrCreateByOpenId(String openId, java.util.Map<String, Object> userInfo);
}
