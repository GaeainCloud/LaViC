package com.gaea.ai.dto;

import com.fasterxml.jackson.annotation.JsonProperty;
import com.gaea.ai.pojo.Message;
import lombok.Data;

import java.util.List;

/**
 * MsgDto
 * <p>
 *
 * @author LRR
 * @since 2025/4/23
 */
@Data
public class MsgDto {


    private String userId;

    private String authToken;


    private String tenantId;


    private List<ChatMessageDto> messages;


    private String requestType;

}
