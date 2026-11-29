package com.gaea.camp.pojo;

import io.swagger.annotations.ApiModel;
import lombok.AllArgsConstructor;
import lombok.Data;

@Data
@AllArgsConstructor
@ApiModel("阵营颜色")
public class CampColor {
    //颜色
    public String color;

    //坐标
    public int colorX;
    public int colorY;
}
