package com.gaea.doe.gaeactor;

import com.gaea.eval.pojo.ConsensusParamResult;
import lombok.Data;

import java.util.List;

/**
 * ConsensusParamDto
 * <p>
 *
 * @author LRR
 * @since 2025/3/18
 */
@Data
public class ConsensusParamDto {
    private List<ConsensusParamResult> consensusParams;
    private String timestamp;
}
