package com.gaea.cmo.exception;

import com.gaea.cmo.util.ResponseResult;
import org.springframework.boot.autoconfigure.condition.ConditionalOnClass;
import org.springframework.boot.autoconfigure.condition.ConditionalOnWebApplication;
import org.springframework.core.MethodParameter;
import org.springframework.http.HttpStatus;
import org.springframework.http.MediaType;
import org.springframework.http.converter.HttpMessageConverter;
import org.springframework.http.server.ServerHttpRequest;
import org.springframework.http.server.ServerHttpResponse;
import org.springframework.http.server.ServletServerHttpResponse;
import org.springframework.web.bind.annotation.RestControllerAdvice;
import org.springframework.web.servlet.mvc.method.annotation.ResponseBodyAdvice;

/**
 * Align HTTP status with ResponseResult.code for MVC responses.
 */
@RestControllerAdvice(basePackages = "com.gaea.controller")
@ConditionalOnClass(name = "org.springframework.web.servlet.mvc.method.annotation.ResponseBodyAdvice")
@ConditionalOnWebApplication(type = ConditionalOnWebApplication.Type.SERVLET)
public class ResponseResultStatusAdvice implements ResponseBodyAdvice<Object> {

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
        if (!(body instanceof ResponseResult)) {
            return body;
        }
        HttpStatus status = resolveStatus(((ResponseResult) body).getCode());
        if (status == null || !(response instanceof ServletServerHttpResponse)) {
            return body;
        }
        ((ServletServerHttpResponse) response).getServletResponse().setStatus(status.value());
        return body;
    }

    private HttpStatus resolveStatus(Integer code) {
        if (code == null) {
            return null;
        }
        if (code == 100) {
            return HttpStatus.BAD_REQUEST;
        }
        HttpStatus status = HttpStatus.resolve(code);
        if (status == null || status.is1xxInformational() || status.is3xxRedirection()) {
            return HttpStatus.INTERNAL_SERVER_ERROR;
        }
        return status;
    }
}
