package com.gaea.doe.pojo;

import com.gaea.doe.dto.QueueObject;
import io.swagger.annotations.ApiModel;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.ArrayList;
import java.util.LinkedList;
import java.util.List;

/**
 * UserRecord
 * 用户运行记录
 *
 * @author LRR
 * @since 2025/3/12
 */
@Data
@Document(collection = "UserRecord") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("用户运行记录")
public class UserRecord {

    /**
     * 用户Id
     */
    @Id
    private String userId;


    /**
     * 用户可运行的最大数量
     */
    private int doeMaxNum;


    /**
     * 用户已运行总数量
     */
    private int doeRunNum = 0;


    /**
     * 用户运行的Doe情况
     */
    private List<DoeRecord> doeRecord = new ArrayList<>();


    /**
     * 用户待运行的队列
     */
    public LinkedList<QueueObject> waitingQueue = new LinkedList<>(); // 等待队列


    public UserRecord(String userId, int doeMaxNum) {
        this.userId = userId;
        this.doeMaxNum = doeMaxNum;
    }
}
