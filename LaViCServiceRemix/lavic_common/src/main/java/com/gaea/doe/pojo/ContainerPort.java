package com.gaea.doe.pojo;

import com.google.gson.annotations.SerializedName;
import lombok.Data;

@Data
public class ContainerPort {

  private Integer containerPort;

  private String hostIP;

  private String privateIP;


  private Integer hostPort;

  private String name;

  private String protocol;
}