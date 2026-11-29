package com.gaea.doe.gaeactor;

import lombok.Data;
import org.springframework.data.mongodb.repository.query.StringBasedMongoQuery;

import java.util.List;

/**
 * GaeactorTargetDto
 * <p>
 * @author LRR
 * @since 2025/12/31
 */
@Data
public class GaeactorTargetDto {
    private List<String> targetsId;
    private String recordSig;
}
