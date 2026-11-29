package com.gaea.service.impl;

import cn.hutool.http.HttpUtil;
import cn.hutool.json.JSONUtil;
import com.alibaba.fastjson.JSON;
import com.alibaba.fastjson.JSONObject;
import com.gaea.annotation.LogMethodOperation;
import com.gaea.cmo.util.JwtUtil;
import com.gaea.cmo.util.Md5Util;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.log.Module;
import com.gaea.log.ModuleAction;
import com.gaea.service.RoleService;
import com.gaea.service.TenantService;
import com.gaea.service.UserService;
import com.gaea.user.dto.PasswordDto;
import com.gaea.user.pojo.LoginUser;
import com.gaea.user.pojo.Role;
import com.gaea.user.pojo.Tenant;
import com.gaea.util.CenterUtil;
import com.gaea.util.CommonData;
import com.gaea.util.GitLabUtil;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.security.SecureRandom;
import java.util.*;

/**
 * @Description: 用户服务实现类：该类负责用户的CRUD操作、以及登录、是否为超级管理员等判断
 * @Author: lrr
 * @Date: 2022/01/13 15:43
 */
@Service
public class UserServiceImpl implements UserService {
    private static final SecureRandom PASSWORD_RANDOM = new SecureRandom();

    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private GitLabUtil gitLabUtil;
    @Autowired
    private CommonData commonData;
    @Autowired
    private RoleService roleService;
    @Autowired
    private TenantService tenantService;
    @Autowired
    private CenterUtil centerUtil;


    /**
     * 根据用户Id查询用户信息
     *
     * @param userId 用户Id
     * @return 查询到的用户信息
     */
    @Override
    public LoginUser getById(String userId) {
        return mongoTemplate.findById(userId, LoginUser.class);
    }


    /***
     * 登录：
     * 1、在controller层判断租户是否存在
     * 2、根据用户名（username）、密码（password）、租户ID（tenantId）查询用户
     *    注意：此处的用户中的租户ID为数组类型,即一个用户可以在多个租户中
     * 3、如果查询到的用户为空，则需要判断中央服务器中是否可用（在配置文件中进行配置）
     * 本地查询到的用户为空分以下情况：
     * 4、如果中央服务器可用，则调用中央服务器接口，查询用户信息
     * 5、如果中央服务器不可用，则返回错误信息
     *
     * @param userName 用户名
     * @param password 密码
     * @param tenantId 租户信息
     * @return 登录用户信息
     */
    @Override
    @LogMethodOperation(action = ModuleAction.LOGIN, module = Module.USER)
    public ResponseResult login(String userName, String password, String tenantId) {

        String encode = Md5Util.encodeByMd5(password);
        Query query = new Query(Criteria.where("username").is(userName)
                .and("password").is(encode));
        LoginUser loginUser = mongoTemplate.findOne(query, LoginUser.class);

        //如果本地的数据库中没有指定的数据，需要从中央服务器获取用户信息，并根据是否需要同步数据将中央服务器的数据存在本地
        Boolean centralServerEnable = centerUtil.centralServerEnable;
        Boolean centralServerSync = centerUtil.centralServerSync;

        if (centralServerEnable && loginUser == null) {
            //去中央服务器查询指定用户信息
            String url = centerUtil.centralServerUrl;
            // 构造请求参数
            Map<String, Object> paramMap = new HashMap<>();
            paramMap.put("userName", userName);
            paramMap.put("password", encode);
            String post = HttpUtil.post(url + "getUserByNameAndPwd", paramMap);
            //将post转换为json
            JSONObject jsonObject = null;
            try {
                jsonObject = JSON.parseObject(post);
            } catch (Exception e) {
                return ResponseResult.notFound("中央服务器与本地都没有该指定的用户信息！");
            }

            // 从 JSONObject 中获取 "data" 键对应的 JSON 字符串
            String data = jsonObject.getString("data");
            //获取返回的内容并转换为对象
            loginUser = JSON.parseObject(data, LoginUser.class);
        }

        if (loginUser == null) {
            return ResponseResult.notFound("用户名或密码错误");
        }

        if (loginUser.getIsDel()) {
            return ResponseResult.notFound("用户已被注销！");
        }

        String token = JwtUtil.createToken(loginUser.getId(), loginUser.getUsername());
        if (loginUser.isBuiltIn()) {
            if (centralServerSync) {
                //添加用户到本地数据库中
                mongoTemplate.save(loginUser);
            }
            return ResponseResult.success("管理员登录成功！", token);
        }

        Tenant tenant = mongoTemplate.findById(tenantId, Tenant.class);
        if(tenant == null || tenant.isDelete()){
            return ResponseResult.error("租户已被注销！");
        }


        List<String> tenantIds = loginUser.getTenantId();
        if (tenantIds == null || !tenantIds.contains(tenantId)) {
            return ResponseResult.notFound("请检查租户号");
        }

        if (centralServerSync) {
            //添加用户到本地数据库中
            mongoTemplate.save(loginUser);
        }

        return ResponseResult.success("登录成功！", token);

    }

