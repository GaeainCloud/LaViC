package com.gaea.util.model;

import com.gaea.agent.dto.AgentDto;
import com.gaea.agent.pojo.Action;
import com.gaea.agent.pojo.Agent;
import com.gaea.agent.pojo.AgentCommonlyUsed;
import com.gaea.agent.pojo.AgentVo;
import com.gaea.agent.pojo.ModelUrlSymbol;
import com.gaea.agent.pojo.RelatedSimulation;
import com.gaea.agentinst.dto.AgentInstanceDto;
import com.gaea.agentinst.dto.PatternAction;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.camp.pojo.Camp;
import com.gaea.model.pojo.Model;
import com.gaea.model.pojo.ModelUrl;
import com.gaea.plugin.pojo.SmdComponent;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

import java.lang.reflect.Array;
import java.net.URI;
import java.util.List;
import java.util.Map;

/**
 * Resolves browser-facing MinIO URLs from the current deployment configuration.
 *
 * <p>LaViC historically persisted absolute MinIO URLs. Rebuilding these URLs at
 * the response and import boundaries keeps legacy records usable when a
 * deployment host changes without mutating MongoDB during application startup.</p>
 */
@Component
public class MinioAssetUrlResolver {

    private static final String DEFAULT_PUBLIC_ENDPOINT = "127.0.0.1:9000";

    private final String publicBaseUrl;
    private final String bucketName;

    public MinioAssetUrlResolver(
            @Value("${minio.publicEndpoint:" + DEFAULT_PUBLIC_ENDPOINT + "}") String publicEndpoint,
            @Value("${minio.bucketName:lavic}") String bucketName) {
        this.publicBaseUrl = normalizePublicEndpoint(publicEndpoint);
        this.bucketName = isBlank(bucketName) ? "lavic" : trimSlashes(bucketName);
    }

    /**
     * Builds a public URL for an object stored in this deployment's MinIO.
     */
    public String buildPublicUrl(String bucket, String objectName) {
        if (isBlank(objectName)) {
            return objectName;
        }
        String resolvedBucket = isBlank(bucket) ? bucketName : trimSlashes(bucket);
        return publicBaseUrl + "/" + resolvedBucket + "/" + trimLeadingSlashes(objectName);
    }

    /**
     * Replaces only the authority of legacy URLs that point at the configured
     * local MinIO bucket. External URLs and relative archive paths are retained.
     */
    public String resolveUrl(String rawUrl) {
        if (isBlank(rawUrl)) {
            return rawUrl;
        }

        try {
            URI uri = URI.create(rawUrl.trim());
            String scheme = uri.getScheme();
            String rawPath = uri.getRawPath();
            if (scheme == null
                    || !("http".equalsIgnoreCase(scheme) || "https".equalsIgnoreCase(scheme))
                    || !isConfiguredBucketPath(rawPath)) {
                return rawUrl;
            }

            StringBuilder resolved = new StringBuilder(publicBaseUrl).append(rawPath);
            if (uri.getRawQuery() != null) {
                resolved.append('?').append(uri.getRawQuery());
            }
            if (uri.getRawFragment() != null) {
                resolved.append('#').append(uri.getRawFragment());
            }
            return resolved.toString();
        } catch (IllegalArgumentException ignored) {
            return rawUrl;
        }
    }

    public void normalizeModelUrl(ModelUrl modelUrl) {
        if (modelUrl == null) {
            return;
        }

        if (!isBlank(modelUrl.getOssSig()) && isConfiguredBucket(modelUrl.getBucket())) {
            modelUrl.setBucket(bucketName);
            modelUrl.setUrl(buildPublicUrl(bucketName, modelUrl.getOssSig()));
            return;
        }

        if (isLocalAssetUrl(modelUrl.getUrl())) {
            modelUrl.setBucket(bucketName);
        }
        modelUrl.setUrl(resolveUrl(modelUrl.getUrl()));
    }

