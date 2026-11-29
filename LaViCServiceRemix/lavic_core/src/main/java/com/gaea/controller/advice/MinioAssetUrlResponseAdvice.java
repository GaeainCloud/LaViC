package com.gaea.controller.advice;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.util.model.MinioAssetUrlResolver;
import org.springframework.core.MethodParameter;
import org.springframework.http.MediaType;
import org.springframework.http.converter.HttpMessageConverter;
import org.springframework.http.server.ServerHttpRequest;
import org.springframework.http.server.ServerHttpResponse;
import org.springframework.web.bind.annotation.RestControllerAdvice;
import org.springframework.web.servlet.mvc.method.annotation.ResponseBodyAdvice;

/**
 * Makes persisted MinIO links portable across deployments without modifying
 * database records while the response is being produced.
 */
@RestControllerAdvice(basePackages = "com.gaea.controller")
public class MinioAssetUrlResponseAdvice implements ResponseBodyAdvice<Object> {

    private final MinioAssetUrlResolver assetUrlResolver;

    public MinioAssetUrlResponseAdvice(MinioAssetUrlResolver assetUrlResolver) {
        this.assetUrlResolver = assetUrlResolver;
    }

    @Override
    public boolean supports(MethodParameter returnType, Class<? extends HttpMessageConverter<?>> converterType) {
        return true;
    }

    @Override
    public Object beforeBodyWrite(
            Object body,
            MethodParameter returnType,
            MediaType selectedContentType,
            Class<? extends HttpMessageConverter<?>> selectedConverterType,
            ServerHttpRequest request,
            ServerHttpResponse response) {
        if (body instanceof ResponseResult) {
            assetUrlResolver.normalizeResponseData(((ResponseResult) body).getData());
        } else {
            assetUrlResolver.normalizeResponseData(body);
        }
        return body;
    }
}
