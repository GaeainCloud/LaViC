package com.gaea.cmo.util;

import com.gaea.doe.gaeactor.SensingAgent;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.SocketTimeoutException;
import java.net.URL;
import java.nio.charset.StandardCharsets;

/**
 * The type Http client.
 */
public class HttpClient {
    private static final int DEFAULT_CONNECT_TIMEOUT_MS = 5000;

    /**
     * Post请求接口
     *
     * @param param  the param
     * @param url    the url
     * @param method the method
     * @return string
     * @throws Exception the exception
     */
    public static String linkGaeactor(Object param, String url, String method) throws Exception {
        return linkGaeactor(param, url, method, null);
    }

    public static String linkGaeactor(Object param, String url, String method, Integer readTimeoutMs) throws Exception {
        System.out.println("url:" + url);
        URL obj = new URL(url);
        HttpURLConnection connection = (HttpURLConnection) obj.openConnection();

        // 设置请求方法
        connection.setRequestMethod(method);

        // 设置连接超时时间
        connection.setConnectTimeout(DEFAULT_CONNECT_TIMEOUT_MS);
        if (readTimeoutMs != null && readTimeoutMs > 0) {
            connection.setReadTimeout(readTimeoutMs);
        }

        // 设置请求头
        connection.setRequestProperty("accept", "application/json");
        connection.setRequestProperty("Accept-Charset", "UTF-8");
        connection.setRequestProperty("Content-Type", "application/json; charset=UTF-8");

        if (param != null) {
            // 启用输出流并写入JSON数据
            connection.setDoOutput(true);
            try (OutputStream os = connection.getOutputStream()) {
                byte[] input = param.toString().getBytes(StandardCharsets.UTF_8);
                os.write(input, 0, input.length);
            } catch (IOException e) {
                // 如果写入请求体时发生异常，直接返回 null
                System.err.println("Error writing request body: " + e.getMessage());
                e.printStackTrace();
                return null;
            }
        }

        // 获取响应代码
        int responseCode = connection.getResponseCode();
        String responseMessage = connection.getResponseMessage();

        // 读取响应内容
        StringBuilder response = new StringBuilder();
        try (BufferedReader in = new BufferedReader(new InputStreamReader(connection.getInputStream(), StandardCharsets.UTF_8))) {
            String inputLine;
            while ((inputLine = in.readLine()) != null) {
                response.append(inputLine);
            }
        } catch (Exception e) {
            // 其他 I/O 异常，返回 null
            System.err.println("Error reading response: " + e.getMessage());
            e.printStackTrace();
            return null;
        } finally {
            // 确保连接关闭
            connection.disconnect();
        }

        // 如果响应内容为空，返回响应消息
        if (response.toString().isEmpty()) {
            return responseMessage;
        } else {
            return response.toString();
        }
    }

    public static void main(String[] args) {
        SensingAgent sensingAgent = new SensingAgent();
        try {
            linkGaeactor(null,"http://127.0.0.1:8000/stop?","POST");
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }
}
