package com.gaea.config;

import lombok.AllArgsConstructor;
import org.springframework.cloud.gateway.config.GatewayProperties;
import org.springframework.cloud.gateway.route.RouteLocator;
import org.springframework.cloud.gateway.support.NameUtils;
import org.springframework.context.annotation.Primary;
import org.springframework.stereotype.Component;
import springfox.documentation.swagger.web.SwaggerResource;
import springfox.documentation.swagger.web.SwaggerResourcesProvider;

import java.util.ArrayList;
import java.util.List;
import java.util.regex.Pattern;

/**
 * The type Swagger provider.
 *
 * @introduce: SwaggerProvider
 * @author: lk
 * @date: 2020 /6/4
 */
@Component
@Primary
@AllArgsConstructor
public class SwaggerProvider implements SwaggerResourcesProvider {

    /**
     * The constant API_URI.
     */
    public static final String API_URI = "/v2/api-docs";
    private static final Pattern DOC_ROUTE_PATTERN = Pattern.compile("^/api/v1/[^/]+/\\*\\*$");
    private final RouteLocator routeLocator;
    private final GatewayProperties gatewayProperties;


    @Override
    public List<SwaggerResource> get() {
        List<SwaggerResource> resources = new ArrayList<>();
        List<String> routes = new ArrayList<>();
        routeLocator.getRoutes().subscribe(route -> routes.add(route.getId()));
        
        gatewayProperties.getRoutes().stream()
            .filter(routeDefinition -> routes.contains(routeDefinition.getId()))
            .forEach(route -> {
                route.getPredicates().stream()
                    .filter(predicateDefinition -> ("Path").equalsIgnoreCase(predicateDefinition.getName()))
                    .forEach(predicateDefinition -> {
                        String pathArgs = predicateDefinition.getArgs().get(NameUtils.GENERATED_NAME_PREFIX + "0");
                        if (pathArgs == null || pathArgs.trim().isEmpty()) {
                            return;
                        }
                        String[] paths = pathArgs.split(",");
                        for (String rawPath : paths) {
                            String path = rawPath == null ? "" : rawPath.trim();
                            if (!DOC_ROUTE_PATTERN.matcher(path).matches()) {
                                continue;
                            }
                            String location = path.replace("/**", "") + API_URI;
                            resources.add(swaggerResource(route.getId(), location));
                            break;
                        }
                    });
            });
        return resources;
    }
    private SwaggerResource swaggerResource(String name, String location) {
        SwaggerResource swaggerResource = new SwaggerResource();
        swaggerResource.setName(name);
        swaggerResource.setLocation(location);
        swaggerResource.setSwaggerVersion("2.0");
        return swaggerResource;
    }
}
