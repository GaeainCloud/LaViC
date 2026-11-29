package com.gaea.vo;

import java.io.Serializable;

/**
 * 响应信息主体
 *
 * @param <T> the type parameter
 * @author wangzhong
 */
public class R<T> implements Serializable
{
    private static final long serialVersionUID = 1L;

    /**
     * 成功
     */
    public static final int SUCCESS = 200;

    /**
     * 失败
     */
    public static final int FAIL = 500;

    private int code;

    private String msg;

    private T data;

    /**
     * Ok r.
     *
     * @param <T> the type parameter
     * @return the r
     */
    public static <T> R<T> ok()
    {
        return restResult(null, SUCCESS, null);
    }

    /**
     * Ok r.
     *
     * @param <T>  the type parameter
     * @param data the data
     * @return the r
     */
    public static <T> R<T> ok(T data)
    {
        return restResult(data, SUCCESS, null);
    }

    /**
     * Ok r.
     *
     * @param <T>  the type parameter
     * @param data the data
     * @param msg  the msg
     * @return the r
     */
    public static <T> R<T> ok(T data, String msg)
    {
        return restResult(data, SUCCESS, msg);
    }

    /**
     * Fail r.
     *
     * @param <T> the type parameter
     * @return the r
     */
    public static <T> R<T> fail()
    {
        return restResult(null, FAIL, null);
    }

    /**
     * Fail r.
     *
     * @param <T> the type parameter
     * @param msg the msg
     * @return the r
     */
    public static <T> R<T> fail(String msg)
    {
        return restResult(null, FAIL, msg);
    }

    /**
     * Fail r.
     *
     * @param <T>  the type parameter
     * @param data the data
     * @return the r
     */
    public static <T> R<T> fail(T data)
    {
        return restResult(data, FAIL, null);
    }

    /**
     * Fail r.
     *
     * @param <T>  the type parameter
     * @param data the data
     * @param msg  the msg
     * @return the r
     */
    public static <T> R<T> fail(T data, String msg)
    {
        return restResult(data, FAIL, msg);
    }

    /**
     * Fail r.
     *
     * @param <T>  the type parameter
     * @param code the code
     * @param msg  the msg
     * @return the r
     */
    public static <T> R<T> fail(int code, String msg)
    {
        return restResult(null, code, msg);
    }

    private static <T> R<T> restResult(T data, int code, String msg)
    {
        R<T> apiResult = new R<>();
        apiResult.setCode(code);
        apiResult.setData(data);
        apiResult.setMsg(msg);
        return apiResult;
    }

    /**
     * Gets code.
     *
     * @return the code
     */
    public int getCode()
    {
        return code;
    }

    /**
     * Sets code.
     *
     * @param code the code
     */
    public void setCode(int code)
    {
        this.code = code;
    }

    /**
     * Gets msg.
     *
     * @return the msg
     */
    public String getMsg()
    {
        return msg;
    }

    /**
     * Sets msg.
     *
     * @param msg the msg
     */
    public void setMsg(String msg)
    {
        this.msg = msg;
    }

    /**
     * Gets data.
     *
     * @return the data
     */
    public T getData()
    {
        return data;
    }

    /**
     * Sets data.
     *
     * @param data the data
     */
    public void setData(T data)
    {
        this.data = data;
    }

    /**
     * Is error boolean.
     *
     * @param <T> the type parameter
     * @param ret the ret
     * @return the boolean
     */
    public static <T> Boolean isError(R<T> ret)
    {
        return !isSuccess(ret);
    }

    /**
     * Is success boolean.
     *
     * @param <T> the type parameter
     * @param ret the ret
     * @return the boolean
     */
    public static <T> Boolean isSuccess(R<T> ret)
    {
        return R.SUCCESS == ret.getCode();
    }
}
