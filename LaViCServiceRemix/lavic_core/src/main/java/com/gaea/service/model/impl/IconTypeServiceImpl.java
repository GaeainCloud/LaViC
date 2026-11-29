package com.gaea.service.model.impl;


import com.gaea.model.pojo.IconType;
import com.gaea.service.model.IconTypeService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.stereotype.Service;

import java.util.List;

/**
 * The type Icon type service.
 */
@Service
public class IconTypeServiceImpl  implements IconTypeService {
    @Autowired
    private MongoTemplate mongoTemplate;


    @Override
    public List<IconType> getIconTypeList() {
        return mongoTemplate.findAll(IconType.class);
    }

    @Override
    public IconType addIconType(IconType iconType) {
        return mongoTemplate.save(iconType);
    }

    @Override
    public boolean deleteIconType(String id) {
        IconType iconType = mongoTemplate.findById(id, IconType.class);
        return  mongoTemplate.remove(iconType).getDeletedCount() > 0;
    }
}
