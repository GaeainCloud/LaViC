package com.gaea.controller;

import com.gaea.cmo.exception.BusinessException;
import com.gaea.cmo.exception.ErrorCode;
import com.gaea.cmo.util.CryptoUtility;
import com.gaea.cmo.util.JwtUtil;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.cmo.util.UniqueCode;
import com.gaea.service.UserService;
import com.gaea.user.dto.PasswordDto;
import com.gaea.user.pojo.LoginUser;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.web.client.RestTemplate;
import org.springframework.web.util.UriComponentsBuilder;

import java.io.UnsupportedEncodingException;
import java.io.IOException;
import java.util.List;
import java.util.Map;
import java.util.HashMap;
import com.fasterxml.jackson.databind.ObjectMapper;
import javax.servlet.http.HttpServletResponse;
import javax.servlet.http.HttpSession;

/**
 * @Description: 用户控制器：该类负责用户的CRUD操作、
 * @Author: lrr
 * @Date: 2022/12/18 15:43
 */
@RestController
@Controller("/ground/user-ground/v2")
@Api(value = "UserController", description = "用户控制器", tags = "用户控制器")
public class UserController {
    private static final Logger log = LoggerFactory.getLogger(UserController.class);

    @Autowired
    private UserService userService;

    @Value("${wechat.appid}")
    private String wechatAppId;
    @Value("${wechat.secret}")
    private String wechatSecret;
    @Value("${wechat.redirect_uri}")
    private String wechatRedirectUri;

    @Value("${wechat.redirect_uri2}")
    private String wechatRedirectUri2;


    /**
     * 登录
     * 测试传参为账号和密码
     * 正式运行须先判断验证码
     *
     * @param userName 用户名
     * @param password 密码
     * @param tenantId 租户号
     * @return 登录状态
     */
    @PostMapping("login")
    @ApiOperation("登录")
    public ResponseResult login(@RequestParam @ApiParam("账号") String userName,
                                @RequestParam @ApiParam("密码") String password,
                                @RequestParam @ApiParam("密码") String tenantId) {

        //根据账号、密码、租户id查询用户
        ResponseResult result = userService.login(userName, password, tenantId);
        return result;
    }

    /**
     * 添加用户
     *
     * @param loginUser the login user
     * @return response result
     */
    @PostMapping("saveUser")
    @ApiOperation("添加用户")
    public ResponseResult saveUser(@RequestBody @ApiParam("用户对象") LoginUser loginUser) {
        boolean flag = userService.findUserByName(loginUser);
        if (!flag) {
            return ResponseResult.error("用户名在该租户下已存在");
        }

        //获取当前租户已分配的DoE数量
        int doeNum = userService.getDoeNum(loginUser.getTenantId());

        if(doeNum<=0 ||loginUser.getDoeMaxRunNum()>doeNum){
            return ResponseResult.error("当前用户所在的租户可分配的DoE数量不足：" + doeNum);
        }

        LoginUser user = userService.save(loginUser);

        if (user != null) {
            return ResponseResult.success("添加成功");
        } else {
            return ResponseResult.error("添加失败");
        }
    }


    /**
     * 添加用户
     *
     * @param userId the user id
     * @return response result
     */
    @PostMapping("createGitLabUser")
    @ApiOperation("创建gitLab账号")
    public ResponseResult createGitLabUser(@RequestParam @ApiParam("用户对象") String userId) {
        ResponseResult result = userService.createGitLabUser(userId);
        return ResponseResult.success(result);
    }


    /**
     * 修改用户
     *
     * @param loginUser the login user
     * @return response result
     */
    @PostMapping("updateUser")
    @ApiOperation("修改用户")
    public ResponseResult updateUser(@RequestBody @ApiParam("用户对象") LoginUser loginUser) {
//        String password = loginUser.getPassword();
//        String encode = Md5Util.encodeByMd5(password);
//        loginUser.setPassword(encode);
        //获取当前租户已分配的DoE数量
        int doeNum = userService.getDoeNum(loginUser.getTenantId());

        if(doeNum<=0 ||loginUser.getDoeMaxRunNum()>doeNum){
            return ResponseResult.error("当前用户所在的租户可分配的DoE数量不足：" + doeNum);
        }

        LoginUser user = userService.updateUser(loginUser);
        if (user != null) {
            return ResponseResult.success(user);
        } else {
            return ResponseResult.error("修改失败");
        }
    }

