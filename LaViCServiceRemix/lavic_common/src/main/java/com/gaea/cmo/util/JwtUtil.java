package com.gaea.cmo.util;

import cn.hutool.core.collection.CollectionUtil;
import com.auth0.jwt.JWT;
import com.auth0.jwt.algorithms.Algorithm;
import com.auth0.jwt.exceptions.JWTVerificationException;
import com.auth0.jwt.interfaces.DecodedJWT;
import com.auth0.jwt.interfaces.JWTVerifier;
import lombok.extern.slf4j.Slf4j;
import org.apache.commons.lang3.StringUtils;

import java.util.Date;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/**
 * Jwt工具类，生成JWT和认证
 *
 * @author 刘荣荣
 * @date 2021 -02-05 11:10:08
 */
@Slf4j
public class JwtUtil {

    private static Algorithm signingAlgorithm() {
        String secret = System.getenv("JWT_SECRET");
        if (StringUtils.isBlank(secret)) {
            throw new IllegalStateException("JWT_SECRET is required for JWT signing and verification");
        }
        return Algorithm.HMAC256(secret);
    }

    /**
     * 生成用户token,设置token超时时间
     *
     * @param userId   the user id
     * @param account  the account
     * @return string
     */
    public static String createToken(String userId, String account) {
        Map<String, Object> map = new HashMap<>();
        map.put("alg", "HS256");
        map.put("typ", "JWT");
        // 计算过期时间为 100 年
        long expirationMillis = 100L * 365 * 24 * 60 * 60 * 1000; // 100 年的毫秒数
        Date expirationDate = new Date(System.currentTimeMillis() + expirationMillis);

        String token = JWT.create()
                // 添加头部
                .withHeader(map)
                // 放入用户的 id
                .withAudience(userId)
                // 可以将基本信息放到 claims 中
                .withClaim("account", account)
                // 设置过期时间
                .withExpiresAt(expirationDate)
                // 签发时间
                .withIssuedAt(new Date())
                .sign(signingAlgorithm());
        return token;
    }

    /**
     * 获取用户id
     *
     * @param token the token
     * @return the user id
     */
    public static String getUserId(String token) {
        if (StringUtils.isBlank(token)) {
            return null;
        }
        Algorithm algorithm = signingAlgorithm();
        try {
            JWTVerifier verifier = JWT.require(algorithm).build();
            DecodedJWT jwt = verifier.verify(token);
            if (null != jwt) {
                // 拿到我们放置在token中的信息
                List<String> audience = jwt.getAudience();
                if (CollectionUtil.isNotEmpty(audience)) {
                    return audience.get(0);
                }
            }
        } catch (IllegalArgumentException e) {
            e.printStackTrace();
        } catch (JWTVerificationException e) {
            return null;
        }catch (Exception e){
            return null;
        }
        return null;
    }

    /**
     * 校验token并解析token
     *
     * @param token the token
     * @return the response result
     */
    public static ResponseResult verity(String token) {
        if (StringUtils.isBlank(token)) {
            return ResponseResult.error("用户信息已过期，请重新登录");
        }
        Algorithm algorithm = signingAlgorithm();
        try {
            JWTVerifier verifier = JWT.require(algorithm).build();
            DecodedJWT jwt = verifier.verify(token);
            if (null != jwt) {
                // 拿到我们放置在token中的信息
                List<String> audience = jwt.getAudience();
                if (CollectionUtil.isNotEmpty(audience)) {
                    return ResponseResult.success(audience.get(0));
                }
            }
        } catch (IllegalArgumentException e) {
            e.printStackTrace();
        } catch (JWTVerificationException e) {
            Map<String,String> map=new HashMap<>();
            map.put("data",token);
            return ResponseResult.error("用户信息已过期，请重新登录");
        }

        return ResponseResult.error("用户信息已过期，请重新登录");
    }

    /**
     * 获取token过期时间
     *
     * @param token the token
     * @return the date
     */
    public static Date getExpire(String token){
        if (StringUtils.isBlank(token)) {
            return null;
        }
        Algorithm algorithm = signingAlgorithm();
        try {
            JWTVerifier verifier = JWT.require(algorithm).build();
            DecodedJWT jwt = verifier.verify(token);
            if (null != jwt) {
                // 拿到我们放置在token中的信息
                return jwt.getExpiresAt();
            }
        } catch (IllegalArgumentException e) {
            e.printStackTrace();
        } catch (JWTVerificationException e) {
            return null;
        }catch (Exception e){
            return null;
        }
        return null;
    }
}


