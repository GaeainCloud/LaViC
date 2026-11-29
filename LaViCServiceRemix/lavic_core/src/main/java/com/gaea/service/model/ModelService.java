package com.gaea.service.model;


import com.gaea.cmo.util.ResponseResult;
import com.gaea.model.dto.ModelDto;
import com.gaea.model.pojo.Model;
import org.springframework.data.domain.Page;

import java.util.Set;

/**
 * The interface Model service.
 *
 * @Author lrr
 * @Date 2024 /2/19 13:43
 */
public interface ModelService {
    /**
     * 储存Minio对象
     *
     * @param model the minio object
     * @return minio object
     */
    Model save(Model model, String userId);

    /**
     * 根据id查询对象库对象
     *
     * @param id the id
     * @return by id
     */
    Model getById(String id);


    /**
     * 分页查询所有模型
     *
     * @param pageNum   the page num
     * @param pageSize  the page size
     * @param modelName the model name
     * @return page page
     */
    Page<Model> selectAllModel(String pageNum, String pageSize,String modelName,String username);

    /**
     * 软删除三维模型
     * @param id
     * @return
     */
    ResponseResult softDelete(String id);

    Set<Model> saveBatchModel(ModelDto modelDto);
}