    /**
     * 修改密码
     *
     * @param passwordto the login user
     * @return response result
     */
    @PostMapping("updatePassword")
    @ApiOperation("修改密码")
    public ResponseResult updatePassword(@RequestBody @ApiParam("用户对象") PasswordDto passwordto,
                                         @RequestHeader("X-UserId") String userId) {
        ResponseResult responseResult = userService.updatePassword(passwordto, userId);
        return responseResult;
    }

    /**
     * 重置密码
     *
     * @return response result
     */
    @PostMapping("resetPassword")
    @ApiOperation("重置密码")
    public ResponseResult resetPassword(@RequestParam @ApiParam("需要修改的用户ID") String userId,
                                        @RequestHeader(value = "X-token", required = false) String token,
                                        HttpServletResponse response) {
        String operatorId = JwtUtil.getUserId(token);
        if (operatorId == null || operatorId.isEmpty()) {
            return ResponseResult.fail("登录凭据无效，请重新登录");
        }
        if (!userService.isSuperAdmin(operatorId)) {
            return ResponseResult.fail("仅超级管理员可以重置密码");
        }
        response.setHeader("Cache-Control", "no-store");
        return userService.resetPwd(userId);
    }

    /**
     * 假删除用户
     *
     * @param userId the user id
     * @return response result
     */
    @PostMapping("deleteUser")
    @ApiOperation("注销用户")
    public ResponseResult deleteUser(@RequestParam @ApiParam("用户ID") String userId) {
        LoginUser user = userService.updateDeleteStatus(userId,true);
        if (user.getIsDel()) {
            return ResponseResult.success("注销成功",null);
        } else {
            return ResponseResult.none("注销失败");
        }
    }


    /**
     * 假删除用户
     *
     * @param userId the user id
     * @return response result
     */
    @PostMapping("activateUser")
    @ApiOperation("激活用户")
    public ResponseResult activateUser(@RequestParam @ApiParam("用户ID") String userId) {
        LoginUser user = userService.updateDeleteStatus(userId,false);
        if (!user.getIsDel()) {
            return ResponseResult.success("激活成功",null);
        } else {
            return ResponseResult.none("激活失败");
        }
    }


    /**
     * 根据Id名查询用户
     *
     * @param userId the user id
     * @return response result
     */
    @GetMapping("/findUserById")
    @ApiOperation("根据Id名查询用户")
    public ResponseResult findUserById(@ApiParam("用户名") @RequestParam String userId) {
        LoginUser user = userService.findUserById(userId);
        return ResponseResult.success(user);
    }


    /**
     * 根据租户编号
     * 用户名模糊查询用户集合
     *
     * @param tenantId the tenant id
     * @param userName the user name
     * @return response result
     */
    @GetMapping("/findUserByTenant")
    @ApiOperation("根据租户编号和用户名查询用户集合")
    public ResponseResult findUserByTenant(
            @ApiParam("租户编号") @RequestParam(required = false, defaultValue = "") String tenantId,
            @RequestParam(required = false) @ApiParam("用户名") String userName) {
        List<LoginUser> users = userService.findUserByIdAndName(tenantId, userName);
        return ResponseResult.success(users);
    }


    /**
     * 根据租户编号
     * 用户名模糊查询用户集合
     *
     * @param tenantId the tenant id
     * @param userName the user name
     * @return response result
     */
    @GetMapping("/getAllUser")
    @ApiOperation("查询所有用户")
    public ResponseResult getAllUser(
            @RequestParam(required = true, defaultValue = "1") @ApiParam(value = "当前页码") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam(value = "每页条数") String pageSize,
            @ApiParam("租户编号") @RequestParam(required = false, defaultValue = "") String tenantId,
            @RequestParam(required = false) @ApiParam("用户名") String userName) {
        Page<LoginUser> users = userService.getAllUser(pageNum,pageSize,tenantId, userName);
        return ResponseResult.success(users);
    }





