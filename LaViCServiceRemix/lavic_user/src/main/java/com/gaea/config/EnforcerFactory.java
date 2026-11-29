package com.gaea.config;

import com.mongodb.client.MongoClient;
import com.mongodb.client.MongoClients;
import org.casbin.jcasbin.main.Enforcer;
import org.casbin.jcasbin.persist.Adapter;
import org.springframework.beans.factory.InitializingBean;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.context.annotation.Bean;
import org.springframework.util.ClassUtils;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.PrintStream;

/**
 * Enforcer的工厂类
 */
//@Configuration
public class EnforcerFactory implements InitializingBean {

    @Value("${spring.data.mongodb.host}")
    private String ip;

    @Value("${spring.data.mongodb.port}")
    private String port;

//    @Value("${spring.data.mongodb.username}")
//    private String username = "";
//
//    @Value("${spring.data.mongodb.password}")
//    private String password;

    @Value("${spring.data.mongodb.database}")
    private String dbName;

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
        //获取model.config文件
        InputStream input = ClassUtils
                .getDefaultClassLoader()
                .getResourceAsStream("model.config");

        //创建字节数组
        int read = input.read();

        //获取文件
        String model="";
        while (read != -1) {
            model += (char) read;
            read = input.read();
        }

        String[] arr = model.split("\r\n");

        //创建输出流
        File f = new File("/opt/model.config");

        f.createNewFile();
        FileOutputStream fileOutputStream = new FileOutputStream(f);
        PrintStream printStream = new PrintStream(fileOutputStream);
        System.setOut(printStream);

        for (String a: arr){
            System.out.println(a);
        }
        //从数据库读取策略

//        String encodedUsername = URLEncoder.encode(username, "UTF-8");
//        String encodedPassword = URLEncoder.encode(password, "UTF-8");
//        String connectionString = "mongodb://"+ encodedUsername + ":" + encodedPassword + "@" + ip + ":" + port;
        String connectionString = "mongodb://" + ip + ":" + port;

        MongoClient mongoClient = MongoClients.create(connectionString);
        Adapter adapter = new MongoAdapter2(mongoClient, dbName,collectionName);
        enforcer = new Enforcer(modelPath, adapter);
//         ... use the enforcer object to enforce policies

//        Enforcer enforcer = EnforcerFactory.getEnforcer();
//
//        enforcer.addPolicy("tary", "data2", "write", "00001", "gaeaAI","admin");
//        enforcer.addPolicy("bob", "data2", "write", "000012", "gaeaAI","admin");
//        enforcer.savePolicy();

        enforcer.loadPolicy();
//        Adapter adapter = new MongoAdapter("mongodb://"+connectionString+":"+port, dbName, collectionName);
//        enforcer = new Enforcer(modelPath, adapter);
////        enforcer = new Enforcer("/opt/model.config", adapter);
//        enforcer.loadPolicy();//Load the policy from DB.
    }

    /**
     * 将enforcer实例放到IOC容器中
     *
     * @return enforcer
     */
    @Bean
    public static Enforcer getEnforcer(){
        return enforcer;
    }


}
