package com.gaea.gantt;

import io.swagger.annotations.ApiModel;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

@Data
@Document(collection = "GanttInfo") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("航班时刻表，甘特图数据")
public class GanttInfo {
    private List<Flight> flights;
    private String simulationKey;
}
