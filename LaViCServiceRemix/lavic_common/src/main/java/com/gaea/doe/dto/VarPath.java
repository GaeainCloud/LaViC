package com.gaea.doe.dto;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * The type Var path.
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
public class VarPath {

    /**
     * 参数路径
     */
    private String path;

    /**
     * 参数说明
     */
    private String note = "0";

    /**
     * 中文名
     */
    public String varName = "0";


    /**
     * 参数英文名
     */
    public String varNameI18n  = "";


    /**
     * Instantiates a new Var path.
     *
     * @param path the path
     * @param note the note
     */
    public VarPath(String path, String note) {
        this.path = path;
        this.note = note;
    }
}
