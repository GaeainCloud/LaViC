package com.gaea;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.camp.pojo.Camp;
import com.gaea.camp.pojo.CampColor;
import com.gaea.client.WebSocketServerHandler;
import com.gaea.cmo.pojo.SimulationStatus;
import com.gaea.controller.model.MinIoController;
import com.gaea.doe.pojo.*;
import com.gaea.eqc.pojo.EquipType;
import com.gaea.eqc.pojo.EquipUsage;
import com.gaea.eqc.pojo.InstallPosition;
import com.gaea.eval.pojo.EvalComponent;
import com.gaea.model.pojo.IconType;
import com.gaea.simulation.pojo.Simulation;
import com.gaea.user.pojo.Role;
import com.gaea.user.pojo.Tenant;
import com.gaea.util.model.ModelMinioUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.boot.ApplicationArguments;
import org.springframework.boot.ApplicationRunner;
import org.springframework.boot.SpringApplication;
import org.springframework.boot.autoconfigure.SpringBootApplication;
import org.springframework.cloud.client.discovery.EnableDiscoveryClient;
import org.springframework.context.annotation.EnableAspectJAutoProxy;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.data.mongodb.core.query.Update;
import org.springframework.scheduling.annotation.EnableScheduling;
import org.springframework.web.socket.config.annotation.EnableWebSocket;
import springfox.documentation.swagger2.annotations.EnableSwagger2;

import java.io.File;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.List;

/**
 * LavicApplication
 * <p>
 *
 * @author LRR
 * @since 2025/2/20
 */
@SpringBootApplication
@EnableDiscoveryClient
@EnableSwagger2
@EnableScheduling
@EnableWebSocket
public class CoreApplication implements ApplicationRunner {
    @Autowired
    private MongoTemplate mongoTemplate;

    @Autowired
    private ModelMinioUtils minioUtils;


    public static void main(String[] args) {
        SpringApplication.run(CoreApplication.class, args);
        System.out.println("Lavic service started...");
    }


