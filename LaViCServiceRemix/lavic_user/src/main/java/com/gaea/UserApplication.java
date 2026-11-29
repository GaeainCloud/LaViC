package com.gaea;

import com.gaea.camp.pojo.Camp;
import com.gaea.camp.pojo.CampColor;
import com.gaea.user.pojo.LoginUser;
import com.gaea.user.pojo.Role;
import com.gaea.user.pojo.Tenant;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.boot.ApplicationArguments;
import org.springframework.boot.ApplicationRunner;
import org.springframework.boot.SpringApplication;
import org.springframework.boot.autoconfigure.SpringBootApplication;
import org.springframework.cloud.client.discovery.EnableDiscoveryClient;
import org.springframework.data.mongodb.core.MongoTemplate;
import springfox.documentation.swagger2.annotations.EnableSwagger2;

import java.util.ArrayList;
import java.util.List;

/**
 * The type User application.
 */
@SpringBootApplication
@EnableDiscoveryClient
@EnableSwagger2
public class UserApplication {

    /**
     * The entry point of application.
     *
     * @param args the input arguments
     */
    public static void main(String[] args) {
        SpringApplication.run(UserApplication.class,args);
    }
}
