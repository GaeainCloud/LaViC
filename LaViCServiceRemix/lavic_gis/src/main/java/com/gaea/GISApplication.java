package com.gaea;

import org.springframework.boot.SpringApplication;
import org.springframework.boot.autoconfigure.SpringBootApplication;
import org.springframework.cloud.client.discovery.EnableDiscoveryClient;
import springfox.documentation.swagger2.annotations.EnableSwagger2;

/**
 * @Author lrr
 * @Date 2023/5/5 10:18
 */
@SpringBootApplication
@EnableDiscoveryClient
@EnableSwagger2
public class GISApplication {
    public static void main(String[] args) {
        SpringApplication.run(GISApplication.class, args);
    }
}
