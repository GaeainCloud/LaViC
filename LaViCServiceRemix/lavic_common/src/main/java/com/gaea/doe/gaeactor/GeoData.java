package com.gaea.doe.gaeactor;

import lombok.Data;

import java.util.List;

// 主类（根对象）
@Data
public class GeoData {
    private String type;
    private Integer resolution;
    private List<Feature> features;
    private String recordSig;
}

// Feature 类
 class Feature {
    private String type;
    private Properties properties;
    private Geometry geometry;
    
    public Feature() {}
    
    public Feature(String type, Properties properties, Geometry geometry) {
        this.type = type;
        this.properties = properties;
        this.geometry = geometry;
    }
    
    public String getType() {
        return type;
    }
    
    public void setType(String type) {
        this.type = type;
    }
    
    public Properties getProperties() {
        return properties;
    }
    
    public void setProperties(Properties properties) {
        this.properties = properties;
    }
    
    public Geometry getGeometry() {
        return geometry;
    }
    
    public void setGeometry(Geometry geometry) {
        this.geometry = geometry;
    }
}

// Properties 类
 class Properties {
    private AgentRouteId agentrouteid;
    private String color;
    private Integer heightlimitdown;
    private Integer heightlimitup;
    
    public Properties() {}
    
    public Properties(AgentRouteId agentrouteid, String color, Integer heightlimitdown, Integer heightlimitup) {
        this.agentrouteid = agentrouteid;
        this.color = color;
        this.heightlimitdown = heightlimitdown;
        this.heightlimitup = heightlimitup;
    }
    
    public AgentRouteId getAgentrouteid() {
        return agentrouteid;
    }
    
    public void setAgentrouteid(AgentRouteId agentrouteid) {
        this.agentrouteid = agentrouteid;
    }
    
    public String getColor() {
        return color;
    }
    
    public void setColor(String color) {
        this.color = color;
    }
    
    public Integer getHeightlimitdown() {
        return heightlimitdown;
    }
    
    public void setHeightlimitdown(Integer heightlimitdown) {
        this.heightlimitdown = heightlimitdown;
    }
    
    public Integer getHeightlimitup() {
        return heightlimitup;
    }
    
    public void setHeightlimitup(Integer heightlimitup) {
        this.heightlimitup = heightlimitup;
    }
}

// AgentRouteId 类
 class AgentRouteId {
    private String agentid;
    private Integer routeid;
    
    public AgentRouteId() {}
    
    public AgentRouteId(String agentid, Integer routeid) {
        this.agentid = agentid;
        this.routeid = routeid;
    }
    
    public String getAgentid() {
        return agentid;
    }
    
    public void setAgentid(String agentid) {
        this.agentid = agentid;
    }
    
    public Integer getRouteid() {
        return routeid;
    }
    
    public void setRouteid(Integer routeid) {
        this.routeid = routeid;
    }
}

// Geometry 类
 class Geometry {
    private String type;
    private List<List<Double>> coordinates;
    
    public Geometry() {}
    
    public Geometry(String type, List<List<Double>> coordinates) {
        this.type = type;
        this.coordinates = coordinates;
    }
    
    public String getType() {
        return type;
    }
    
    public void setType(String type) {
        this.type = type;
    }
    
    public List<List<Double>> getCoordinates() {
        return coordinates;
    }
    
    public void setCoordinates(List<List<Double>> coordinates) {
        this.coordinates = coordinates;
    }
}