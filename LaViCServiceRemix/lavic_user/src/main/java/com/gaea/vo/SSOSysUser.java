package com.gaea.vo;

/**
 * 用户对象 sys_user
 */
public class SSOSysUser {

	/** 用户ID */
	private Long userId;

	/** 部门ID */
	private Long deptId;

	/** 用户账号 */
	private String userName;

	/** 用户昵称 */
	private String nickName;

	/** 用户邮箱 */
	private String email;

	/** 手机号码 */
	private String phonenumber;

	/** 用户性别 */
	private String sex;

	/** 用户头像 */
	private String avatar;

	/** 帐号状态（0正常 1停用） */
	private String status;

	private String userType;

    /**
     * Gets user id.
     *
     * @return the user id
     */
    public Long getUserId() {
		return userId;
	}

    /**
     * Sets user id.
     *
     * @param userId the user id
     */
    public void setUserId(Long userId) {
		this.userId = userId;
	}

    /**
     * Is admin boolean.
     *
     * @return the boolean
     */
    public boolean isAdmin() {
		return isAdmin(this.userId);
	}

    /**
     * Is admin boolean.
     *
     * @param userId the user id
     * @return the boolean
     */
    public static boolean isAdmin(Long userId) {
		return userId != null && 1L == userId;
	}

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
     * Gets nick name.
     *
     * @return the nick name
     */
    public String getNickName() {
		return nickName;
	}

    /**
     * Sets nick name.
     *
     * @param nickName the nick name
     */
    public void setNickName(String nickName) {
		this.nickName = nickName;
	}

    /**
     * Gets user name.
     *
     * @return the user name
     */
    public String getUserName() {
		return userName;
	}

    /**
     * Sets user name.
     *
     * @param userName the user name
     */
    public void setUserName(String userName) {
		this.userName = userName;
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
     * Gets phonenumber.
     *
     * @return the phonenumber
     */
    public String getPhonenumber() {
		return phonenumber;
	}

    /**
     * Sets phonenumber.
     *
     * @param phonenumber the phonenumber
     */
    public void setPhonenumber(String phonenumber) {
		this.phonenumber = phonenumber;
	}

    /**
     * Gets sex.
     *
     * @return the sex
     */
    public String getSex() {
		return sex;
	}

    /**
     * Sets sex.
     *
     * @param sex the sex
     */
    public void setSex(String sex) {
		this.sex = sex;
	}

    /**
     * Gets avatar.
     *
     * @return the avatar
     */
    public String getAvatar() {
		return avatar;
	}

    /**
     * Sets avatar.
     *
     * @param avatar the avatar
     */
    public void setAvatar(String avatar) {
		this.avatar = avatar;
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

    /**
     * Sets user type.
     *
     * @param userType the user type
     */
    public void setUserType(String userType) {
		this.userType = userType;
	}

    /**
     * Gets user type.
     *
     * @return the user type
     */
    public String getUserType() {
		return userType;
	}

	@Override
	public String toString() {
		StringBuilder builder = new StringBuilder();
		builder.append("SSOSysUser [userId=");
		builder.append(userId);
		builder.append(", deptId=");
		builder.append(deptId);
		builder.append(", userName=");
		builder.append(userName);
		builder.append(", nickName=");
		builder.append(nickName);
		builder.append(", email=");
		builder.append(email);
		builder.append(", phonenumber=");
		builder.append(phonenumber);
		builder.append(", sex=");
		builder.append(sex);
		builder.append(", avatar=");
		builder.append(avatar);
		builder.append(", status=");
		builder.append(status);
		builder.append(", userType=");
		builder.append(userType);
		builder.append("]");
		return builder.toString();
	}
	
}
