package com.gaea.util.redis;

import com.gaea.service.doe.PortService;
import org.junit.jupiter.api.Test;
import org.springframework.context.annotation.AnnotationConfigApplicationContext;
import org.springframework.test.context.support.TestPropertySourceUtils;
import org.springframework.test.util.ReflectionTestUtils;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.mockito.Mockito.mock;

class RedisUtilPropertyTest {

    @Test
    void fallsBackToLegacyRedisPasswordProperty() {
        assertEquals("legacy-secret", resolveRedisAuthentication(
                "Gaeactor.redisPwd=legacy-secret"
        ));
    }

    @Test
    void prefersNestedRedisAuthenticationProperty() {
        assertEquals("nested-secret", resolveRedisAuthentication(
                "Gaeactor.redisPwd=legacy-secret",
                "Gaeactor.redis.authentication=nested-secret"
        ));
    }

    private String resolveRedisAuthentication(String... properties) {
        try (AnnotationConfigApplicationContext context = new AnnotationConfigApplicationContext()) {
            TestPropertySourceUtils.addInlinedPropertiesToEnvironment(context, properties);
            context.registerBean(PortService.class, () -> mock(PortService.class));
            context.registerBean(RedisUtil.class);
            context.refresh();

            RedisUtil redisUtil = context.getBean(RedisUtil.class);
            return (String) ReflectionTestUtils.getField(redisUtil, "redisAuth");
        }
    }
}