    public void normalizeModel(Model model) {
        if (model == null) {
            return;
        }
        normalizeModelUrl(model.getIcon());
        normalizeModelUrl(model.getThumbnail());
        normalizeModelUrl(model.getMapIconUrl());
        normalizeModelUrl(model.getPakUrl());
        normalizeModelUrls(model.getDimModelUrls());
    }

    public void normalizeAgent(Agent agent) {
        if (agent == null) {
            return;
        }
        normalizeModel(agent.getModel());
        normalizeModelUrlSymbols(agent.getModelUrlSymbols());
        normalizeActions(agent.getAxns());
        normalizeCommonlyUsed(agent.getAgentCommonlyUsed());
        agent.setAgentVideoUrl(resolveUrl(agent.getAgentVideoUrl()));
        normalizeRelatedSimulations(agent.getRelatedSimulation());
    }

    public void normalizeAgentVo(AgentVo agent) {
        if (agent == null) {
            return;
        }
        normalizeActions(agent.getAxns());
        normalizeCommonlyUsed(agent.getAgentCommonlyUsed());
        agent.setAgentVideoUrl(resolveUrl(agent.getAgentVideoUrl()));
        normalizeRelatedSimulations(agent.getRelatedSimulation());
    }

    public void normalizeAgentInstance(AgentInstance instance) {
        if (instance == null) {
            return;
        }
        normalizeModel(instance.getModel());
        normalizeModelUrlSymbols(instance.getModelUrlSymbols());
    }

    public void normalizeAgentDto(AgentDto agent) {
        if (agent != null) {
            normalizeModelUrlSymbols(agent.getModelUrlSymbols());
        }
    }

    public void normalizeAgentInstanceDto(AgentInstanceDto instance) {
        if (instance == null) {
            return;
        }
        normalizeModel(instance.getModel());
        normalizeModelUrlSymbols(instance.getModelUrlSymbols());
        if (instance.getSubAgentInstances() != null) {
            instance.getSubAgentInstances().forEach(this::normalizeAgentInstanceDto);
        }
    }

    public void normalizeSmdComponent(SmdComponent component) {
        if (component != null) {
            normalizeModelUrlSymbols(component.getModelUrlSymbols());
        }
    }

    public void normalizeCamp(Camp camp) {
        if (camp != null) {
            camp.setCampIcon(resolveUrl(camp.getCampIcon()));
        }
    }

    /**
     * Normalizes known response objects, including lists, maps, pages and arrays.
     * Unknown DTOs are deliberately left untouched.
     */
    public void normalizeResponseData(Object value) {
        if (value == null) {
            return;
        }
        if (value instanceof Agent) {
            normalizeAgent((Agent) value);
            return;
        }
        if (value instanceof AgentVo) {
            normalizeAgentVo((AgentVo) value);
            return;
        }
        if (value instanceof AgentDto) {
            normalizeAgentDto((AgentDto) value);
            return;
        }
        if (value instanceof AgentInstance) {
            normalizeAgentInstance((AgentInstance) value);
            return;
        }
        if (value instanceof AgentInstanceDto) {
            normalizeAgentInstanceDto((AgentInstanceDto) value);
            return;
        }
        if (value instanceof PatternAction) {
            normalizeActions(((PatternAction) value).getAction());
            return;
        }
        if (value instanceof SmdComponent) {
            normalizeSmdComponent((SmdComponent) value);
            return;
        }
        if (value instanceof Camp) {
            normalizeCamp((Camp) value);
            return;
        }
        if (value instanceof Model) {
            normalizeModel((Model) value);
            return;
        }
        if (value instanceof ModelUrl) {
            normalizeModelUrl((ModelUrl) value);
            return;
        }
        if (value instanceof ModelUrlSymbol) {
            normalizeModelUrlSymbol((ModelUrlSymbol) value);
            return;
        }
        if (value instanceof Action) {
            normalizeAction((Action) value);
            return;
        }
        if (value instanceof AgentCommonlyUsed) {
            normalizeCommonlyUsed((AgentCommonlyUsed) value);
            return;
        }
        if (value instanceof RelatedSimulation) {
            normalizeRelatedSimulation((RelatedSimulation) value);
            return;
        }
        if (value instanceof Map<?, ?>) {
            for (Object mapValue : ((Map<?, ?>) value).values()) {
                normalizeResponseData(mapValue);
            }
            return;
        }
        if (value instanceof Iterable<?>) {
            for (Object element : (Iterable<?>) value) {
                normalizeResponseData(element);
            }
            return;
        }
        if (value.getClass().isArray() && !value.getClass().getComponentType().isPrimitive()) {
            for (int index = 0; index < Array.getLength(value); index++) {
                normalizeResponseData(Array.get(value, index));
            }
        }
    }

