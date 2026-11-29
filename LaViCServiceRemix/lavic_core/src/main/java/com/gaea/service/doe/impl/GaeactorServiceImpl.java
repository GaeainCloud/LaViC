package com.gaea.service.doe.impl;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.cmo.util.GaeactorUtil;
import com.gaea.cmo.util.HttpClient;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.dto.ActionScript;
import com.gaea.doe.dto.OodaScript;
import com.gaea.doe.gaeactor.*;
import com.gaea.doe.pojo.ContainerPort;
import com.gaea.doe.pojo.DoeInstanceConnect;
import com.gaea.service.doe.GaeactorService;
import com.gaea.util.doe.RsaCrypto;
import com.gaea.util.doe.RsaKeyUtil;
import com.google.gson.Gson;
import org.jetbrains.annotations.NotNull;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.stereotype.Service;

import java.nio.charset.StandardCharsets;
import java.security.PublicKey;
import java.util.Base64;
import java.util.List;

/**
 * GaeactorServiceImpl
 * <p>
 * @author LRR
 * @since 2025/12/18
 */
@Service
public class GaeactorServiceImpl implements GaeactorService {
    private static final ObjectMapper OBJECT_MAPPER = new ObjectMapper();

    @Value("${rsa.pubKeyPath}")
    private String pubKeyPath;

    @Value("${rsa.priKeyPath}")
    private String priKeyPath;

    @Value("${Gaeactor.reviewUrl}")
    private String reviewUrl;
    @Autowired
    private MongoTemplate mongoTemplate;


    Gson gson = new Gson();

    public GaeactorServiceImpl() {
        try {
            /* 1. 只读一次，缓存到内存 */
        } catch (Exception e) {
            /* 2. 启动失败就快速失败，避免运行时才发现 */
            throw new IllegalStateException("加载 POI RSA 公钥失败", e);
        }
    }



    private ContainerPort getPort(String recordSig,String serviceName) {
        DoeInstanceConnect connect = mongoTemplate.findById(recordSig, DoeInstanceConnect.class);
        if(connect == null){
            return null;
        }
        List<ContainerPort> ports = connect.getPorts();
        if(ports == null || ports.size() == 0){
            return null;
        }
        ContainerPort containerPort = ports.stream()
                .filter(port -> serviceName.equals(port.getName()))
                .findFirst()
                .orElse(null);
        return containerPort;
    }

