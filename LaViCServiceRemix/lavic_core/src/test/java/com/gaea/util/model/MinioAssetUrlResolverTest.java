package com.gaea.util.model;

import com.gaea.agent.pojo.Action;
import com.gaea.agent.pojo.Agent;
import com.gaea.agent.pojo.AgentCommonlyUsed;
import com.gaea.agent.pojo.ModelUrlSymbol;
import com.gaea.agent.pojo.RelatedSimulation;
import com.gaea.agentinst.dto.AgentInstanceDto;
import com.gaea.agentinst.dto.PatternAction;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.camp.pojo.Camp;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.controller.advice.MinioAssetUrlResponseAdvice;
import com.gaea.model.pojo.Model;
import com.gaea.model.pojo.ModelUrl;
import org.junit.jupiter.api.Test;

import java.util.Arrays;
import java.util.Collections;

import static org.junit.jupiter.api.Assertions.assertEquals;

class MinioAssetUrlResolverTest {

    private final MinioAssetUrlResolver resolver =
            new MinioAssetUrlResolver("172.20.10.4:9000", "lavic");

    @Test
    void replacesOnlyLegacyLocalMinioAuthorities() {
        assertEquals(
                "http://172.20.10.4:9000/lavic/model.glb?download=1#preview",
                resolver.resolveUrl("http://192.168.0.7:9000/lavic/model.glb?download=1#preview")
        );
        assertEquals(
                "https://assets.example.com/other/model.glb",
                resolver.resolveUrl("https://assets.example.com/other/model.glb")
        );
        assertEquals(
                "archive/models/model.glb",
                resolver.resolveUrl("archive/models/model.glb")
        );
    }

    @Test
    void rebuildsStructuredModelUrlsFromBucketAndObjectKey() {
        ModelUrl modelUrl = new ModelUrl();
        modelUrl.setBucket("lavic");
        modelUrl.setOssSig("70f6cdaa.glb");
        modelUrl.setUrl("http://192.168.0.7:9000/lavic/old-name.glb");

        resolver.normalizeModelUrl(modelUrl);

        assertEquals("http://172.20.10.4:9000/lavic/70f6cdaa.glb", modelUrl.getUrl());
        assertEquals("lavic", modelUrl.getBucket());
    }

    @Test
    void retainsExternalModelUrlsEvenWhenTheyHaveAnObjectKey() {
        ModelUrl modelUrl = new ModelUrl();
        modelUrl.setBucket("external-assets");
        modelUrl.setOssSig("model.glb");
        modelUrl.setUrl("https://assets.example.com/models/model.glb");

        resolver.normalizeModelUrl(modelUrl);

        assertEquals("https://assets.example.com/models/model.glb", modelUrl.getUrl());
        assertEquals("external-assets", modelUrl.getBucket());
    }

    @Test
    void acceptsConfiguredHttpsEndpointsWithoutAddingHttp() {
        MinioAssetUrlResolver httpsResolver =
                new MinioAssetUrlResolver("https://assets.example.com/", "lavic");

        assertEquals(
                "https://assets.example.com/lavic/model.glb",
                httpsResolver.buildPublicUrl("lavic", "model.glb")
        );
    }

