package com.gaea;

import org.springframework.boot.SpringApplication;
import org.springframework.boot.autoconfigure.SpringBootApplication;
import org.springframework.boot.WebApplicationType;

/**
 * The type Gateway application.
 *
 * @Author 刘荣荣
 * @Date 2022 /9/27 10:10
 */
@SpringBootApplication
//@ComponentScan(basePackages = "com.gaea")
public class GatewayApplication {
    /**
     * The entry point of application.
     *
     * @param args the input arguments
     */
    public static void main(String[] args) {
        SpringApplication app = new SpringApplication(GatewayApplication.class);
        app.setWebApplicationType(WebApplicationType.REACTIVE);
        app.run(args);
    }
}