    /**
     * 根据租户编号查询用户集合
     * <p>
     * 附：由于用户为软删除，所有此处查询需要查询未被删除的（idDel为false的）用户列表
     *
     * @return 用户列表
     */
    @Override
    public List<LoginUser> findUserByTenant(String tenantId) {
        Query query = new Query(Criteria.where("isDel").is(false));
        if (tenantId != null && !tenantId.equals("")) {
            query.addCriteria(Criteria.where("tenantId").in(tenantId));
        }
        List<LoginUser> loginUsers = mongoTemplate.find(query, LoginUser.class);
        return loginUsers;
    }

    /**
     * 添加用户:
     * 1、获取需要添加的用户信息
     * 2、对密码进行加密（此处使用的是Md5加密方法）、
     * 3、根据用户选择的角色id为用户带上角色名信息（登录时需要根据用户的角色信息来判断显示哪些菜单）、
     * <p>
     * 4、判断是否开启gitlab（后续可能会修改未javers）
     * 5、如果启动了gitlab，则需要为该用户创建一个gitlab账号，并获取该用户的gitlab令牌和id储存在数据库中
     * 需要根据用户所在的租户，在gitlab中把当前新建的用户放在指定的用户组中，为例保证同租户下的数据在gitlab中可以共享
     * 6、如果未启用则不需要上述4、5操作
     * <p>
     * 7、判断中央服务其是否可用：
     * 8、如果中央服务器可用，则需要把新增的用户同步新增在中央服务器中
     * <p>
     * 9、最后，将用户添加到本地数据库中
     *
     * @param loginUser 需要新增的用户信息
     * @return 新增之后的用户信息
     */
    @Override
    public LoginUser save(LoginUser loginUser) {
        String password = loginUser.getPassword();
        String encode = Md5Util.encodeByMd5(password);
        loginUser.setPassword(encode);


        //获取角色信息
        List<String> roleList = loginUser.getUserRoleId();

        if (roleList != null && !roleList.isEmpty()) {
            String roleName = "";
            for (String roleId : roleList) {
                Role role = roleService.getRoleId(roleId);
                roleName += role.getName();
            }

            loginUser.setRoleName(roleName);
        }

//        if (commonData.gitEnable) {
//            //添加gitlab账号
//            String gitUserId = gitLabUtil.createUser(loginUser);
//            System.out.println(gitUserId);
//            //创建gitLab令牌
//            String token = gitLabUtil.createUserToken(gitUserId, loginUser.getName());
//            loginUser.setGitLabUserId(gitUserId);
//            loginUser.setGitLabToken(token);
//
//            //获取用户下的租户
//            List<String> tenantIdList = loginUser.getTenantId();
//
//            for (String tenantId : tenantIdList) {
//                Tenant tenant = tenantService.getTenantById(tenantId);
//                String gitLabGroupId = tenant.getGitLabGroupId();
//                System.out.println(gitLabGroupId);
//                //设置用户的用户组
//                System.out.println(gitLabGroupId);
//                gitLabUtil.addUserToGroup(gitUserId, gitLabGroupId);
//            }
//        }

        //是否添加数据到中央服务器
        Boolean centralServerEnable = centerUtil.centralServerEnable;
        if (centralServerEnable) {
            System.out.println("添加数据到中央服务器");
            //添加用户到中央服务器
            String url = centerUtil.centralServerUrl + "saveUser";

            System.out.println(url);
            String loginUserString = JSONUtil.toJsonStr(loginUser);
            String post = HttpUtil.post(url, loginUserString);
            System.out.println(post);
        }

        return mongoTemplate.save(loginUser);
    }