    /**
     * 获取授权码
     *
     * @param phoneNumber the phone number
     * @return code
     */
    @GetMapping("getCode")
    @ApiOperation("获取授权码")
    public ResponseResult getCode(@RequestParam @ApiParam("电话号码") String phoneNumber) {
        //String timeEpoch = "1626361234";
        Long timeEpoch = System.currentTimeMillis();

        System.out.println(timeEpoch);

        try {
            String encrypted = CryptoUtility.encrypt(phoneNumber, timeEpoch.toString() + "10");
            System.out.println("授权码 Encrypted: " + encrypted);
            return ResponseResult.success(encrypted);
        } catch (Exception e) {
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "Failed to generate auth code", e);
        }
    }


    /**
     * 获取设备授权码
     *
     * @param softwareProduct the software product
     * @param phoneNumber     the phone number
     * @param deviceCode      the device code
     * @param epochTime       the epoch time
     * @return device code
     */
    @GetMapping("getDeviceCode")
    @ApiOperation("获取设备授权码")
    public ResponseResult getDeviceCode(@RequestParam @ApiParam("软件产品") String softwareProduct,
                                        @RequestParam @ApiParam("电话号码") String phoneNumber,
                                        @RequestParam @ApiParam("设备标识码") String deviceCode,
                                        @RequestParam @ApiParam("过期时间") String epochTime
    ) {
        String param = softwareProduct + "|" + phoneNumber + "|" + deviceCode + "|" + epochTime + "|" + UniqueCode.generate();

        try {
            String encrypted = CryptoUtility.encrypt(phoneNumber, param);
            System.out.println("授权码 Encrypted: " + encrypted);
            return ResponseResult.success(encrypted);
        } catch (Exception e) {
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "Failed to generate device auth code", e);
        }
    }


    /**
     * 解析token
     *
     * @return response result
     */
    @GetMapping("decodeToken")
    @ApiOperation("解析token获取用户id")
    public ResponseResult decodeToken(@RequestHeader("X-UserId") String userId) {
        return ResponseResult.success(userId);
    }


    /**
     * 修改军标显示状态
     *
     * @param userId the user id
     * @param status the status
     * @return response result
     */
    @PostMapping("updateMilitaryStandard")
    @ApiOperation("修改军标状态")
    public ResponseResult updateMilitaryStandard(
            @RequestHeader("X-UserId") String userId,
            @RequestParam @ApiParam("军标状态") String status) {
        LoginUser loginUser = userService.findUserById(userId);
        loginUser.setShowMilitaryStandard(status);
        LoginUser user = userService.updateUser(loginUser);
        if (user != null) {
            return ResponseResult.success(user);
        } else {
            return ResponseResult.error("修改失败");
        }
    }


    /**
     * 修改军标显示状态
     *
     * @param userId the user id
     * @param status the status
     * @return response result
     */
    @PostMapping("updateProtocolStack")
    @ApiOperation("修改协议栈状态")
    public ResponseResult updateProtocolStack(
            @RequestHeader("X-UserId") String userId,
            @RequestParam @ApiParam("协议栈状态") Boolean status) {
        LoginUser loginUser = userService.findUserById(userId);
        loginUser.setShowProtocolStack(status);
        LoginUser user = userService.updateUser(loginUser);
        if (user != null) {
            return ResponseResult.success(user);
        } else {
            return ResponseResult.error("修改失败");
        }
    }

    /**
     * 修改地图图层
     *
     * @param userId the user id
     * @param mapLayer the status
     * @return response result
     */
    @PostMapping("updateMapLayer")
    @ApiOperation("修改地图图层")
    public ResponseResult updateMapLayer(
            @RequestHeader("X-UserId") String userId,
            @RequestParam @ApiParam("图层") String  mapLayer) {
        LoginUser loginUser = userService.findUserById(userId);
        loginUser.setMapLayer(mapLayer);
        LoginUser user = userService.updateUser(loginUser);
        if (user != null) {
            return ResponseResult.success(user);
        } else {
            return ResponseResult.error("修改失败");
        }
    }


    /**
     * 修改模式
     *
     * @param userId the user id
     * @param mode the status
     * @return response result
     */
    @PostMapping("updateSysMode")
    @ApiOperation("修改模式")
    public ResponseResult updateSysMode(
            @RequestHeader("X-UserId") String userId,
            @RequestParam @ApiParam("图层") String  mode) {
        LoginUser loginUser = userService.findUserById(userId);
        loginUser.setSysMode(mode);
        LoginUser user = userService.updateUser(loginUser);
        if (user != null) {
            return ResponseResult.success(user);
        } else {
            return ResponseResult.error("修改失败");
        }
    }


    /**
     * 修改阵营颜色显示状态
     *
     * @param userId      the user id
     * @param colorStatus the status
     * @return response result
     */
    @PostMapping("updateCampColor")
    @ApiOperation("修改阵营颜色状态")
    public ResponseResult updateCampColor(
            @RequestHeader("X-UserId") String userId,
            @RequestParam @ApiParam("颜色状态") Boolean colorStatus) {
        LoginUser loginUser = userService.findUserById(userId);
        loginUser.setEnableColor(colorStatus);
        LoginUser user = userService.updateUser(loginUser);
        if (user != null) {
            return ResponseResult.success(user);
        } else {
            return ResponseResult.error("修改失败");
        }
    }

    /**
     * 根据Id名查询用户
     *
     * @param userId the user id
     * @return response result
     */
    @GetMapping("/findUserByToken")
    @ApiOperation("查询用户")
    public ResponseResult findUserByToken(@RequestHeader("X-UserId") String userId) {
        LoginUser user = userService.findUserById(userId);
        return ResponseResult.success(user);
    }


    /**
     * 判断用户是否为超级管理员
     *
     * @param userId the user id
     * @return response result
     */
    @GetMapping("/isSuperAdmin")
    @ApiOperation("查询用户")
    public ResponseResult isSuperAdmin(@RequestHeader("X-UserId") String userId) {
        boolean flag = userService.isSuperAdmin(userId);
        return ResponseResult.success(flag);
    }

    /**
     * 检查微信登录状态（用于前端轮询）
     *
     * @param state 登录状态标识
     * @return response result
     */
    @GetMapping("/wechat/check-status")
    @ApiOperation("检查微信登录状态")
    public ResponseResult checkWeChatLoginStatus(@RequestParam String state, HttpSession session) {
        try {
            String loginState = (String) session.getAttribute("wechat_login_state_" + state);
            if (loginState == null) {
                return ResponseResult.error("登录状态不存在或已过期");
            }
            
            if ("success".equals(loginState)) {
                String token = (String) session.getAttribute("wechat_login_token_" + state);
                Long loginTime = (Long) session.getAttribute("wechat_login_time_" + state);
                
                // 检查登录时间是否在5分钟内（防止过期）
                if (loginTime != null && System.currentTimeMillis() - loginTime > 5 * 60 * 1000) {
                    // 清理过期的登录状态
                    session.removeAttribute("wechat_login_state_" + state);
                    session.removeAttribute("wechat_login_token_" + state);
                    session.removeAttribute("wechat_login_time_" + state);
                    return ResponseResult.error("登录状态已过期，请重新登录");
                }
                
                // 清理登录状态，防止重复使用
                session.removeAttribute("wechat_login_state_" + state);
                session.removeAttribute("wechat_login_token_" + state);
                session.removeAttribute("wechat_login_time_" + state);
                
                return ResponseResult.success("登录成功", token);
            } else if ("error".equals(loginState)) {
                String errorMsg = (String) session.getAttribute("wechat_login_error_" + state);
                
                // 清理错误状态
                session.removeAttribute("wechat_login_state_" + state);
                session.removeAttribute("wechat_login_error_" + state);
                
                return ResponseResult.error(errorMsg != null ? errorMsg : "登录失败");
            } else {
                return ResponseResult.error("未知的登录状态");
            }
        } catch (Exception e) {
            log.error("Failed to check wechat login status, state={}", state, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "检查登录状态时发生异常", e);
        }
    }


    /**
     * 获取微信扫码登录二维码URL
     */
    @GetMapping("/wechat/login-url")
    @ApiOperation("获取微信扫码登录二维码URL")
    public ResponseResult getWeChatLoginUrl() {
        String state = UniqueCode.generate(); // 可存入session或redis防CSRF
        String url = null;
        try {
            url = "https://open.weixin.qq.com/connect/qrconnect?appid=" + wechatAppId
                    + "&redirect_uri=" + java.net.URLEncoder.encode(wechatRedirectUri, "UTF-8")
                    + "&response_type=code&scope=snsapi_login&state=" + state + "#wechat_redirect";
        } catch (UnsupportedEncodingException e) {
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "生成微信登录地址失败", e);
        }
        return ResponseResult.success(url);
    }

    /**
     * 微信扫码登录回调
     */
    @GetMapping("/wechat/callback")
    @ApiOperation("微信扫码登录回调")
    public void weChatCallback(@RequestParam String code, @RequestParam String state,
                              HttpServletResponse response, HttpSession session) throws IOException {
        // 1. 用code换取access_token和openid
        String tokenUrl = UriComponentsBuilder.fromHttpUrl("https://api.weixin.qq.com/sns/oauth2/access_token")
                .queryParam("appid", wechatAppId)
                .queryParam("secret", wechatSecret)
                .queryParam("code", code)
                .queryParam("grant_type", "authorization_code")
                .toUriString();
        // 修改点：设置RestTemplate编码为UTF-8，防止微信用户信息中文乱码
        RestTemplate restTemplate = new RestTemplate();
        restTemplate.getMessageConverters().stream()
            .filter(c -> c instanceof org.springframework.http.converter.StringHttpMessageConverter)
            .forEach(c -> ((org.springframework.http.converter.StringHttpMessageConverter) c).setDefaultCharset(java.nio.charset.StandardCharsets.UTF_8));
        try {
            String responseStr = restTemplate.getForObject(tokenUrl, String.class);
            ObjectMapper objectMapper = new ObjectMapper();
            Map<String, Object> tokenResponse = objectMapper.readValue(responseStr, Map.class);
            if (tokenResponse == null || !tokenResponse.containsKey("access_token") || !tokenResponse.containsKey("openid")) {
                // 方案1：重定向到前端错误页面
                response.sendRedirect("/login?error=微信登录失败，未获取到access_token");
                return;
            }
            String accessToken = (String) tokenResponse.get("access_token");
            String openid = (String) tokenResponse.get("openid");
            // 2. 用access_token和openid获取用户信息
            String userInfoUrl = UriComponentsBuilder.fromHttpUrl("https://api.weixin.qq.com/sns/userinfo")
                    .queryParam("access_token", accessToken)
                    .queryParam("openid", openid)
                    .toUriString();
            String userInfoStr = restTemplate.getForObject(userInfoUrl, String.class);
            Map<String, Object> userInfo = objectMapper.readValue(userInfoStr, Map.class);
            if (userInfo == null || !userInfo.containsKey("openid")) {
                // 方案1：重定向到前端错误页面
                response.sendRedirect("/login?error=微信登录失败，未获取到用户信息");
                return;
            }
            // 3. 业务逻辑：本地用户绑定/注册，生成本地token
            ResponseResult result = userService.findOrCreateByOpenId(openid, userInfo);

            if (result.getCode() == 200) {
                String token = (String) result.getData();

                // 方案1：重定向到前端并传递token
                response.sendRedirect(wechatRedirectUri2 +  token);
                
                // 方案2：将登录状态存储到Session中，供前端轮询检查
                session.setAttribute("wechat_login_state_" + state, "success");
                session.setAttribute("wechat_login_token_" + state, token);
                session.setAttribute("wechat_login_time_" + state, System.currentTimeMillis());
            } else {
                // 登录失败
                session.setAttribute("wechat_login_state_" + state, "error");
                session.setAttribute("wechat_login_error_" + state, result.getMessage());
                response.sendRedirect("/login?error=" + result.getMessage());
            }
        } catch (Exception e) {
            // 异常情况
            log.error("Wechat callback process failed, state={}", state, e);
            session.setAttribute("wechat_login_state_" + state, "error");
            session.setAttribute("wechat_login_error_" + state, "微信登录异常: " + e.getMessage());
            response.sendRedirect("/login?error=微信登录异常: " + e.getMessage());
        }
    }
    

}
