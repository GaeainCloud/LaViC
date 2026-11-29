package com.gaea.elevation.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.Data;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;
import org.springframework.data.mongodb.core.index.CompoundIndex;

import java.io.Serializable;
import java.util.ArrayList;
import java.util.List;

@Data
@Accessors(chain = true)
@Document(collection = "ElevationAsset")
@CompoundIndex(name = "uk_elevation_tile_content",
        def = "{'checksum':1,'latitude':1,'longitude':1,'sampleCount':1}", unique = true)
@JsonIgnoreProperties(ignoreUnknown = true)
@ApiModel("高程数据资产")
public class ElevationAsset implements Serializable {
    @Id
    private String elevationSig = "elevation_" + SnowflakeIdGenerator.getInstance().nextId();

    @ApiModelProperty("资产名称")
    private String assetName;

    @ApiModelProperty("资产描述")
    private String description;

    @ApiModelProperty("HGT原始文件名")
    private String fileName;

    @ApiModelProperty("相对于高程根目录的物理文件路径")
    private String relativePath;

    @ApiModelProperty("HGT文件在当前服务器上的完整存放位置")
    private String filePath;

    @ApiModelProperty("文件SHA-256")
    private String checksum;

    @ApiModelProperty("文件字节数")
    private long fileSize;

    @ApiModelProperty("瓦片左下角纬度")
    private int latitude;

    @ApiModelProperty("瓦片左下角经度")
    private int longitude;

    @ApiModelProperty("瓦片地理范围")
    private ElevationBounds bounds;

    @ApiModelProperty("单边采样点数，通常为1201或3601")
    private int sampleCount;

    @ApiModelProperty("分辨率类型，例如SRTM1、SRTM3")
    private String resolutionType;

    @ApiModelProperty("坐标系")
    private String coordinateSystem = "EPSG:4326";

    @ApiModelProperty("READY、DISABLED")
    private String status = "READY";

    @ApiModelProperty("可访问租户")
    private List<String> bindTenants = new ArrayList<>();

    private Audit audit;
}