    @Test
    void normalizesAllKnownAgentAssetFields() {
        ModelUrl dimModel = localModelUrl("model.glb");
        ModelUrl thumbnail = localModelUrl("thumbnail.png");
        ModelUrl mapIcon = localModelUrl("map-icon.png");
        Model model = new Model();
        model.setDimModelUrls(Collections.singletonList(dimModel));
        model.setThumbnail(thumbnail);
        model.setMapIconUrl(mapIcon);

        ModelUrlSymbol symbol = new ModelUrlSymbol();
        symbol.setSymbolName(legacyUrl("map-icon.png"));
        symbol.setThumbnail(legacyUrl("thumbnail.png"));

        Action action = new Action();
        action.setAxnIcon(legacyUrl("action.png"));

        AgentCommonlyUsed commonlyUsed = new AgentCommonlyUsed();
        commonlyUsed.setAgentThumbnail(legacyUrl("common.png"));

        RelatedSimulation relatedSimulation = new RelatedSimulation();
        relatedSimulation.setIconUrl(legacyUrl("scenario.png"));

        Agent agent = new Agent();
        agent.setModel(model);
        agent.setModelUrlSymbols(Collections.singletonList(symbol));
        agent.setAxns(Collections.singletonList(action));
        agent.setAgentCommonlyUsed(Collections.singletonList(commonlyUsed));
        agent.setAgentVideoUrl(legacyUrl("video.mp4"));
        agent.setRelatedSimulation(Collections.singletonList(relatedSimulation));

        resolver.normalizeAgent(agent);

        assertEquals(currentUrl("model.glb"), dimModel.getUrl());
        assertEquals(currentUrl("thumbnail.png"), symbol.getThumbnail());
        assertEquals(currentUrl("map-icon.png"), symbol.getSymbolName());
        assertEquals(currentUrl("action.png"), action.getAxnIcon());
        assertEquals(currentUrl("common.png"), commonlyUsed.getAgentThumbnail());
        assertEquals(currentUrl("video.mp4"), agent.getAgentVideoUrl());
        assertEquals(currentUrl("scenario.png"), relatedSimulation.getIconUrl());
    }

    @Test
    void normalizesInstancesCampsAndContainerResponses() {
        AgentInstance instance = new AgentInstance();
        Model model = new Model();
        model.setDimModelUrls(Collections.singletonList(localModelUrl("instance.glb")));
        instance.setModel(model);

        Camp camp = new Camp();
        camp.setCampIcon(legacyUrl("camp.png"));

        resolver.normalizeResponseData(Arrays.asList(instance, camp));

        assertEquals(currentUrl("instance.glb"), instance.getModel().getDimModelUrls().get(0).getUrl());
        assertEquals(currentUrl("camp.png"), camp.getCampIcon());
    }

    @Test
    void responseAdviceNormalizesResponseResultData() {
        Camp camp = new Camp();
        camp.setCampIcon(legacyUrl("camp.png"));
        ResponseResult response = ResponseResult.success(camp);

        new MinioAssetUrlResponseAdvice(resolver)
                .beforeBodyWrite(response, null, null, null, null, null);

        assertEquals(currentUrl("camp.png"), camp.getCampIcon());
    }

    @Test
    void normalizesNestedInstanceDtosAndActionResponses() {
        AgentInstanceDto child = new AgentInstanceDto();
        Model childModel = new Model();
        childModel.setDimModelUrls(Collections.singletonList(localModelUrl("child.glb")));
        child.setModel(childModel);

        AgentInstanceDto parent = new AgentInstanceDto();
        parent.setSubAgentInstances(Collections.singletonList(child));

        Action action = new Action();
        action.setAxnIcon(legacyUrl("action.png"));
        PatternAction patternAction = new PatternAction();
        patternAction.setAction(Collections.singletonList(action));

        resolver.normalizeResponseData(Arrays.asList(parent, patternAction));

        assertEquals(
                currentUrl("child.glb"),
                child.getModel().getDimModelUrls().get(0).getUrl()
        );
        assertEquals(currentUrl("action.png"), action.getAxnIcon());
    }

    private ModelUrl localModelUrl(String objectName) {
        ModelUrl modelUrl = new ModelUrl();
        modelUrl.setBucket("lavic");
        modelUrl.setOssSig(objectName);
        modelUrl.setUrl(legacyUrl(objectName));
        return modelUrl;
    }

    private String legacyUrl(String objectName) {
        return "http://192.168.31.218:9000/lavic/" + objectName;
    }

    private String currentUrl(String objectName) {
        return "http://172.20.10.4:9000/lavic/" + objectName;
    }
}