    @Override
    public void run(ApplicationArguments args) throws Exception {
        //添加内置租户
        if (!mongoTemplate.collectionExists("Tenant")) {
            System.out.println("添加内置租户");
            //上传图片到minio中
            mongoTemplate.insert(new Tenant("000000","LaViC",null,false,true,"智能联合仿真推演平台","",false,null,null,3000,true,false), "Tenant");
            mongoTemplate.insert(new Tenant("000010","LaViC",null,false,true,"智能联合仿真推演平台","",false,null,null,3000,true,false), "Tenant");
        }

        //添加内置角色
        if (!mongoTemplate.collectionExists("Role")) {
            System.out.println("添加角色");
            // 插入角色
            mongoTemplate.insert(new Role("ad827385-b1c4-47b6-b996-7aca1961b7fb", "超级管理员",true), "Role");
            mongoTemplate.insert(new Role("2b329904-a83a-4b57-aa0a-9e0471f3e68c", "管理员",true), "Role");
        }

        //添加内置参与方
        if (!mongoTemplate.collectionExists("Camp")) {
            System.out.println("添加内置参与方 默认：导调方");

            //创建minio桶
            String campUrl = minioUtils.getCampUrl();
            String bucketName = minioUtils.getBucketName();

            minioUtils.createBucket(bucketName);

            String upload= minioUtils.upload("导调方.jpg",campUrl);
            String red= minioUtils.upload("red.png",campUrl);
            String blue= minioUtils.upload("blue.png",campUrl);
            // 插入参与方
            CampColor campColor = new CampColor("rgb(32, 169, 14)", 256, 61);
            //上传图片到minio中
            mongoTemplate.insert(new Camp("camp_225128854667210752", "导调方", "225128854667210753", upload, true, "#20A90E", campColor, true), "Camp");
            mongoTemplate.insert(new Camp("camp_227416399215669248", "红方", "227416399215669249", red, true, "#EB1414", null, true), "Camp");
            mongoTemplate.insert(new Camp("camp_227416402158235648", "蓝方", "227416399215669249", blue, true, "#142AEB", null, true), "Camp");
        }

        //添加内置军标类型
        if (!mongoTemplate.collectionExists("IconType")) {
            System.out.println("添加军标类型");
            IconType iconType = new IconType("227416230183360128","GJB-XXXXX 所描述的军用图标",true);
            mongoTemplate.insert(iconType, "IconType");
        }

        //添加内置装备类型
        if (!mongoTemplate.collectionExists("EquipType")) {
            System.out.println("添加内置装备类型");

            // 读取resources目录下的JSON文件
            ObjectMapper objectMapper = new ObjectMapper();
            try (InputStream inputStream = getClass().getClassLoader().getResourceAsStream("serviceData/buildInData/lavic.EquipType.json")) {
                if (inputStream == null) {
                    System.out.println("无法找到文件: serviceData/buildInData/lavic.EquipType.json");
                }
                List<EquipType> equipTypes = objectMapper.readValue(inputStream, objectMapper.getTypeFactory().constructCollectionType(List.class, EquipType.class));
                // 插入数据
                for (EquipType equipType : equipTypes) {
                    mongoTemplate.insert(equipType, "EquipType");
                }
            }
        }

        //添加内置装备用途
        if (!mongoTemplate.collectionExists("EquipUsage")) {
            System.out.println("添加内置装备用途");
            // 读取resources目录下的JSON文件
            ObjectMapper objectMapper = new ObjectMapper();
            try (InputStream inputStream = getClass().getClassLoader().getResourceAsStream("serviceData/buildInData/lavic.EquipUsage.json")) {
                if (inputStream == null) {
                    System.out.println("无法找到文件: serviceData/buildInData/lavic.EquipUsage.json");
                }
                List<EquipUsage> equipUsages = objectMapper.readValue(inputStream, objectMapper.getTypeFactory().constructCollectionType(List.class, EquipUsage.class));
                // 插入数据
                for (EquipUsage equipUsage : equipUsages) {
                    mongoTemplate.insert(equipUsage, "EquipUsage");
                }
            }

        }

        //添加内置安装位置
        if (!mongoTemplate.collectionExists("InstallPosition")) {
            System.out.println("添加内置安装位置");
            // 读取resources目录下的JSON文件
            ObjectMapper objectMapper = new ObjectMapper();
            try (InputStream inputStream = getClass().getClassLoader().getResourceAsStream("serviceData/buildInData/lavic.InstallPosition.json")) {
                if (inputStream == null) {
                    System.out.println("无法找到文件: serviceData/buildInData/lavic.InstallPosition.json");
                }
                List<InstallPosition> installPositions = objectMapper.readValue(inputStream, objectMapper.getTypeFactory().constructCollectionType(List.class, InstallPosition.class));
                // 插入数据
                for (InstallPosition installPosition : installPositions) {
                    mongoTemplate.insert(installPosition, "InstallPosition");
                }
            }
        }

        //添加内置评估组件
        if (!mongoTemplate.collectionExists("EvalComponent")) {
            System.out.println("添加内置评估组件");
            // 读取resources目录下的JSON文件
            ObjectMapper objectMapper = new ObjectMapper();
            try (InputStream inputStream = getClass().getClassLoader().getResourceAsStream("serviceData/buildInData/lavic.EvalComponent.json")) {
                if (inputStream == null) {
                    System.out.println("无法找到文件: serviceData/buildInData/lavic.EvalComponent.json");
                }
                List<EvalComponent> evalComponents = objectMapper.readValue(inputStream, objectMapper.getTypeFactory().constructCollectionType(List.class, EvalComponent.class));
                // 插入数据
                for (EvalComponent evalComponent : evalComponents) {
                    mongoTemplate.insert(evalComponent, "EvalComponent");
                }
            }
        }

        //关闭所有运行中的想定
        List<String> status = new ArrayList<>();
        status.add(SimulationStatus.RUNNING);
        status.add(SimulationStatus.STARTING);
        status.add(SimulationStatus.STOPPING);
        status.add(SimulationStatus.STOPPING);
        status.add(SimulationStatus.WAITING);
        status.add(SimulationStatus.PAUSED);
        status.add(SimulationStatus.PART_RUNNING);


        Query queryDoe = new Query(Criteria.where("doeStatus").in(status));
        Update updateDoe = new Update();
        updateDoe.set("doeStatus", SimulationStatus.UNSTART);
        mongoTemplate.updateMulti(queryDoe, updateDoe, DoEConfig.class);

        Query queryRecord = new Query(Criteria.where("recordStatus").in(status));
        Update updateRecord = new Update();
        updateRecord.set("recordStatus", SimulationStatus.UNSTART);
        mongoTemplate.updateMulti(queryRecord, updateRecord, SimulationRecord.class);

        status.add(SimulationStatus.FINISHED);
        Query querySimulation = new Query(Criteria.where("simulationStatus").in(status));
        Update update = new Update();
        update.set("simulationStatus", SimulationStatus.UNSTART);
        mongoTemplate.updateMulti(querySimulation, update, Simulation.class);


        // 删除所有UserRecord文档
        Query userRecordQuery = new Query();
        mongoTemplate.remove(userRecordQuery, UserRecord.class);

        // 删除所有PortStatus文档
        Query portStatusQuery = new Query();
        mongoTemplate.remove(portStatusQuery, PortStatus.class);

        Query connectsQuery = new Query();
        mongoTemplate.remove(connectsQuery, DoeInstanceConnect.class);


        System.out.println("初始化数据");
    }
}
