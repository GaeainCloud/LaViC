package com.gaea.ai.vo;

import lombok.Data;
import org.springframework.web.multipart.MultipartFile;

import java.util.List;

/**
 * com.gaea.ai.vo.MessageVo
 * <p>
 *     {
 *     "botId": "7476303504102408209",
 *     "content": "生成一个东风15导弹发射车的Agent",
 *     "conversationId": "cvs_228775484489965568",
 *     "copyNo": "string",
 *     "doeInstanceSig": "string"
 * }
 *
 * @author LRR
 * @since 2025/2/28
 */
@Data
public class MessageVo {
    private String botId;
    private String content;
    private String copyNo;
    private String doeInstanceSig;
    private String conversationId;
    private List<MultipartFile> files;
    private String requestType;
}
