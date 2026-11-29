package com.gaea.controller.debug;

import lombok.extern.slf4j.Slf4j;
import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.RequestBody;
import org.springframework.web.bind.annotation.RequestMapping;
import org.springframework.web.bind.annotation.RestController;

import java.util.Map;

@Slf4j
@RestController
@RequestMapping("debug")
public class FrontendOodaDebugController {

    @PostMapping("oodaChain")
    public Map<String, Object> reportOodaChain(@RequestBody Map<String, Object> payload) {
        if ("1".equals(System.getenv("LAVIC_DEBUG_FRONTEND_OODA"))) {
            log.info("frontend_ooda_chain payload={}", payload);
        }
        return Map.of("success", true);
    }
}
