package com.gaea.model.dto;

import com.gaea.model.pojo.Model;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.Set;

/**
 * The type Minio object dto.
 *
 * @Author lrr
 * @Date 2023 /7/12 13:37
 */
@Data
@NoArgsConstructor
@AllArgsConstructor
public class ModelDto {
    private Set<Model> models;

    private String baseUrl;

    private String userId;

}
