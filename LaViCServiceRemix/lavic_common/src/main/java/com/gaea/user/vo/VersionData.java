package com.gaea.user.vo;

import lombok.Data;

/**
 * The type Version data.
 *
 * @Author lrr
 * @Date 2023 /5/25 13:31
 */
@Data
public class VersionData {
    /**
     * 版本号
     */
    private String versionNo;

    /**
     * 发布日期
     */
    private String releaseDate;

    /**
     * 时间段
     */
    private String yearSpan;

    /**
     * 组织名
     */
    private String organization;

    /**
     * Instantiates a new Version data.
     *
     * @param versionNo    the version no
     * @param releaseDate  the release date
     * @param yearSpan     the year span
     * @param organization the organization
     */
    public VersionData(String versionNo, String releaseDate, String yearSpan, String organization) {
        this.versionNo = versionNo;
        this.releaseDate = releaseDate;
        this.yearSpan = yearSpan;
        this.organization = organization;
    }
}
