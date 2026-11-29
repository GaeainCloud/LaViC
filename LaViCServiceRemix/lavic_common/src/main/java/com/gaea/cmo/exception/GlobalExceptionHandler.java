package com.gaea.cmo.exception;

import com.gaea.cmo.util.ResponseResult;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.http.HttpStatus;
import org.springframework.http.ResponseEntity;
import org.springframework.web.bind.annotation.ExceptionHandler;
import org.springframework.web.bind.annotation.RestControllerAdvice;

/**
 * Global exception handling for MVC controllers.
 */
@RestControllerAdvice(basePackages = "com.gaea.controller")
public class GlobalExceptionHandler {
    private static final Logger log = LoggerFactory.getLogger(GlobalExceptionHandler.class);

    @ExceptionHandler(BusinessException.class)
    public ResponseEntity<ResponseResult> handleBusinessException(BusinessException ex) {
        log.warn("Business exception, code={}, message={}", ex.getCode(), ex.getMessage(), ex);
        ResponseResult responseResult = ResponseResult.error(ex.getMessage());
        responseResult.setCode(ex.getCode());
        HttpStatus status = resolveHttpStatus(ex.getCode(), HttpStatus.BAD_REQUEST);
        return ResponseEntity.status(status).body(responseResult);
    }

    @ExceptionHandler(IllegalArgumentException.class)
    public ResponseEntity<ResponseResult> handleIllegalArgumentException(IllegalArgumentException ex) {
        log.warn("Illegal argument: {}", ex.getMessage(), ex);
        ResponseResult responseResult = ResponseResult.error(ex.getMessage());
        responseResult.setCode(ErrorCode.BAD_REQUEST.getCode());
        return ResponseEntity.status(HttpStatus.BAD_REQUEST).body(responseResult);
    }

    @ExceptionHandler(Exception.class)
    public ResponseEntity<ResponseResult> handleException(Exception ex) {
        log.error("Unhandled exception", ex);
        ResponseResult responseResult = ResponseResult.error(ErrorCode.SYSTEM_ERROR.getDefaultMessage());
        responseResult.setCode(ErrorCode.SYSTEM_ERROR.getCode());
        return ResponseEntity.status(HttpStatus.INTERNAL_SERVER_ERROR).body(responseResult);
    }

    private HttpStatus resolveHttpStatus(Integer code, HttpStatus fallback) {
        if (code == null) {
            return fallback;
        }
        if (code == 100) {
            return HttpStatus.BAD_REQUEST;
        }
        HttpStatus status = HttpStatus.resolve(code);
        if (status == null || status.is1xxInformational()) {
            return fallback;
        }
        return status;
    }
}
