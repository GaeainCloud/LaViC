package com.gaea.user.pojo;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import io.swagger.annotations.ApiModel;
import io.swagger.annotations.ApiModelProperty;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import lombok.experimental.Accessors;
import org.springframework.data.annotation.Id;
import org.springframework.data.mongodb.core.mapping.Document;

import java.util.List;

/**
 * The type Login user.
 *
 * @Author lrr
 * @Date 2023 /2/27 14:22
 */
@Data
@Document(collection = "LoginUser") //指定要对应的文档名（表名）
@Accessors(chain = true)
@ApiModel("LoginUser")
@JsonIgnoreProperties(ignoreUnknown = true)
@AllArgsConstructor
@NoArgsConstructor
public class LoginUser {
    /**
     * id
     */
    @Id
    @ApiModelProperty("_id")
    private String id = SnowflakeIdGenerator.getInstance().nextId().toString();


    /**
     * 账户
     * 同Id一样需要为唯一值
     */
    @ApiModelProperty("账户")
    private String username;

    /**
     * 头像
     */
    @ApiModelProperty("头像")
    private String avatar;

    /**
     * 头像
     */
    @ApiModelProperty("64位头像")
    private String avatarBase64;

    /**
     * 出生日期
     */
    @ApiModelProperty("出生日期")
    private List<Object> birthday;

    /**
     * 阵营
     * 所属方
     */
    @ApiModelProperty("阵营 所属方")
    private List<String> camps;

    /**
     * 创建部门
     */
    @ApiModelProperty("创建部门")
    private String createDept;

    /**
     * 创建时间
     */
    @ApiModelProperty("创建时间")
    private String createTime;

    /**
     * 创建用户
     */
    @ApiModelProperty("创建用户")
    private String createUser;

    /**
     * 邮箱
     */
    @ApiModelProperty("邮箱")
    private String email;

    /**
     * 密码
     */
    @ApiModelProperty("密码")
    private String password;

    /**
     * 电话
     */
    @ApiModelProperty("电话")
    private String phone;
//    private String postId;

    /**
     * 真实姓名
     */
    @ApiModelProperty("真实姓名")
    private String name;

    /**
     * 系统角色ID
     */
    @ApiModelProperty("系统角色ID")
    private List<String> systemRoleId;

    /**
     * 用户角色
     */
    @ApiModelProperty("用户角色")
    private List<String> userRoleId;

    /**
     * 用户名
     */
    @ApiModelProperty("角色名")
    private String roleName;

    /**
     * 性别
     */
    @ApiModelProperty("性别")
    private String sex;

    /**
     * 租户id
     */
    @ApiModelProperty("租户id")
    private List<String> tenantId;

    /**
     * token
     */
    @ApiModelProperty("token")
    private String token;


    /**
     * gitLab token
     */
    @ApiModelProperty("gitLab token")
    private String gitLabToken;

    /**
     * 修改时间
     */
    @ApiModelProperty("修改时间")
    private String updateTime;

    /**
     * 修改用户
     */
    @ApiModelProperty("修改用户")
    private String updateUser;


    /**
     * AI历史记录列表
     */
    @ApiModelProperty("AI历史记录列表")
    private List<String> aiHistoryIds;

    /**
     * 知识库列表
     */
    @ApiModelProperty("知识库列表")
    private List<String> knowledgeBases;

    /**
     * 实体id  来自实体中心
     */
    @ApiModelProperty("实体id  来自实体中心")
    private List<String> entityIds;


    /**
     * 是否可用
     * false : 未删除（可用）
     * true : 已删除
     */
    @ApiModelProperty("是否可用")
    private Boolean isDel = false;

    /**
     * 是否显示军标
     */
    @ApiModelProperty("是否显示军标")
    private String showMilitaryStandard = "227416230183360128";

    /**
     * 是否显示协议栈
     */
    @ApiModelProperty("是否显示协议栈")
    private Boolean showProtocolStack = false;


    /**
     * gitLabUserId
     */
    @ApiModelProperty("gitlab账号Id")
    private String gitLabUserId;


    /**
     * 是否使用doe
     */
    @ApiModelProperty("是否使用doe")
    private Boolean useDoe = false;

    /**
     * DOE最大运行数量
     */
    @ApiModelProperty("DOE最大运行数量")
    private Integer doeMaxRunNum = 5;


    /**
     * 态势线
     */
    @ApiModelProperty("态势线")
    private List<String> simulationLine;


    /**
     * 是否使用信息订阅工具
     */
    @ApiModelProperty("是否使用信息订阅工具")
    private Boolean  subscribe= false;


    /**
     * 是否显示颜色
     */
    @ApiModelProperty("是否显示颜色")
    private Boolean enableColor = false;

    /**
     * 地图图层
     */
    @ApiModelProperty("地图图层")
    private String mapLayer;

    /**
     *  系统模式
     */
    @ApiModelProperty("系统模式")
    private String sysMode;


    /**
     * 是否为内置用户
     */
    @ApiModelProperty("是否为内置用户")
    private boolean isBuiltIn = false;

    /**
     * 微信openId
     */
    @ApiModelProperty("微信openId")
    private String openId;


    public LoginUser(String id, String username,List<String> tenantId, List<String> camps, String email, String password, String name, List<String> userRoleId, String roleName, boolean isBuiltIn) {
        this.id = id;
        this.username = username;
        this.tenantId = tenantId;
        this.camps = camps;
        this.email = email;
        this.password = password;
        this.name = name;
        this.userRoleId = userRoleId;
        this.roleName = roleName;
        this.isBuiltIn = isBuiltIn;
    }
}