    private static @NotNull ResponseResult getResponseResult(Object param, String url,String method) {
        try {
            String response = HttpClient.linkGaeactor(param, url, method);
            return ResponseResult.success(response);
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }

    private static @NotNull ResponseResult getJsonResponseResult(Object param, String url, String method) {
        try {
            String response = HttpClient.linkGaeactor(param, url, method);
            return ResponseResult.success(parseJsonResponse(response));
        } catch (Exception e) {
            return ResponseResult.error("获取引擎运行状态失败: " + e.getMessage());
        }
    }

    static Object parseJsonResponse(String response) throws Exception {
        if (response == null || response.trim().isEmpty()) {
            throw new IllegalArgumentException("引擎返回为空");
        }
        return OBJECT_MAPPER.readValue(response, Object.class);
    }


    /**
     * 获取到目标列表
     * @param sensingAgent
     * @return
     */
    @Override
    public ResponseResult sensingAgentQueryRunning(SensingAgent sensingAgent) {
        String json = gson.toJson(sensingAgent);
        ContainerPort connect = getPort(sensingAgent.getRecordSig(), "gaeactor_hub_manager_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/SensingAgentQueryRunning";
        return getResponseResult(json, url,"POST");
    }

    /**
     * 获取指派列表
     * @param sensingAgent
     * @return
     */
    @Override
    public ResponseResult attachAgentQueryRunning(SensingAgent sensingAgent) {
        String json = gson.toJson(sensingAgent);
        ContainerPort connect = getPort(sensingAgent.getRecordSig(), "gaeactor_hub_manager_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/AttachAgentQueryRunning";
        return getResponseResult(json, url,"POST");
    }

    /**
     * 目标挂载接口
     * @param gaeactorTargetDto
     * @return
     */
    @Override
    public ResponseResult targetAgentQueryRunning(GaeactorTargetDto gaeactorTargetDto) {
        String json = gson.toJson(gaeactorTargetDto);
        ContainerPort connect = getPort(gaeactorTargetDto.getRecordSig(), "gaeactor_hub_manager_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/TargetAgentQueryRunning";
        return getResponseResult(json, url,"POST");
    }

    /**
     * 子级或协作的挂载
     * @param gaeactorhandleAgents
     * @return
     */
    @Override
    public ResponseResult setHandleAgents(GaeactorhandleAgents gaeactorhandleAgents) {
        String json = gson.toJson(gaeactorhandleAgents);
        ContainerPort connect = getPort(gaeactorhandleAgents.getRecordSig(), "gaeactor_hub_manager_http_port");
        if(connect==null){
            return null;
        }

        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/setHandleAgents";
        return getResponseResult(json, url,"POST");
    }


    /**
     * 想定倍速设置
     * @param simulationCtrl
     * @return
     */
    @Override
    public ResponseResult progressCtrl(SimulationCtrl simulationCtrl) {
        String json = gson.toJson(simulationCtrl);
        ContainerPort connect = getPort(simulationCtrl.getRecordSig(), "gaeactor_hub_manager_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/progressCtrl";
        return getResponseResult(json, url,"POST");
    }

    /**
     * 获取到想定倍速
     * @param recordSig
     * @return
     */
    @Override
    public ResponseResult getPrgCtrl(String recordSig) {
        ContainerPort connect = getPort(recordSig, "gaeactor_hub_manager_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/getPrgCtrl";
        return getResponseResult(null, url,"GET");
    }

    /**
     * 按运行记录定位动态 Hub，并返回可直接序列化的 JSON 对象。
     * 前端依赖其中的实时位置、速度与生命周期状态，不能返回 JSON 字符串。
     */
    @Override
    public ResponseResult agentRuntimeState(String recordSig) {
        ContainerPort connect = getPort(recordSig, "gaeactor_hub_http_port");
        if(connect == null){
            return ResponseResult.notFound("未找到运行记录对应的引擎 Hub");
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() + "/AgentRuntimeState";
        return getJsonResponseResult(null, url, "GET");
    }

    /**
     * 路径冲突检查
     * @param geoData
     * @return
     */
    @Override
    public ResponseResult checkRoutePath(GeoData geoData) {
        String json = gson.toJson(geoData);
        ContainerPort connect = getPort(geoData.getRecordSig(), "gaeactor_hub_manager_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/checkRoutePath";
        return getResponseResult(json, url,"GET");
    }


    /**
     * 通过agentsId查看感知域
     * @param sensingAgent
     * @return
     */
    @Override
    public ResponseResult agentQueryRunning(SensingAgent sensingAgent) {
        String json = gson.toJson(sensingAgent);
        ContainerPort connect = getPort(sensingAgent.getRecordSig(), "gaeactor_hub_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/AgentQueryRunning";
        return getResponseResult(json, url,"POST");
    }

    /**
     * 触发动作
     * @param poiCmdDto
     * @return
     */
    @Override
    public ResponseResult poiCmd(PoiCmdDto poiCmdDto) {
        String json = gson.toJson(poiCmdDto);
        String validationError = PoiCmdLaunchPayloadValidator.validate(json);
        if (validationError != null) {
            return ResponseResult.warn(validationError);
        }
        System.out.println(json);
        ContainerPort connect = getPort(poiCmdDto.getRecordSig(), "gaeactor_hub_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/PoiCmd";
        return getResponseResult(json, url,"POST");
    }

    /**
     * 获取到甘特图数据
     * @param eventsPageDto
     * @return
     */
    @Override
    public ResponseResult eventsPageQuery(EventsPageDto eventsPageDto) {
        String json = gson.toJson(eventsPageDto);
        ContainerPort connect = getPort(eventsPageDto.getRecordSig(), "gaeactor_hub_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/EventsPageQuery";
        return getResponseResult(json, url,"POST");
    }

    /**
     * 通过id查询航班信息
     * @param flightDto
     * @return
     */
    @Override
    public ResponseResult flightQuery(FlightDto flightDto) {
        String json = gson.toJson(flightDto);
        ContainerPort connect = getPort(flightDto.getRecordSig(), "gaeactor_hub_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/FlightQuery";
        return getResponseResult(json, url,"POST");
    }

    /**
     * 根据实例id查询编队信息
     * @param sensingAgent
     * @return
     */
    @Override
    public ResponseResult agentFormationsQuery(SensingAgent sensingAgent) {
        String json = gson.toJson(sensingAgent);
        ContainerPort connect = getPort(sensingAgent.getRecordSig(), "gaeactor_hub_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/AgentFormationsQuery";
        return getResponseResult(json, url,"POST");
    }


    /**
     * 查询指定的编队下的Agent信息
     * @param formationDto
     * @return
     */
    @Override
    public ResponseResult formationsAgentsQuery(GaeactorFormationDto formationDto) {
        String json = gson.toJson(formationDto);
        ContainerPort connect = getPort(formationDto.getRecordSig(), "gaeactor_hub_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/FormationsAgentsQuery";
        return getResponseResult(json, url,"POST");
    }

    /**
     * 网络层数据获取
     * @param recordSig
     * @return
     */
    @Override
    public ResponseResult getEdgeInfos(String recordSig) {

        ContainerPort connect = getPort(recordSig, "gaeactor_hub_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/getEdgeInfos";
        return getResponseResult(null, url,"GET");

    }

    /**
     * 选择实例发送实例id以及感知域id获取到时域与频域数据
     * @param agentTransDto
     * @return
     */
    @Override
    public ResponseResult agentInfoTrans(AgentTransDto agentTransDto) {
        String json = gson.toJson(agentTransDto);
        ContainerPort connect = getPort(agentTransDto.getRecordSig(), "gaeactor_hub_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/AgentInfoTrans";
        return getResponseResult(json, url,"POST");
    }


    /**
     * 设置感知域对应的某个目标
     * @param agentTransDto
     * @return
     */
    @Override
    public ResponseResult agentInfoTransTarget(AgentTransDto agentTransDto) {
        String json = gson.toJson(agentTransDto);
        ContainerPort connect = getPort(agentTransDto.getRecordSig(), "gaeactor_hub_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/AgentInfoTransTarget";
        return getResponseResult(json, url,"POST");
    }


    /**
     * 获取到载波脉冲频率图表或增益衰减的数据
     * @param agentSensingmediaInfoDto
     * @return
     */
    @Override
    public ResponseResult requestAgentSensingmediaInfo(AgentSensingmediaInfoDto agentSensingmediaInfoDto) {
        String json = gson.toJson(agentSensingmediaInfoDto);
        ContainerPort connect = getPort(agentSensingmediaInfoDto.getRecordSig(), "gaeactor_hub_http_port");
        if(connect==null){
            return null;
        }
        String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/requestAgentSensingmediaInfo";
        return getResponseResult(json, url,"POST");
    }


    /**
     * 加密发送指令
     * @param poiCmdDto
     * @return
     */
    @Override
    public ResponseResult PoiCmdRSA(PoiCmdDto poiCmdDto) {

        try {
            PublicKey poiRsaPubKey = RsaKeyUtil.loadPublicKey(pubKeyPath);
            String json = gson.toJson(poiCmdDto);
            String validationError = PoiCmdLaunchPayloadValidator.validate(json);
            if (validationError != null) {
                return ResponseResult.warn(validationError);
            }
            byte[] cipherData = RsaCrypto.encrypt(json.getBytes(StandardCharsets.UTF_8), poiRsaPubKey);
            String cipherBase64 = Base64.getEncoder().encodeToString(cipherData);

            PoiCmdRsa poiCmdRsa = new PoiCmdRsa(cipherBase64,priKeyPath,"");
            String poiCmdRsaJson = gson.toJson(poiCmdRsa);

            ContainerPort connect = getPort(poiCmdDto.getRecordSig(), "gaeactor_hub_http_port");
            if(connect==null){
                return null;
            }
            String url = "http://" + connect.getPrivateIP() + ":" + connect.getHostPort() +"/PoiCmdRSA";
            return getResponseResult(poiCmdRsaJson, url,"POST");
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }

    /**
     * 校验动作脚本
     * @param actionScript
     * @return
     */
    @Override
    public ResponseResult checkActionScript(ActionScript actionScript) {
        String json = gson.toJson(actionScript);
        String url = reviewUrl +"/checkActionScript";
        return getResponseResult(json, url,"POST");
    }

    /**
     * 校验ooda脚本
     * @param oodaScript
     * @return
     */
    @Override
    public ResponseResult checkOODAScript(OodaScript oodaScript) {
        String json = gson.toJson(oodaScript);
        String url = reviewUrl +"/checkOODAScript";
        return getResponseResult(json, url,"POST");
    }


}
