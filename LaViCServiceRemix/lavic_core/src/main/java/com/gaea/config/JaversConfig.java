package com.gaea.config;

import com.mongodb.client.MongoClient;
import com.mongodb.client.MongoDatabase;
import org.javers.core.Javers;
import org.javers.core.JaversBuilder;
import org.javers.repository.mongo.MongoRepository;
import org.springframework.context.annotation.Bean;
import org.springframework.context.annotation.Configuration;
import org.springframework.data.mongodb.MongoDatabaseFactory;
import org.springframework.data.mongodb.core.MongoTemplate;

import static org.javers.core.diff.ListCompareAlgorithm.LEVENSHTEIN_DISTANCE;


/**
 * JaversConfig
 * <p>
 *
 * @author LRR
 * @since 2025/4/22
 */
@Configuration
public class JaversConfig {

    @Bean
    public Javers javers(MongoTemplate mongoTemplate) {
        // 获取 MongoDB 数据库实例和数据库名称
        MongoDatabaseFactory mongoDatabaseFactory = mongoTemplate.getMongoDatabaseFactory();
        MongoDatabase mongoDatabase = mongoDatabaseFactory.getMongoDatabase();
        String databaseName = mongoDatabase.getName();
        
        // Javers 6.8.0 的 MongoRepository 构造函数接受 MongoDatabase
        // 如果这种方式不行，可以尝试使用 MongoClient 和数据库名称
        MongoRepository mongoRepository = new MongoRepository(mongoDatabase);

        // 初始化 JaVers 并配置为使用 MongoDB 存储库
        return JaversBuilder.javers()
                .withListCompareAlgorithm(LEVENSHTEIN_DISTANCE)
                .registerJaversRepository(mongoRepository)
                .build();
    }

}