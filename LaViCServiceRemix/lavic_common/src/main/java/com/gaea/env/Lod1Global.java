package com.gaea.env;

import com.fasterxml.jackson.annotation.JsonProperty;
import lombok.Data;
import java.util.List;

@Data
public class Lod1Global {

    @JsonProperty("type")
    private String type;

    @JsonProperty("id")
    private String id;

    @JsonProperty("geometry")
    private Geometry geometry;

    @JsonProperty("geometry_name")
    private String geometryName;

    @JsonProperty("properties")
    private Properties properties;

    @Data
    public static class Geometry {

        @JsonProperty("type")
        private String type;

        @JsonProperty("coordinates")
        private List<List<List<List<Double>>>> coordinates;
    }

    @Data
    public static class Properties {

        @JsonProperty("ogc_fid")
        private long ogcFid;

        @JsonProperty("source")
        private String source;

        @JsonProperty("id")
        private String id;

        @JsonProperty("height")
        private double height;

        @JsonProperty("var")
        private double var;

        @JsonProperty("region")
        private String region;
    }
}