    private void normalizeModelUrls(List<ModelUrl> modelUrls) {
        if (modelUrls != null) {
            modelUrls.forEach(this::normalizeModelUrl);
        }
    }

    private void normalizeModelUrlSymbols(List<ModelUrlSymbol> symbols) {
        if (symbols != null) {
            symbols.forEach(this::normalizeModelUrlSymbol);
        }
    }

    private void normalizeModelUrlSymbol(ModelUrlSymbol symbol) {
        if (symbol != null) {
            symbol.setSymbolName(resolveUrl(symbol.getSymbolName()));
            symbol.setThumbnail(resolveUrl(symbol.getThumbnail()));
        }
    }

    private void normalizeActions(List<Action> actions) {
        if (actions != null) {
            actions.forEach(this::normalizeAction);
        }
    }

    private void normalizeAction(Action action) {
        if (action != null) {
            action.setAxnIcon(resolveUrl(action.getAxnIcon()));
        }
    }

    private void normalizeCommonlyUsed(List<AgentCommonlyUsed> agents) {
        if (agents != null) {
            agents.forEach(this::normalizeCommonlyUsed);
        }
    }

    private void normalizeCommonlyUsed(AgentCommonlyUsed agent) {
        if (agent != null) {
            agent.setAgentThumbnail(resolveUrl(agent.getAgentThumbnail()));
        }
    }

    private void normalizeRelatedSimulations(List<RelatedSimulation> simulations) {
        if (simulations != null) {
            simulations.forEach(this::normalizeRelatedSimulation);
        }
    }

    private void normalizeRelatedSimulation(RelatedSimulation simulation) {
        if (simulation != null) {
            simulation.setIconUrl(resolveUrl(simulation.getIconUrl()));
        }
    }

    private boolean isLocalAssetUrl(String rawUrl) {
        if (isBlank(rawUrl)) {
            return false;
        }
        try {
            URI uri = URI.create(rawUrl.trim());
            return uri.getScheme() != null && isConfiguredBucketPath(uri.getRawPath());
        } catch (IllegalArgumentException ignored) {
            return false;
        }
    }

    private boolean isConfiguredBucket(String bucket) {
        return !isBlank(bucket) && bucketName.equals(trimSlashes(bucket));
    }

    private boolean isConfiguredBucketPath(String rawPath) {
        if (rawPath == null) {
            return false;
        }
        String prefix = "/" + bucketName;
        return rawPath.equals(prefix) || rawPath.startsWith(prefix + "/");
    }

    private static String normalizePublicEndpoint(String publicEndpoint) {
        String endpoint = isBlank(publicEndpoint) ? DEFAULT_PUBLIC_ENDPOINT : publicEndpoint.trim();
        if (!(endpoint.startsWith("http://") || endpoint.startsWith("https://"))) {
            endpoint = "http://" + endpoint;
        }
        while (endpoint.endsWith("/")) {
            endpoint = endpoint.substring(0, endpoint.length() - 1);
        }
        return endpoint;
    }

    private static String trimLeadingSlashes(String value) {
        int index = 0;
        while (index < value.length() && value.charAt(index) == '/') {
            index++;
        }
        return value.substring(index);
    }

    private static String trimSlashes(String value) {
        int start = 0;
        int end = value.length();
        while (start < end && value.charAt(start) == '/') {
            start++;
        }
        while (end > start && value.charAt(end - 1) == '/') {
            end--;
        }
        return value.substring(start, end);
    }

    private static boolean isBlank(String value) {
        return value == null || value.trim().isEmpty();
    }
}
