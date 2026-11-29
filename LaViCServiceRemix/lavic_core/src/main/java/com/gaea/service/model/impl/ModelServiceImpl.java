package com.gaea.service.model.impl;


import com.fasterxml.jackson.core.type.TypeReference;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.agent.pojo.Agent;
import com.gaea.aop.FieldChange;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.AuditUtil;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.model.dto.ModelDto;
import com.gaea.model.pojo.Model;
import com.gaea.model.pojo.ModelUrl;
import com.gaea.service.model.ModelService;
import com.gaea.user.pojo.LoginUser;
import com.gaea.util.model.ModelMinioUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.io.File;
import java.util.*;
import java.util.stream.Collectors;

/**
 * The type Model service.
 *
 * @Author lrr
 * @Date 2024 /2/19 13:43
 */
@Service
public class ModelServiceImpl implements ModelService {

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
    public Model save(Model model, String userId) {
        LoginUser user = getLonginUserByUserId(userId);
        Audit audit = model.getAudit();
        audit = AuditUtil.setCreateAudit(user, audit);
        model.setAudit(audit);
        model = mongoTemplate.save(model);
        return model;
    }



    /**
     * 获取用户
     * @param userId
     * @return
     */
    public LoginUser getLonginUserByUserId(String userId) {
        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
        assert user != null;
        return user;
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
     * 查询所有模型
     * @param pageNum
     * @param pageSize
     * @return
     */
//    @Override
//    public Page<Model> selectAllModel(String pageNum, String pageSize) {
//        System.out.println(pageNum + " " + pageSize);
//        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
//        Query query = new Query(Criteria.where("isDel").is(false)).with(pageable);
//
//        // 查询分页数据
//        List<Model> models = mongoTemplate.find(query, Model.class);
//
//        // 查询总记录数
//        long total = mongoTemplate.count(Query.of(query).limit(-1).skip(-1), Model.class);
//
//        return new PageImpl<>(models, pageable, total);
//    }
    /**
     * 查询所有模型
     * @param pageNum
     * @param pageSize
     * @return
     */
    @Override
    public Page<Model> selectAllModel(String pageNum, String pageSize,String modelName,String username) {
        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum)-1, Integer.valueOf(pageSize));
        Query query = new Query(Criteria.where("isDel").is(false)).with(pageable);

        if(!modelName.equals("")){
            //模糊查询所有包含关键字的数据
            query.addCriteria(Criteria.where("modelName").regex(modelName));
        }

        if (username != null && !username.equals("")) {
            query.addCriteria(Criteria.where("audit.createdBy").is(username));
        }

        // 查询分页数据
        List<Model> models = mongoTemplate.find(query, Model.class);

        // 查询总记录数
        long total = mongoTemplate.count(Query.of(query).limit(-1).skip(-1), Model.class);

        return new PageImpl<>(models, pageable, total);
    }


    /**
     * 软删除三维模型
     * @param id
     * @return
     */
    @Override
    public ResponseResult softDelete(String id) {
        //真删除
        Model Model = getById(id);

        //获取小图标
        ModelUrl icon = Model.getIcon();
        if (icon != null && icon.getBucket() != null) {
            minioUtils.deleteFile(icon.getBucket(), icon.getOssSig());
        }

        //获取缩略图
        ModelUrl thumbnail = Model.getThumbnail();
        if (thumbnail != null && thumbnail.getBucket()!= null) {
            minioUtils.deleteFile(thumbnail.getBucket(), thumbnail.getOssSig());
        }

        //获取地图图标
        ModelUrl mapIconUrl = Model.getMapIconUrl();
        if (mapIconUrl != null && mapIconUrl.getBucket()!= null) {
            minioUtils.deleteFile(mapIconUrl.getBucket(), mapIconUrl.getOssSig());
        }

        //获取三维模型文件
        List<ModelUrl> dimModelUrls = Model.getDimModelUrls();
        if (dimModelUrls != null) {
            for (ModelUrl modelUrl : dimModelUrls) {
                if (!modelUrl.getBucket().isEmpty()) {
                    minioUtils.deleteFile(modelUrl.getBucket(), modelUrl.getOssSig());
                }
            }
        }

        //获取pak
        ModelUrl pakUrl = Model.getPakUrl();
        if (pakUrl != null && pakUrl.getBucket()!= null) {
            minioUtils.deleteFile(pakUrl.getBucket(), pakUrl.getOssSig());
        }

        //删除数据库对象
        Model.setIsDel(true);

        mongoTemplate.save(Model);

        return ResponseResult.success("删除成功");

    }

    @Override
    public Set<Model> saveBatchModel(ModelDto modelDto) {
        Set<Model> models = modelDto.getModels();
        // 创建原始数据的深拷贝
        Set<Model> originalModel = new HashSet<>();
        try {
            ObjectMapper mapper = new ObjectMapper();
            String json = mapper.writeValueAsString(models);
            originalModel = mapper.readValue(json, new TypeReference<Set<Model>>() {});
        } catch (Exception e) {
            throw new RuntimeException("创建Model深拷贝失败", e);
        }

        String baseUrl = modelDto.getBaseUrl();
        Set<Model> newModels = new HashSet<>();
        for (Model model : models) {
            Model sourceModel = getById(model.getSig());
            if(sourceModel!=null && sourceModel.getIsDel()){
                sourceModel.setIsDel(false);
            }
            if (sourceModel == null) {
                List<ModelUrl> urlsToUpdate = Arrays.asList(
                        model.getDimModelUrls(),
                        Collections.singletonList(model.getIcon()),
                        Collections.singletonList(model.getMapIconUrl()),
                        Collections.singletonList(model.getPakUrl()),
                        Collections.singletonList(model.getThumbnail())
                ).stream().flatMap(Collection::stream).filter(Objects::nonNull).collect(Collectors.toList());

                urlsToUpdate.forEach(url -> {
                    Optional.ofNullable(url).ifPresent(u -> {
                        try {
                            if (u != null) {
                                File sourceFile = new File(baseUrl + File.separator + u.getUrl());
                                System.out.println(baseUrl + File.separator + u.getUrl());
                                String uploadUrl = minioUtils.uploadFile(sourceFile, u.getOssSig());
                                u.setUrl(uploadUrl);
                            }
                        } catch (Exception e) {
//                            e.printStackTrace();
                            System.out.println(baseUrl + File.separator + u.getUrl() + "不存在！未能导入成功！");
                        }
                    });
                });

                String userId = modelDto.getUserId();
                model = save(model, userId);

            } else {
                model= sourceModel;
                System.out.println("模型已存在！无需重复导入！");
            }
            newModels.add(model);
        }
//        fieldChange.saveFieldChange(originalModel,newModels);

        return models;
    }


}
