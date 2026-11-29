package com.gaea.controller.log;

import com.gaea.service.log.LogService;
import io.swagger.annotations.Api;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.RestController;

/**
 * LogController
 * <p>
 *
 * @author LRR
 * @since 2025/3/26
 */
@RestController
@Controller("simulationLog")
@Api(description = "想定日志管理", tags = "想定日志管理")
public class LogController {
    @Autowired
    private LogService logService;



}
