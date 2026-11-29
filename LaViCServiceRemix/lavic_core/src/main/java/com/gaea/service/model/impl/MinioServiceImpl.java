package com.gaea.service.model.impl;


import com.gaea.model.pojo.Model;
import com.gaea.service.model.MinioService;
import com.gaea.util.model.ModelMinioUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;
import org.springframework.web.multipart.MultipartFile;

import java.util.List;
import java.util.UUID;

/**
 * The type Minio service.
 *
 * @Author lrr
 * @Date 2023 /7/12 14:04
 */
@Service
public class MinioServiceImpl implements MinioService {
    @Autowired
    private MongoTemplate mongoTemplate;

    @Autowired
    private ModelMinioUtils minioUtils;
    /***
     * 储存minio对象
     * @param model
     * @return
     */
    @Override
    public Model save(Model model) {
        return mongoTemplate.save(model);
    }

    /**
     * 根据id查询对象库对象
     * @param id
     * @return
     */
    @Override
    public Model getById(String id) {
        return mongoTemplate.findById(id,Model.class);
    }

    /**
     * 根据桶名查询对象
     * @param bucketName
     * @return
     */
    @Override
    public List<Model> getObjectByBucketName(String bucketName) {
        Query query=new Query(Criteria.where("bucket").is(bucketName));
        return mongoTemplate.find(query,Model.class);
    }

    /**
     * 上传对象
     * @param file
     * @return
     */
    @Override
    public String uploadObject(MultipartFile file) {
        String originalFilename = file.getOriginalFilename();
        String upload = minioUtils.uploadFile(file, UUID.randomUUID() + originalFilename);
        if(upload!=null && !"".equals(upload)){
            return upload;
        }else {
            return null;
        }
    }
}
