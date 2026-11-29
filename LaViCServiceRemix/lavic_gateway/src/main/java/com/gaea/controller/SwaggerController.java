package com.gaea.controller;

import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.http.HttpStatus;
import org.springframework.http.ResponseEntity;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.RequestMapping;
import org.springframework.web.bind.annotation.RestController;
import reactor.core.publisher.Mono;
import springfox.documentation.swagger.web.SecurityConfiguration;
import springfox.documentation.swagger.web.SecurityConfigurationBuilder;
import springfox.documentation.swagger.web.SwaggerResourcesProvider;
import springfox.documentation.swagger.web.UiConfiguration;
import springfox.documentation.swagger.web.UiConfigurationBuilder;

import java.util.Optional;

/**
 * Swagger resource endpoints for Spring Cloud Gateway(WebFlux).
 */
@RestController
@RequestMapping({"/swagger-resources", "/null/swagger-resources"})
public class SwaggerController {
    @Autowired(required = false)
    private SecurityConfiguration securityConfiguration;

    @Autowired(required = false)
    private UiConfiguration uiConfiguration;

    private final SwaggerResourcesProvider swaggerResources;

    @Autowired
    public SwaggerController(SwaggerResourcesProvider swaggerResources) {
        this.swaggerResources = swaggerResources;
    }

    @GetMapping("/configuration/security")
    public Mono<ResponseEntity<SecurityConfiguration>> securityConfiguration() {
        SecurityConfiguration configuration = Optional.ofNullable(securityConfiguration)
                .orElse(SecurityConfigurationBuilder.builder().build());
        return Mono.just(new ResponseEntity<>(configuration, HttpStatus.OK));
    }

    @GetMapping("/configuration/ui")
    public Mono<ResponseEntity<UiConfiguration>> uiConfiguration() {
        UiConfiguration configuration = Optional.ofNullable(uiConfiguration)
                .orElse(UiConfigurationBuilder.builder().build());
        return Mono.just(new ResponseEntity<>(configuration, HttpStatus.OK));
    }

    @GetMapping
    public Mono<ResponseEntity<Object>> swaggerResources() {
        return Mono.just(new ResponseEntity<>(swaggerResources.get(), HttpStatus.OK));
    }
}