    /**
     * 根据用户名查询用户
     *
     * @param loginUser 用户
     * @return 用户信息
     */
    @Override
    public boolean findUserByName(LoginUser loginUser) {
        //根据租户和用户名查询用户
        Query query = new Query(Criteria.where("username").is(loginUser.getUsername()).and("tenantId").in(loginUser.getTenantId()));
        List<LoginUser> loginUsers = mongoTemplate.find(query, LoginUser.class);

        if (loginUsers != null && !loginUsers.isEmpty()) {
            return false;
        }
        return true;
    }

    /**
     * 根据租户id和用户名查询未删除的用户集合
     *
     * @param tenantId 租户ID
     * @param userName 用户名
     * @return 用户列表
     */
    @Override
    public List<LoginUser> findUserByIdAndName(String tenantId, String userName) {
        // 构建查询对象
        Query query = new Query(Criteria.where("isDel").is(false));

        // 创建查询条件
        if (tenantId != null && !tenantId.equals("")) {
            query.addCriteria(Criteria.where("tenantId").is(tenantId));
        }

        // 如果用户名不为空，则添加用户名的模糊查询条件
        if (userName != null) {
            query.addCriteria(Criteria.where("username").regex(userName, "i")); // 使用正则表达式进行模糊查询，"i"表示不区分大小写
        }

        // 执行查询
        List<LoginUser> loginUsers = mongoTemplate.find(query, LoginUser.class);

        return loginUsers;
    }

    /**
     * 根据id查询用户
     *
     * @param userId 用户id
     * @return 用户信息
     */
    @Override
    public LoginUser findUserById(String userId) {
        return mongoTemplate.findById(userId, LoginUser.class);
    }


    /**
     * 208项目需要的登录逻辑
     *
     * @param userName 用户名
     * @return 用户信息
     */
    @Override
    public LoginUser login208(String userName) {

        // 创建查询条件
        Criteria criteria = Criteria.where("username").is(userName).and("isDel").is(false);

        // 构建查询对象
        Query query = new Query(criteria);

        // 执行查询
        LoginUser user = mongoTemplate.findOne(query, LoginUser.class);

        return user;
    }


    /**
     * 更新用户信息
     * 1、判断中央服务器是否开启
     * 2、如果中央服务器开启的情况下，需要先将新的用户信息更新到中央服务器中再跟新本地的数据库中的信息
     *
     * @param loginUser 新的用户信息
     * @return 更新后的用户信息
     */
    @Override
    public LoginUser updateUser(LoginUser loginUser) {
        List<String> roleList = loginUser.getUserRoleId();
        if (roleList != null && !roleList.isEmpty()) {
            String roleName = "";
            for (String roleId : roleList) {
                Role role = roleService.getRoleId(roleId);
                roleName += role.getName();
            }

            loginUser.setRoleName(roleName);
        }
        //是否添加数据到中央服务器
        Boolean centralServerEnable = centerUtil.centralServerEnable;
        if (centralServerEnable) {
            System.out.println("添加数据到中央服务器");
            //添加用户到中央服务器
            String url = centerUtil.centralServerUrl + "updateUser";

            System.out.println(url);
            String loginUserString = JSONUtil.toJsonStr(loginUser);
            String post = HttpUtil.post(url, loginUserString);
            System.out.println(post);
        }
        return mongoTemplate.save(loginUser);
    }

    /**
     * 判断用户是否为超级管理员
     *
     * @param userId 用户ID
     * @return 是否未超级管理员 true是 false不是
     */
    @Override
    public boolean isSuperAdmin(String userId) {
        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
        if (user == null || Boolean.TRUE.equals(user.getIsDel()) || user.getUserRoleId() == null) {
            return false;
        }
        List<String> userRoleId = user.getUserRoleId();
        List<Role> roles = roleService.getRolesByIds(userRoleId);
        for (Role role : roles) {
            if (role.getName().equals("超级管理员"))
                return true;
        }
        return false;
    }

