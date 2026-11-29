package com.gaea.elevation.pojo;

import lombok.Data;

import java.io.Serializable;

@Data
public class ElevationBounds implements Serializable {
    private double minLongitude;
    private double minLatitude;
    private double maxLongitude;
    private double maxLatitude;
}
