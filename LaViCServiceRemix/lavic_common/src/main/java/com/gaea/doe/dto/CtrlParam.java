package com.gaea.doe.dto;

import io.swagger.annotations.ApiParam;
import lombok.Data;
import org.springframework.web.bind.annotation.RequestParam;

/**
 * CtrlParam
 * <p>
 *
 * @author LRR
 * @since 2025/5/8
 */
@Data
public class CtrlParam {
     private String doeSig;
     private String recordSig;
     private boolean isCtrlDoe;
}
