package com.gaea.filter;

import com.gaea.config.EnforcerFactory;
import org.casbin.jcasbin.main.Enforcer;
import org.springframework.cloud.gateway.filter.GatewayFilterChain;
import org.springframework.cloud.gateway.filter.GlobalFilter;
import org.springframework.core.annotation.Order;
import org.springframework.http.HttpCookie;
import org.springframework.http.HttpStatus;
import org.springframework.http.server.reactive.ServerHttpRequest;
import org.springframework.http.server.reactive.ServerHttpResponse;
import org.springframework.util.MultiValueMap;
import org.springframework.web.server.ServerWebExchange;
import reactor.core.publisher.Mono;

import java.util.List;


/**
 * The type Lavic global filter.
 */
@Order(-8)
//@Component
public class LavicGlobalFilter implements GlobalFilter {


    @Override
    public Mono<Void> filter(ServerWebExchange exchange, GatewayFilterChain chain) {

        //获取request
        ServerHttpRequest request = exchange.getRequest();

        //获取response
        ServerHttpResponse response = exchange.getResponse();

        //获取参数
        MultiValueMap<String, String> queryParams = request.getQueryParams();

        //用户以需要从token中获取
        List<String> username = queryParams.get("username");

        List<String> domain = queryParams.get("domain");


        String token="";
        MultiValueMap<String, HttpCookie> cookies =request.getCookies();

        //如果cookie为null,直接返回登陆页面
        if(cookies==null){
            //返回状态码401，未经授权不可访问
            response.setStatusCode(HttpStatus.UNAUTHORIZED);
            return response.setComplete();
        }

        //获取用户id

        //请求路径
        String path = request.getURI().getPath();

        //请求方式
        String method = request.getMethodValue();

        //初始化enforcer
        Enforcer enforcer = EnforcerFactory.getEnforcer();

        System.out.println("用户名: " + username.get(0) + " 域：" + domain + " 路径： " +path +" 方法：" +method);

        Mono<Void> mono = null;

        //如果admin登录则不需要拦截,直接进入
        if (path.contains("swagger") || path.contains("/v2/api-docs")) {
            //放行
            mono = chain.filter(exchange);
        } else if ("admin".equals(username) || path.equals("/user/getUser") || path.equals("/policy/getPolicy")) {
            //放行
            mono = chain.filter(exchange);
        } else if (
                path.contains("login")
                        || path.contains("getTenantIsEnable")
                        || path.contains("ssoLogin")
                        || path.contains("addUser")
                        || path.contains("uptUser")
                        || path.contains("delUser")
                        || path.contains("addDept")
                        || path.contains("uptDept")
                        || path.contains("delDept")
        ) {
            //放行
            mono = chain.filter(exchange);
        } else if (enforcer.enforce(username.get(0), domain, path, method)) {
            //验证用户
            mono = chain.filter(exchange);
        } else {
            //返回状态码401，未经授权不可访问
            response.setStatusCode(HttpStatus.UNAUTHORIZED);
            mono = response.setComplete();
        }
        //return mono;
        //测试微服务
        return mono = chain.filter(exchange);
    }
}