    /**
     * 创建指定用户的gitLab账号
     * 1、判断当前服务中是否配置了开启gitlab服务。如果没有配置则不能进行后续操作
     * 2、如果配置了开启gitlab服务，由于创建gitlab账号后需要把用户的信息放在指定的gitlab用户组中，所以需要先判断该用户绑定的租户是否已经创建gitlab用户组
     * 3、如果没有科绑定的用户组需要返回给前端提示信息
     * 4、如果绑定的用户组已经创建，则调用gitlab服务创建用户
     *
     * @param userId 用户Id
     * @return 创建的提示信息
     */
    @Override
    public ResponseResult createGitLabUser(String userId) {
        Boolean gitEnable = commonData.gitEnable;
        if (!gitEnable) {
            return ResponseResult.warn("当前服务未开启gitlab服务，无法创建gitlab账号");
        }

        LoginUser loginUser = mongoTemplate.findById(userId, LoginUser.class);
        //获取用户下的租户
        List<String> tenantIdList = loginUser.getTenantId();
        for (String tenantId : tenantIdList) {
            Tenant tenant = tenantService.getTenantById(tenantId);
            String gitLabGroupId = tenant.getGitLabGroupId();
            if (gitLabGroupId == null) {
                return ResponseResult.warn("该用户绑定的租户没有gitlab用户组");
            }
        }
        //添加gitlab账号
        String gitUserId = gitLabUtil.createUser(loginUser);
        //创建gitLab令牌
        String token = gitLabUtil.createUserToken(gitUserId, loginUser.getName());
        loginUser.setGitLabUserId(gitUserId);
        loginUser.setGitLabToken(token);

        for (String tenantId : tenantIdList) {
            Tenant tenant = tenantService.getTenantById(tenantId);
            String gitLabGroupId = tenant.getGitLabGroupId();
            System.out.println(gitLabGroupId);
            gitLabUtil.addUserToGroup(gitUserId, gitLabGroupId);
        }
        mongoTemplate.save(loginUser);
        return ResponseResult.success("创建成功");
    }

    /**
     * 修改指定用户的密码
     * 1、根据Id查询用户是否存在，如果不存在则不需要进行后续操作
     * 2、根据Id查询用户，获取用户名和密码，与前端传入的旧密码进行比对，如果比对失败则返回错误信息
     * 3、如果比对成功，则对新密码进行加密。
     * 4、判断中央服务器是否开启
     * 5、如果中央服务器开启，则将用户信息发送到中央服务器，由中央服务器进行密码修改。
     * 6、如果中央服务器关闭，则直接修改用户密码
     *
     * @param passwordto 密码信息（旧密码用于验证，验证通过后修改密码）
     * @return 提示信息
     */
    @Override
    public ResponseResult updatePassword(PasswordDto passwordto, String userId) {

        //获取用户
        LoginUser loginUser = findUserById(userId);

        if (loginUser == null) {
            return ResponseResult.error("用户不存在");
        }

        //获取旧密码
        String oldPassword = passwordto.getOldPassword();
        String oldPwd = Md5Util.encodeByMd5(oldPassword);
        if (!oldPwd.equals(loginUser.getPassword())) {
            return ResponseResult.error("旧密码错误!");
        }

        //获取新密码
        String newPassword = passwordto.getNewPassword();
        System.out.println("新密码" + newPassword);
        String newPwd = Md5Util.encodeByMd5(newPassword);
        loginUser.setPassword(newPwd);


        Boolean centralServerEnable = centerUtil.centralServerEnable;
        if (centralServerEnable) {
            System.out.println("修改数据到中央服务器");
            //添加用户到中央服务器
            String url = centerUtil.centralServerUrl + "updateUser";

            System.out.println(url);
            String loginUserString = JSONUtil.toJsonStr(loginUser);
            String post = HttpUtil.post(url, loginUserString);
            System.out.println(post);
        }
        mongoTemplate.save(loginUser);

        return ResponseResult.success("修改成功");
    }

    /**
     * 获取当前租户已经分配的DoE总数
     *
     * @param tenantIds 当前登录的用户所在的租户列表
     * @return
     */
    @Override
    public int getDoeNum(List<String> tenantIds) {
        // 构建查询对象
        Query query = new Query(Criteria.where("isDel").is(false));

        // 创建查询条件
        query.addCriteria(Criteria.where("tenantId").in(tenantIds));

        List<LoginUser> loginUsers = mongoTemplate.find(query, LoginUser.class);
        int totalDoeMaxRunNum = loginUsers.stream()
                .mapToInt(LoginUser::getDoeMaxRunNum) // 将 DoeMaxRunNum 转换为 int 流
                .sum();

        //获取当前租户可分配的总数
        List<Tenant> tenants = tenantService.getTenantByIds(tenantIds);
        int totalDoeNum = tenants.stream()
                .mapToInt(Tenant::getDoeMaxRunNum) // 将 DoeMaxRunNum 转换为 int 流
                .sum();

        //可用DOE数量
        int index = totalDoeNum - totalDoeMaxRunNum;

        return index;
    }

