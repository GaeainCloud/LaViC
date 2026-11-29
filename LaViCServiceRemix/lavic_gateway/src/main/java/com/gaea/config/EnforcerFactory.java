package com.gaea.config;

import org.casbin.jcasbin.main.Enforcer;
import org.casbin.jcasbin.persist.Adapter;
import org.springframework.beans.factory.InitializingBean;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.context.annotation.Bean;
import org.springframework.context.annotation.Configuration;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.util.ClassUtils;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.PrintStream;

/**
 * Enforcer的工厂类
 */
@Configuration
public class EnforcerFactory implements InitializingBean {
    @Autowired
    private MongoTemplate mongoTemplate;
    /**
     * collectionName
     */
    @Value("${spring.data.mongodb.collectionName}")
    private String collectionName;

    @Value("${org.jcasbin.model-path}")
    private String modelPath="model.config";

    private static Enforcer enforcer;

    /**
     * 初始化enforcer
     * @throws Exception
     */
    @Override
    public void afterPropertiesSet() throws Exception {
//        //获取model.config文件
//        InputStream input = ClassUtils
//                .getDefaultClassLoader()
//                .getResourceAsStream("model.config");
//
//        //创建字节数组
//        int read = input.read();
//
//        //获取文件
//        String model="";
//        while (read != -1) {
//            model += (char) read;
//            read = input.read();
//        }
//
//        String[] arr = model.split("\r\n");
//
//        //创建输出流
//        File f = new File("/opt/model.config");
//
//        f.createNewFile();
//        FileOutputStream fileOutputStream = new FileOutputStream(f);
//        PrintStream printStream = new PrintStream(fileOutputStream);
//        System.setOut(printStream);
//
//        for (String a: arr){
//            System.out.println(a);
//        }



        Adapter adapter = new MongoAdapter(mongoTemplate,collectionName);
        enforcer = new Enforcer(modelPath, adapter);
//        enforcer = new Enforcer("/opt/model.config", adapter);
        enforcer.loadPolicy();//Load the policy from DB.
    }

    /**
     * 将enforcer实例放到IOC容器中
     *
     * @return enforcer enforcer
     */
    @Bean
    public static Enforcer getEnforcer(){
        return enforcer;
    }
}
