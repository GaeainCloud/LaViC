package com.gaea.cmo.util;

import lombok.Data;

/**
 * The type MsgResponse result.
 *
 * @author 刘荣荣
 * @date 2022 /8/12 10:53
 */
@Data
public class ResponseResult {
    private Integer code;
    private String message;
    private Object data;
    private Boolean success;

    private ResponseResult() {
    }

    private ResponseResult(Boolean success, Integer code, String msg, Object result) {
        this.success=success;
        this.code = code;
        this.message = msg;
        this.data = result;
    }

    /**
     * Success response result.
     *
     * @param data the data
     * @return the response result
     */
    public static ResponseResult success(String message,Object data){
        return new ResponseResult(true,200,message,data);
    }


    /**
     * Success response result.
     *
     * @param data the data
     * @return the response result
     */
    public static ResponseResult success(Object data){
        return new ResponseResult(true,200,"",data);
    }

    /**
     * Error response result.
     *
     * @param data the data
     * @return the response result
     */
    public static ResponseResult error(Object data){
        return new ResponseResult(false,502,"",data);
    }

    /**
     * None response result.
     *
     * @param message the message
     * @return the response result
     */
    public static ResponseResult none(String message){
        return new ResponseResult(false,100,message,null);
    }

    /**
     * Not found response result.
     *
     * @param message the message
     * @return the response result
     */
    public static ResponseResult notFound(String message){
        return new ResponseResult(false,404,message,null);
    }

    /**
     * Warn response result.
     *
     * @param message the message
     * @return the response result
     */
    public static ResponseResult warn(String message){
        return new ResponseResult(false,402,message,null);
    }
    /**
     * Warn response result.
     *
     * @param result the message
     * @return the response result
     */
    public static ResponseResult warn(Object result){
        return new ResponseResult(false,402,"校验未通过！",result);
    }

    /**
     * Error response result.
     *
     * @param message the data
     * @return the response result
     */
    public static ResponseResult error(String message){
        return new ResponseResult(false,502, message,null);
    }
    /**
     * fail response result.
     *
     * @param message the data
     * @return the response result
     */
    public static ResponseResult fail(String message){
        return new ResponseResult(false,501, message,null);
    }

    /**
     * fail response result.
     *
     * @param message the data
     * @return the response result
     */
    public static ResponseResult fail(String message,Object data){
        return new ResponseResult(false,501, message,data);
    }
}