    /**
     * 删除用户
     * @param userId
     * @return
     */
    @Override
    public LoginUser updateDeleteStatus(String userId,boolean status) {
        LoginUser user  = mongoTemplate.findById(userId,LoginUser.class);
        user.setIsDel(status);
        user = mongoTemplate.save(user);
        return user;
    }

    @Override
    public Page<LoginUser> getAllUser(String pageNum, String pageSize, String tenantId, String userName) {
        // 构建查询对象
        Query query = new Query();

        // 创建查询条件
        if (tenantId != null && !tenantId.equals("")) {
            query.addCriteria(Criteria.where("tenantId").is(tenantId));
        }

        // 如果用户名不为空，则添加用户名的模糊查询条件
        if (userName != null) {
            query.addCriteria(Criteria.where("username").regex(userName, "i")); // 使用正则表达式进行模糊查询，"i"表示不区分大小写
        }

        // 执行查询

        long count = mongoTemplate.count(query, LoginUser.class);

        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
        query.with(pageable);

        List<LoginUser> loginUsers = mongoTemplate.find(query, LoginUser.class);


        return new PageImpl<>(loginUsers, pageable, count);
    }

    @Override
    public ResponseResult resetPwd(String userId) {
        //获取用户
        LoginUser loginUser = findUserById(userId);

        if (loginUser == null) {
            return ResponseResult.error("用户不存在");
        }

        byte[] passwordBytes = new byte[12];
        PASSWORD_RANDOM.nextBytes(passwordBytes);
        String newPassword = Base64.getUrlEncoder().withoutPadding().encodeToString(passwordBytes);
        String newPwd = Md5Util.encodeByMd5(newPassword);
        loginUser.setPassword(newPwd);

        Boolean centralServerEnable = centerUtil.centralServerEnable;
        if (centralServerEnable) {
            System.out.println("修改数据到中央服务器");
            //添加用户到中央服务器
            String url = centerUtil.centralServerUrl + "updateUser";

            System.out.println(url);
            String loginUserString = JSONUtil.toJsonStr(loginUser);
            HttpUtil.post(url, loginUserString);
        }

        mongoTemplate.save(loginUser);

        return ResponseResult.success("密码已重置", Collections.singletonMap("newPassword", newPassword));
    }

    @Override
    @LogMethodOperation(action = ModuleAction.WECHATLOGIN, module = Module.USER)
    public ResponseResult findOrCreateByOpenId(String openId, java.util.Map<String, Object> userInfo) {
        // 1. 查询是否已存在绑定该openId的用户
        Query query = new Query(Criteria.where("username").is(openId)); // 以openId作为唯一用户名
        LoginUser user = mongoTemplate.findOne(query, LoginUser.class);
        if (user != null) {
            String token = JwtUtil.createToken(user.getId(), user.getUsername());
            return ResponseResult.success(token);
        }

        System.out.println(userInfo.toString());
        // 2. 不存在则自动注册
        List<String> tenants = new ArrayList<String>();
        tenants.add("000010");


        List<String> camps = new ArrayList<String>();
        camps.add("camp_225128854667210752");

        List<String> adminRoleId = new ArrayList<String>();
        adminRoleId.add("2b329904-a83a-4b57-aa0a-9e0471f3e68c");

        user = new LoginUser();
        user.setId(openId);
        user.setOpenId(openId);
        user.setTenantId(tenants);
        user.setUsername(openId);
        user.setName((String) userInfo.getOrDefault("nickname", "微信用户"));
        user.setAvatar((String) userInfo.getOrDefault("headimgurl", null));
        user.setCamps(camps);
        user.setUserRoleId(adminRoleId);
        user.setPassword("ca83a96c6244d157c5463e9184966e39");
        user.setIsDel(false);
        user.setBuiltIn(false);
        // 可根据业务需要设置默认租户、角色等

        user = mongoTemplate.save(user);

        String token = JwtUtil.createToken(user.getId(), user.getUsername());

        return ResponseResult.success(token);
    }
}
