package com.gaea.service.model;

import com.gaea.model.pojo.Model;
import org.springframework.web.multipart.MultipartFile;

import java.util.List;

/**
 * The interface Minio service.
 *
 * @Author lrr
 * @Date 2023 /7/12 14:03
 */
public interface MinioService {
    /**
     * 储存Minio对象
     *
     * @param model the minio object
     * @return minio object
     */
    Model save(Model model);

    /**
     * 根据id查询对象库对象
     *
     * @param id the id
     * @return by id
     */
    Model getById(String id);

    /**
     * 根据桶名查询对象
     *
     * @param bucketName the bucket name
     * @return object by bucket name
     */
    List<Model> getObjectByBucketName(String bucketName);


    /**
     * 上传对象
     *
     * @param file the file
     * @return the string
     */
    String uploadObject(MultipartFile file);
}
