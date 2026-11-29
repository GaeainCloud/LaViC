package com.gaea.vo;

/**
 * 用户对象 sys_user
 *
 * @author wangzhong
 */
public class SSOSysDept {

	/** 部门ID */
	private Long deptId;

	/** 父部门ID */
	private Long parentId;

	/** 祖级列表 */
	private String ancestors;

	/** 部门名称 */
	private String deptName;

	/** 显示顺序 */
	private Integer orderNum;

	/** 负责人 */
	private String leader;

	/** 联系电话 */
	private String phone;

	/** 邮箱 */
	private String email;

	/** 部门状态:0正常,1停用 */
	private String status;

    /**
     * Gets dept id.
     *
     * @return the dept id
     */
    public Long getDeptId() {
		return deptId;
	}

    /**
     * Sets dept id.
     *
     * @param deptId the dept id
     */
    public void setDeptId(Long deptId) {
		this.deptId = deptId;
	}

    /**
     * Gets parent id.
     *
     * @return the parent id
     */
    public Long getParentId() {
		return parentId;
	}

    /**
     * Sets parent id.
     *
     * @param parentId the parent id
     */
    public void setParentId(Long parentId) {
		this.parentId = parentId;
	}

    /**
     * Gets ancestors.
     *
     * @return the ancestors
     */
    public String getAncestors() {
		return ancestors;
	}

    /**
     * Sets ancestors.
     *
     * @param ancestors the ancestors
     */
    public void setAncestors(String ancestors) {
		this.ancestors = ancestors;
	}

    /**
     * Gets dept name.
     *
     * @return the dept name
     */
    public String getDeptName() {
		return deptName;
	}

    /**
     * Sets dept name.
     *
     * @param deptName the dept name
     */
    public void setDeptName(String deptName) {
		this.deptName = deptName;
	}

    /**
     * Gets order num.
     *
     * @return the order num
     */
    public Integer getOrderNum() {
		return orderNum;
	}

    /**
     * Sets order num.
     *
     * @param orderNum the order num
     */
    public void setOrderNum(Integer orderNum) {
		this.orderNum = orderNum;
	}

    /**
     * Gets leader.
     *
     * @return the leader
     */
    public String getLeader() {
		return leader;
	}

    /**
     * Sets leader.
     *
     * @param leader the leader
     */
    public void setLeader(String leader) {
		this.leader = leader;
	}

    /**
     * Gets phone.
     *
     * @return the phone
     */
    public String getPhone() {
		return phone;
	}

    /**
     * Sets phone.
     *
     * @param phone the phone
     */
    public void setPhone(String phone) {
		this.phone = phone;
	}

    /**
     * Gets email.
     *
     * @return the email
     */
    public String getEmail() {
		return email;
	}

    /**
     * Sets email.
     *
     * @param email the email
     */
    public void setEmail(String email) {
		this.email = email;
	}

    /**
     * Gets status.
     *
     * @return the status
     */
    public String getStatus() {
		return status;
	}

    /**
     * Sets status.
     *
     * @param status the status
     */
    public void setStatus(String status) {
		this.status = status;
	}

	@Override
	public String toString() {
		StringBuilder builder = new StringBuilder();
		builder.append("SSOSysDept [deptId=");
		builder.append(deptId);
		builder.append(", parentId=");
		builder.append(parentId);
		builder.append(", ancestors=");
		builder.append(ancestors);
		builder.append(", deptName=");
		builder.append(deptName);
		builder.append(", orderNum=");
		builder.append(orderNum);
		builder.append(", leader=");
		builder.append(leader);
		builder.append(", phone=");
		builder.append(phone);
		builder.append(", email=");
		builder.append(email);
		builder.append(", status=");
		builder.append(status);
		builder.append("]");
		return builder.toString();
	}

}
