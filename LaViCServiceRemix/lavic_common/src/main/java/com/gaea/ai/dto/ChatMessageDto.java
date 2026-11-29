package com.gaea.ai.dto;

import io.swagger.annotations.ApiModelProperty;
import lombok.Data;

import java.util.List;

/**
 * ChatMessageDto
 * <p>
 *
 * @author LRR
 * @since 2025/5/19
 */
@Data
public class ChatMessageDto {
    /**
     * 角色
     */
    @ApiModelProperty("角色")
    private String role;

    /**
     * 内容
     */
    @ApiModelProperty("内容")
    private List<ContentDto> content;
}
