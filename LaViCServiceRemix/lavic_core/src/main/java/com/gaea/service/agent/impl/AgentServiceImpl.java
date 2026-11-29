package com.gaea.service.agent.impl;

import cn.hutool.json.JSONObject;
import com.fasterxml.jackson.core.JsonProcessingException;
import com.fasterxml.jackson.core.exc.StreamReadException;
import com.fasterxml.jackson.core.type.TypeReference;
import com.fasterxml.jackson.databind.DatabindException;
import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.fasterxml.jackson.databind.node.ArrayNode;
import com.fasterxml.jackson.databind.node.ObjectNode;
import com.gaea.agent.pojo.*;
import com.gaea.agent.pojo.AgentVo;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.agentpattern.pojo.PatternAgent;
import com.gaea.annotation.LogMethodOperation;
import com.gaea.aop.FieldChange;
import com.gaea.camp.pojo.Camp;
import com.gaea.check.pojo.AgentError;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.*;
import com.gaea.doe.gaeactor.AgentListDto;
import com.gaea.log.ModuleAction;
import com.gaea.log.Module;
import com.gaea.model.pojo.Model;
import com.gaea.model.pojo.ModelUrl;
import com.gaea.plugin.pojo.SmdComponent;
import com.gaea.service.agent.AgentInstanceService;
import com.gaea.service.agent.AgentService;
import com.gaea.service.agent.TenantAgentService;
import com.gaea.service.camp.CampService;
import com.gaea.service.model.ModelService;
import com.gaea.service.plugin.SmdComponentService;
import com.gaea.user.pojo.LoginUser;
import com.gaea.user.pojo.Tenant;
import com.gaea.user.pojo.TenantAgent;
import com.gaea.user.vo.VersionData;
import com.gaea.util.*;
import com.gaea.util.model.DownloadAndPak;
import com.gaea.util.model.MinioAssetUrlResolver;
import com.gaea.util.model.ModelMinioUtils;
import com.gaea.util.schema.SchemaUtil;
import com.mongodb.client.result.DeleteResult;
import com.mongodb.client.result.UpdateResult;
import com.networknt.schema.ValidationMessage;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.context.annotation.Lazy;
import org.springframework.data.domain.*;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.data.mongodb.core.query.Update;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Service;
import org.springframework.transaction.annotation.Transactional;
import org.springframework.web.multipart.MultipartFile;

import java.io.*;
import java.lang.reflect.Field;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.nio.file.StandardCopyOption;
import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;
import java.util.*;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.stream.Collectors;


/**
 * The type Agent service.
 *
 * @Author lrr
 * @Date 2023 /8/16 10:13
 */
@Service
public class AgentServiceImpl implements AgentService {
    private static final Logger log = LoggerFactory.getLogger(AgentServiceImpl.class);
    @Autowired
    private MongoTemplate mongoTemplate;

    @Autowired
    private CampService campService;

    @Autowired
    private SchemaUtil schemaUtil;

    @Autowired
    private CommonUtil commonUtil;

    @Autowired
    private TenantAgentService tenantAgentService;

    @Autowired
    private SmdComponentService smdComponentService;

    @Autowired
    private ModelService modelService;

    @Autowired
    private GitLabUtil gitLabUtil;

    @Autowired
    private GaeactorUtil gaeactorUtil;

    @Autowired
    private ExportUtil exportUtil;

    @Autowired
    private FieldChange fieldChange;

    @Autowired
    private VersionUtil versionUtil;

    @Autowired
    private DirectoryUtil directoryUtil;

    @Autowired
    private ModelMinioUtils minioUtils;

    @Autowired
    private MinioAssetUrlResolver assetUrlResolver;


    private AgentInstanceService agentInstanceService;

    @Autowired
    private DownloadAndPak downloadAndPak;


    private ObjectMapper mapper = new ObjectMapper();


    @Autowired
    public AgentServiceImpl(@Lazy AgentInstanceService agentInstanceService) {
        this.agentInstanceService = agentInstanceService;
    }

    /**
     * 获取当前登录的用户
     *
     * @param userId
     * @return
     */
    public LoginUser getCurrentUser(String userId) {
        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
        assert user != null;
        return user;
    }


    /**
     * 临时把所有数据分配给某个租户
     *
     * @param tenantId
     */
    @Override
    public void tempGetAllAgent(String tenantId) {
        List<Agent> all = mongoTemplate.findAll(Agent.class);
        for (Agent agent : all) {
            TenantAgent tenantAgent = new TenantAgent();
            tenantAgent.setAgentKey(agent.getAgentKey());
            tenantAgent.setTenantId(tenantId);
            tenantAgent.setAgentName(agent.getAgentName());
            tenantAgentService.saveTenantAgent(tenantAgent, false);
        }
    }

    /**
     * 获取已经删除的Agent
     *
     * @param userId 用户ID
     * @return
     */
    @Override
    public List<Agent> getDeleteAgent(String userId) {
        LoginUser loginUser = getCurrentUser(userId);
        String username = loginUser.getUsername();

        Query query = new Query(Criteria.where("isDelete").is(true).and("audit.createdBy").is(username));
        return mongoTemplate.find(query, Agent.class);
    }


    /**
     * 导入并新建Agent
     *
     * @param file
     * @param userId
     * @return
     */
    @Transactional(rollbackFor = Exception.class)
    @Override
    public List<Agent> inputAndCreateAgent(MultipartFile file, String userId) throws IOException {
        //获取用户信息
        LoginUser loginUser = getCurrentUser(userId);
        List<String> tenantIds = loginUser.getTenantId();

        String destPath = directoryUtil.agentDir;
        File destFile = new File(destPath, file.getOriginalFilename());
        // 将MultipartFile保存到指定目录
        file.transferTo(destFile);


        // 从指定目录读取文件内容
        List<Agent> agentList = mapper.readValue(destFile, new TypeReference<List<Agent>>() {
        });

        Camp builtInCamp = campService.getBuiltInCamp();

        //AgentKey映射
        Map<String, String> agentKeyMap = new HashMap<String, String>();

        //新的AgentList
        List<Agent> newAgentList = new ArrayList<Agent>();

        //如果Agent不重复直接添加
        for (Agent agent : agentList) {
            //修改AgentKey
            String newAgentKey = "AGENTKEY_" + SnowflakeIdGenerator.getInstance().nextId().toString();
            agentKeyMap.put(agent.getAgentKey(), newAgentKey);
            agent.setAgentKey(newAgentKey);
            newAgentList.add(agent);
        }
        for (Agent agent : newAgentList) {
            //此处后续如果list中不止一个则需要进行修改
            if (agent.getModelUrlSlim() != null) {
                Model model = mongoTemplate.findById(agent.getModelUrlSlim(), Model.class);
                if (agent.getModelUrlSymbols() != null && agent.getModelUrlSymbols().size() > 0 && model != null && model.getMapIconUrl() != null) {
                    ModelUrlSymbol modelUrlSymbol = agent.getModelUrlSymbols().get(0);
                    modelUrlSymbol.setSymbolName(model.getMapIconUrl().getUrl());
                }
            }

            //设置创建人
            Audit audit = new Audit();
            audit = AuditUtil.setCreateAudit(loginUser, audit);
            agent.setAudit(audit);

            agent.setAgentTag(0);


            //设置参与方
            agent.setAgentCamp(builtInCamp.getCampSig());
            agent.setAgentCampName(builtInCamp.getCampName());

            //设置自己实体的引用
            List<SubAgent> newSubAgents = new ArrayList<SubAgent>();
            List<SubAgent> subagents = agent.getSubagents();
            for (SubAgent subagent : subagents) {
                String subAgentKey = agentKeyMap.get(subagent.getAgentChild());
                if (subAgentKey != null) {
                    subagent.setAgentParent(agent.getAgentKey());
                    subagent.setAgentChild(subAgentKey);
                    newSubAgents.add(subagent);
                }
            }

            agent.setSubagents(newSubAgents);

            assetUrlResolver.normalizeAgent(agent);

            agent = saveWithAgentName(agent);

            saveTenantAgent(agent, tenantIds);
        }
        destFile.delete();
        return agentList;
    }

    @Override
    public Set<AgentJetdsCode> getJetdsCodeByCamp(String campKey) {
        Criteria criteria = Criteria.where("isDelete").is(false).and("agentCamp").in(campKey);
        Query query = new Query(criteria);
        List<Agent> agents = mongoTemplate.find(query, Agent.class);

        Set<AgentJetdsCode> result = new HashSet<>();
        for (Agent agent : agents) {
            List<AgentJetdsCode> agentJetdsCodes = agent.getAgentJetdsCodes();
            result.addAll(agentJetdsCodes);
        }

        return result;

    }

    /**
     * 根据AgentKey和scKey将感知组件中的感知范围集合、参数与OODA添加到指定Agent中
     *
     * @param agentKey
     * @param scKey
     * @return
     */
    @Override
    public ResponseResult saveScForAgent(String agentKey, String scKey, String userId) {
        //获取Agent
        Agent agent = mongoTemplate.findById(agentKey, Agent.class);
        //判断用户是否有修改指定Agent的权限
        boolean access = isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }

        //添加感知组件Key
        Set<String> smdComponentKey = agent.getSmdComponentKey();
        if (smdComponentKey == null) {
            smdComponentKey = new HashSet<>();
        }
        boolean flag = smdComponentKey.add(scKey);
        if (!flag) {
            return ResponseResult.warn("选中的感知组件已导入,请重新选择！");
        }


        //获取感知组件
        SmdComponent smdComponent = smdComponentService.getSmdComponentByAgentKey(scKey);

        //获取感知范围集合
        List<Fldmd> scFldmds = smdComponent.getFldmds();

        // 转换为Map<String, Fldmd>
//        Map<String, Fldmd> fldmdMap = scFldmds.stream()
//                .collect(Collectors.toMap(Fldmd::getFldmdkey, fldmd -> fldmd));


        //获取参数
        List<Variable> scvardefs = smdComponent.getVardefs();
        //转换为map
//        Map<String, Variable> varMap = scvardefs.stream()
//               .collect(Collectors.toMap(Variable::getVarSig, variable -> variable));

        //获取OODA
        List<OODA> scoodas = smdComponent.getOodas();
        //转换为map
//        Map<String, OODA> oodaMap = scoodas.stream()
//                .collect(Collectors.toMap(OODA::getScriptId, ooda -> ooda));


        //获取原感知范围集合
        List<Fldmd> fldmds = agent.getFldmds();
        if (fldmds == null) {
            fldmds = new ArrayList<>();
        }
        fldmds.addAll(scFldmds);

        //获取原参数
        List<Variable> variables = agent.getVardefs();
        if (variables == null) {
            variables = new ArrayList<>();
        }
        //设置varpool
        List<VarPool> varpool = agent.getVarpool();
        if (varpool == null) {
            varpool = new ArrayList<>();
        }

        for (Variable v : scvardefs) {
            VarPool pool = new VarPool(v.getVarSig(), v.getVarDefault());
            varpool.add(pool);
        }


        variables.addAll(scvardefs);

        //获取原OODA
        List<OODA> oodas = agent.getOodas();
        if (oodas == null) {
            oodas = new ArrayList<>();
        }
        oodas.addAll(scoodas);


        //将新的数据复制给Agent
        agent.setFldmds(fldmds)
                .setVardefs(variables)
                .setVarpool(varpool)
                .setOodas(oodas);


        agent = updateAgent(agent, userId);
        if (agent != null) {
            return ResponseResult.success(agent);
        } else {
            return ResponseResult.none("添加失败");
        }
    }


    @Override
    public void saveOrderAgent() {
        //获取所有的Agent
        List<Agent> all = mongoTemplate.findAll(Agent.class);
        for (Agent agent : all) {
            mongoTemplate.save(agent);
        }

        //获取所有的运行样式
        List<AgentRunningPattern> allRunning = mongoTemplate.findAll(AgentRunningPattern.class);

        for (AgentRunningPattern agentRunningPattern : allRunning) {
            List<PatternAgent> patternAgents = agentRunningPattern.getPatternAgents();

            for (PatternAgent patternAgent : patternAgents) {
                for (Agent agent : all) {
                    if (patternAgent.getAgentKey() == agent.getAgentKey()) {
                        patternAgent.setOrder(agent.getOrder());
                    }
                }
            }
            mongoTemplate.save(agentRunningPattern);
        }
    }

    /**
     * 修改Agent下的三维模型
     * @param agentKey
     * @param modelKey
     * @param userId
     * @return
     */
    @Override
    public Agent updateAgentModel(String agentKey, String modelKey, String userId) {
        Agent agent = mongoTemplate.findById(agentKey, Agent.class);
        List<ModelUrlSymbol> modelUrlSymbols = agent.getModelUrlSymbols();
        modelUrlSymbols.clear();
        Model model = modelService.getById(modelKey);
        assetUrlResolver.normalizeModel(model);

        agent.setModelUrlSlim(modelKey);

        ModelUrlSymbol modelUrlSymbol = new ModelUrlSymbol();
        modelUrlSymbol.setSymbolName(model.getMapIconUrl().getUrl());
        modelUrlSymbol.setThumbnail(model.getThumbnail().getUrl());
        modelUrlSymbols.add(modelUrlSymbol);

        agent.setModelUrlSymbols(modelUrlSymbols);

        return mongoTemplate.save(agent);
    }

    @Override
    public boolean isAccess(Agent agent, String userId) {
        if(agent.getAgentTag()==1){
            return true;
        }
        String createdById = agent.getAudit().getCreatedById();
        return userId.equals(createdById);
    }


    /**
     * 判断agentName是否重复
     * @param userId
     * @param agentName
     * @return
     */
    @Override
    public boolean isNameExist(String userId, String agentName, String agentKey) {
        LoginUser loginUser = getCurrentUser(userId);

        List<String> tenantIds = loginUser.getTenantId();
        List<TenantAgent> tenantAgents = tenantAgentService.getTenantAgentByTenantId(tenantIds);

        List<String> agentKeys = tenantAgents.stream()
                .map(TenantAgent::getAgentKey)
                .collect(Collectors.toList());
        agentKeys.remove(agentKey);

        Query query = new Query(Criteria.where("agentName").is(agentName).and("agentKey").in(agentKeys));

        return !mongoTemplate.exists(query, Agent.class);
    }


    /**
     * 查询所有的AgentName
     * @return
     */
    @Override
    public Map<String, List<TenantAgent>> getAllAgentName() {
        return tenantAgentService.getAllTenantAgent();

    }

    @Override
    public AgentVo getAgentDescById(String id) {
        Agent agent = mongoTemplate.findById(id, Agent.class);
        if (agent == null) {
            return null;
        }
        List<RelatedSimulation> relatedSimulation = agent.getRelatedSimulation();
        if (relatedSimulation != null) {
            for (int i = 0; i < relatedSimulation.size(); i++) {
                RelatedSimulation simulation = relatedSimulation.get(i);
                simulation = mongoTemplate.findById(simulation.getSimulationSig(), RelatedSimulation.class);
                relatedSimulation.set(i, simulation);
            }
        }

        // 创建AgentVo对象并复制属性(需要复制的属性
        AgentVo agentVo = new AgentVo();
        BeanUtils.copyProperties(agent, agentVo);
        return agentVo;
    }

    @Override
    public void tempdeleteTenantAgent() {
        List<TenantAgent> tenantAgents = mongoTemplate.findAll(TenantAgent.class);
        for (TenantAgent tenantAgent : tenantAgents) {
            Agent agent = getAgent(tenantAgent.getAgentKey());
            if (agent == null) {
                mongoTemplate.remove(tenantAgent);
            }
        }
    }


    /**
     * 判断Agent是否重复
     *
     * @param file
     * @param userId
     * @return
     * @throws IOException
     */
    @Override
    @LogMethodOperation(action = ModuleAction.IMPORT, module = Module.AGENT)
    public ResponseResult isAgentExist(MultipartFile file, String userId) {
        try {
            String zipName = file.getOriginalFilename();


            Path repoPath = Paths.get(directoryUtil.agentDir);
            Path sourceFilePath = repoPath.resolve(zipName);
            Path destDirectoryPath = repoPath.resolve(zipName.substring(0, zipName.lastIndexOf(".")));

            // 删除本地的文件
            if (sourceFilePath.toFile().exists()) {
                sourceFilePath.toFile().delete();
                exportUtil.deleteFolder(destDirectoryPath.toFile());
            }

            // 使用try-with-resources自动关闭输入流
            try (InputStream inputStream = file.getInputStream()) {
                Files.copy(inputStream, sourceFilePath, StandardCopyOption.REPLACE_EXISTING);
                ZipUtil.unzipWithDirectories(sourceFilePath.toString(), destDirectoryPath.toString());
            } catch (IOException e) {
                // 记录日志
                e.printStackTrace();
                return ResponseResult.error("解压zip文件失败：" + e.getMessage());
            }

            //获取Agent的json文件路径
            Path agentJsonPath = destDirectoryPath.resolve("agent.json");
            List<Agent> agentList = mapper.readValue(agentJsonPath.toFile(), new TypeReference<List<Agent>>() {
            });
        } catch (Exception e) {
            e.printStackTrace();
            String errorMessage = "导入文件格式错误,请检查文件是否完整！";
            if (e.getMessage() != null) {
                // 提取字段路径
                String fieldPath = extractFieldPath(e.getMessage());
                // 提取错误值
                String errorValue = extractErrorValue(e.getMessage());
                // 提取期望类型
                String expectedType = extractExpectedType(e.getMessage());
                // 提取字段名
                String fieldName = extractFieldName(fieldPath);

                if (e.getMessage().contains("Cannot deserialize")) {
                    e.printStackTrace();
                    errorMessage = String.format("导入失败：字段 %s 的值 \"%s\" 的数据类型不匹配，应该是%s类型。",
                            fieldName, errorValue, expectedType);
                } else if (e.getMessage().contains("Unexpected character")) {
                    errorMessage = String.format("导入失败：请确保是有效的JSON格式。");
                } else if (e.getMessage().contains("Required property")) {
                    errorMessage = String.format("导入失败：缺少必要的字段 %s。", fieldName);
                }
            }
            return ResponseResult.error(errorMessage);
        }

        return inputAgent(file, userId);
    }

    /**
     * 从字段路径中提取字段名
     *
     * @param fieldPath 字段路径
     * @return 字段名
     */
    private String extractFieldName(String fieldPath) {
        if (fieldPath.contains("[\"")) {
            int start = fieldPath.lastIndexOf("[\"") + 2;
            int end = fieldPath.lastIndexOf("\"]");
            if (end != -1) {
                return fieldPath.substring(start, end);
            }
        }
        return fieldPath;
    }

    /**
     * 从错误信息中提取字段路径
     *
     * @param errorMessage 错误信息
     * @return 字段路径
     */
    private String extractFieldPath(String errorMessage) {
        if (errorMessage.contains("through reference chain:")) {
            int start = errorMessage.indexOf("through reference chain:") + "through reference chain:".length();
            int end = errorMessage.indexOf(")", start);
            if (end == -1) {
                end = errorMessage.length();
            }
            return errorMessage.substring(start, end).trim();
        }
        return "";
    }

    /**
     * 从错误信息中提取错误值
     *
     * @param errorMessage 错误信息
     * @return 错误值
     */
    private String extractErrorValue(String errorMessage) {
        if (errorMessage.contains("from String \"")) {
            int start = errorMessage.indexOf("from String \"") + "from String \"".length();
            int end = errorMessage.indexOf("\"", start);
            if (end != -1) {
                return errorMessage.substring(start, end);
            }
        }
        return "";
    }

    /**
     * 从错误信息中提取期望的数据类型
     *
     * @param errorMessage 错误信息
     * @return 期望的数据类型
     */
    private String extractExpectedType(String errorMessage) {
        if (errorMessage.contains("of type `")) {
            int start = errorMessage.indexOf("of type `") + "of type `".length();
            int end = errorMessage.indexOf("`", start);
            if (end != -1) {
                String type = errorMessage.substring(start, end);
                // 去掉java.lang.前缀
                if (type.startsWith("java.lang.")) {
                    return type.substring("java.lang.".length());
                }
                return type;
            }
        }
        return "未知类型";
    }


    /**
     * 导入Agent
     *
     * @param file
     * @return
     */
    @Override
    @Transactional(rollbackFor = Exception.class)
    @LogMethodOperation(action = ModuleAction.IMPORT, module = Module.AGENT)
    public ResponseResult inputAgent(MultipartFile file, String userId) {
        //获取用户信息
        LoginUser loginUser = getCurrentUser(userId);
        List<String> tenantIds = loginUser.getTenantId();

        String zipName = file.getOriginalFilename();


        Path repoPath = Paths.get(directoryUtil.agentDir);
        Path sourceFilePath = repoPath.resolve(zipName);
        Path destDirectoryPath = repoPath.resolve(zipName.substring(0, zipName.lastIndexOf(".")));
        try {
//            // 删除本地的文件
//            if (sourceFilePath.toFile().exists()) {
//                sourceFilePath.toFile().delete();
//                exportUtil.deleteFolder(destDirectoryPath.toFile());
//            }
//
//            // 使用try-with-resources自动关闭输入流
//            try (InputStream inputStream = file.getInputStream()) {
//                Files.copy(inputStream, sourceFilePath, StandardCopyOption.REPLACE_EXISTING);
//                ZipUtil.unzipWithDirectories(sourceFilePath.toString(), destDirectoryPath.toString());
//            } catch (IOException e) {
//                // 记录日志
//                e.printStackTrace();
//                return ResponseResult.error("解压zip文件失败：" + e.getMessage());
//            }

            // 获取文件夹中的所有子文件夹
            boolean hasSubfolders = Files.list(destDirectoryPath)
                    .anyMatch(Files::isDirectory);


            //获取Agent的json文件路径
            Path agentJsonPath = destDirectoryPath.resolve("agent.json");
            List<Agent> agentList = mapper.readValue(agentJsonPath.toFile(), new TypeReference<List<Agent>>() {
            });

            String jsonContent = new String(Files.readAllBytes(agentJsonPath), java.nio.charset.StandardCharsets.UTF_8);
            fieldChange.saveJsonFieldChange(jsonContent, agentList);

            Camp builtInCamp = campService.getBuiltInCamp();

            //如果Agent不重复直接添加
            for (Agent agent : agentList) {
                Model model = agent.getModel();

                if (hasSubfolders && model != null) {
                    List<ModelUrl> urlsToUpdate = Arrays.asList(
                            model.getDimModelUrls(),
                            Collections.singletonList(model.getIcon()),
                            Collections.singletonList(model.getMapIconUrl()),
                            Collections.singletonList(model.getPakUrl()),
                            Collections.singletonList(model.getThumbnail())
                    ).stream().flatMap(Collection::stream).filter(Objects::nonNull).collect(Collectors.toList());

                    urlsToUpdate.forEach(url -> {
                        Optional.ofNullable(url).ifPresent(u -> {
                            try {
                                File sourceFile = new File(destDirectoryPath.toString() + "/" + u.getUrl());
                                String uploadUrl = minioUtils.uploadFile(sourceFile, u.getOssSig());
                                u.setUrl(uploadUrl);
                            } catch (Exception e) {
                                e.printStackTrace();
                            }
                        });
                    });
                    agent.setModel(model);
                }

                // Imported JSON can still contain absolute URLs from the
                // source deployment outside the structured ModelUrl fields.
                assetUrlResolver.normalizeAgent(agent);


                agent.setAgentKey("AGENTKEY_" + SnowflakeIdGenerator.getInstance().nextId().toString());

                Audit audit = new Audit();
                audit = AuditUtil.setCreateAudit(loginUser, audit);
                agent.setAudit(audit);

                agent.setAgentCamp(builtInCamp.getCampSig());
                agent.setAgentCampName(builtInCamp.getCampName());
                agent = saveWithAgentName(agent);

                saveTenantAgent(agent, tenantIds);
            }
            return ResponseResult.success(agentList);

        } catch (StreamReadException e) {
            throw new RuntimeException(e);
        } catch (DatabindException e) {
            throw new RuntimeException(e);
        } catch (IOException e) {
            throw new RuntimeException(e);
        } finally {
            // 删除本地的文件
            sourceFilePath.toFile().delete();
            exportUtil.deleteFolder(destDirectoryPath.toFile());
        }
    }


    private Agent saveWithAgentName(Agent agent) {
        String agentName = agent.getAgentName();
        String agentNameI18n = agent.getAgentNameI18n();
        //根据想定名称查询当前想定下所有副本编号
        Query query = new Query(Criteria.where("agentName").regex("^" + agentName).and("agentTag").ne(1));
        query.fields().include("agentName");
        List<Agent> agents = mongoTemplate.find(query, Agent.class);
        List<String> agentNames = agents.stream()
                .map(Agent::getAgentName)
                .collect(Collectors.toList());

        String newAgentName = FileNameConflictResolver.generateUniqueFileName(agentName, agentNames);
        String newAgentNameI18n = FileNameConflictResolver.generateUniqueFileName(agentNameI18n, agentNames);
        agent.setAgentName(newAgentName);
        agent.setAgentNameI18n(newAgentNameI18n);
        return mongoTemplate.save(agent);
    }


    /**
     * 保存想定到租户的对应关系下
     *
     * @param agent
     * @param tenantIds
     */
    private void saveTenantAgent(Agent agent, List<String> tenantIds) {
        for (String tenantId : tenantIds) {
            log.debug("新增导入的Agent到租户中");
            TenantAgent tenantAgent = new TenantAgent();
            tenantAgent.setAgentKey(agent.getAgentKey());
            tenantAgent.setTenantId(tenantId);
            tenantAgent.setAgentName(agent.getAgentName());
            tenantAgentService.saveTenantAgent(tenantAgent, false);
        }
    }

    /**
     * 导出Agent
     *
     * @param agentKeys
     * @return
     */
    @Override
    public ResponseEntity exportAgent(List<String> agentKeys) {
        List<Agent> agentList = new ArrayList<>();


        //将AgentList转换为json文件
        DateTimeFormatter formatter = DateTimeFormatter.ofPattern("yyyy年MM月dd日HH时mm分ss秒", Locale.CHINA);
        String date = LocalDateTime.now().format(formatter);

        //根据想定获取实例和运行样式
        VersionData version = versionUtil.getVersion();
        String zipName = "Agent合集" + "-" + version.getVersionNo() + "-" + date;

        Path agentsPath = Paths.get(directoryUtil.agentDir).resolve(zipName);
        if (!agentsPath.toFile().exists()) {
            agentsPath.toFile().mkdirs();
        }
        try {

            for (String agentKey : agentKeys) {
                Agent agent = mongoTemplate.findById(agentKey, Agent.class);
                if (agent == null) {
                    continue;
                }
                Model model = agent.getModel();
                if (model != null) {
                    String modelName = model.getModelName();
                    String newModelName = modelName.replace(":", "");
                    Path modelPath = agentsPath.resolve(newModelName);

                    // 修改各种路径
                    List<ModelUrl> urlsToUpdate = Arrays.asList(
                            model.getDimModelUrls(),
                            Collections.singletonList(model.getIcon()),
                            Collections.singletonList(model.getMapIconUrl()),
                            Collections.singletonList(model.getPakUrl()),
                            Collections.singletonList(model.getThumbnail())
                    ).stream().flatMap(Collection::stream).filter(Objects::nonNull).collect(Collectors.toList());


                    urlsToUpdate.forEach(url -> {
                        Optional.ofNullable(url).ifPresent(u -> {
                            try {
                                if (u.getUrl() != null) {
                                    downloadAndPak.Download(
                                            modelPath.toString(),
                                            u.getOssSig(),
                                            assetUrlResolver.resolveUrl(u.getUrl())
                                    );
                                    u.setUrl(modelName + "/" + u.getOssSig());
                                } else {
                                    u.setUrl(null);
                                }

                            } catch (IOException e) {
                                e.printStackTrace();
                            }
                        });
                    });
                }
                agentList.add(agent);
            }
            exportUtil.convertAgentListToFile(agentsPath.toString(), agentList, "agent");

            downloadAndPak.zipFile(agentsPath.toString());


            //导出压缩包
            ResponseEntity responseEntity = downloadAndPak.exportZip(agentsPath.toString(), zipName);

            return responseEntity;
        } catch (Exception e) {
            e.printStackTrace();
            return ResponseEntity.notFound().build();
        } finally {
            File file = new File(agentsPath.toString());
            exportUtil.deleteFolder(file);
            File zipfile = new File(agentsPath.toString() + ".zip");
            zipfile.delete();
        }
    }

    /**
     * 新增Agent
     * 1、Agent中所有的Keyword必须唯一,所有需要先判断关键字是否重复，如果有重复的关键字存在则不能添加
     * 2、获取用户信息，储存Agent的创建人与创建时间等信息
     * 3、使用schema校验Agent数据结构是否符合
     * 4、为感知域下的fldid赋值为场域Id
     * 5、设置参数关键字与关键字Id一致，设置varpool中与参数关键字一致
     * 6、判断gitlab配置是否开启，同时判断是否需要为当前Agent创建gitlab仓库
     * 如果都符合则需要进行创建Agent的gitlab仓库
     * 7、获取当前Agent创建的用户所属的租户
     * 8、将Agent以及对应的租户信息进行绑定储存在数据库的映射表中（为了保证每次查询到的Agent列表都是当前用户所属的租户下）
     * 9、将Agent的gitlab仓库放在指定的租户下（为了保证同租户下的所有用户可以查看并拉取需要的Agent到本地进行使用）
     * 10、最后，将Agent数据保存在本地数据库
     *
     * @param agent
     * @return
     */
    @Transactional(rollbackFor = Exception.class)
    @Override
    public String saveAgent(Agent agent, boolean isGitLab, String userId) {
        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = duplicateKwd(agent);
        if (duplicate == null) {
            return "关键字重复";
        }


        LoginUser loginUser = getCurrentUser(userId);

        //获取用户名
        String username = loginUser.getUsername();

        Audit audit = new Audit();
        audit = AuditUtil.setCreateAudit(loginUser, audit);
        agent.setAudit(audit);


        String agentKey = agent.getAgentKey();


        //校验Agent
        AgentError error = getCheckResult(agent);
        if (error != null) {
            return "校验未通过";
        }


        //感知域绑定场域id
        List<Fldmd> fldmds = agent.getFldmds();
        if (fldmds != null && !fldmds.isEmpty()) {
            //感知域绑定场域id
            for (Fldmd fldmd : fldmds) {
                List<Smd> smds = fldmd.getSmds();
                String fldmdkey = fldmd.getFldmdkey();
                if (smds != null) {
                    for (Smd smd : smds) {
                        smd.setFldid(fldmdkey);
                    }
                    fldmd.setSmds(smds);
                }
            }
        }

        //varpool赋值
        List<Variable> vardefs = agent.getVardefs();
        if (vardefs != null && !vardefs.isEmpty()) {
            ArrayList varpool = new ArrayList();
            for (Variable vardef : vardefs) {
                VarPool pool = new VarPool(vardef.getVarSig(), vardef.getVarDefault());
                varpool.add(pool);
            }
            agent.setVarpool(varpool);
        }

        agent.setFldmds(fldmds);

        //设置仓库用户组
        List<String> tenantId = loginUser.getTenantId();
        String token = loginUser.getGitLabToken();

        //如果gitLab可用，执行下述代码
        String projectId = "";
        boolean gitEnable = isGitLab && commonUtil.gitLabEnable;
        if (isGitLab && commonUtil.gitLabEnable) {
            String gitLabUserId = loginUser.getGitLabUserId();
            if (gitLabUserId == null) {
                return "当前登录的用户没有gitlab账号，不能创建gitlab仓库，如需创建，请联系管理员处理！";
            }
            String gitLabToken = loginUser.getGitLabToken();
            //创建仓库
            JSONObject project = gitLabUtil.createProject(agentKey, agentKey, gitLabToken, loginUser.getUsername());
            projectId = project.getStr("id");
            String projectUrl = gitLabUtil.getGitLabUrl() + username + "/" + agentKey + ".git";
            //获取本地仓库地址
            String localRepo = gitLabUtil.getLocalRepo() + agentKey;

            File file = new File(localRepo);
            if (!file.exists()) {
                file.mkdirs();
            }
            gitLabUtil.cloneFile(localRepo, projectUrl, username, token);
        }

        //将项目设置在创建项目的用户组下
        for (String id : tenantId) {
            Tenant tenant = mongoTemplate.findById(id, Tenant.class);
            TenantAgent tenantAgent = new TenantAgent(tenant.getTenantId(), agentKey, agent.getAgentName(), username);
            tenantAgentService.saveTenantAgent(tenantAgent, gitEnable);
            if (isGitLab && commonUtil.gitLabEnable) {
                gitLabUtil.addProjectToGroup(projectId, tenant.getGitLabGroupId());
            }
        }
        agent = mongoTemplate.save(agent);
        return agent.getAgentKey();
    }

    /**
     * 复制Agent
     * 1、定义出不需要复制的字段，例如：agentKey
     * 2、设置投影，查询的时候不查询列表中列出来的字段
     * 3、获取需要复制的agent的其他的副本，如果已经有副本，则需要在之前的副本标识符之后继续添加，例如：agentKey-副本（1）
     * 4、设置副本Agent的agentName
     * 5、修改agent的创建人和创建时间为发起复制的用户
     * 6、由于复制会修改所有的Key字段，所以需要为感知与重新绑定场域id
     * 需要重新设置参数关键字与参数key为新的值
     * 需要重新为子实体绑定当前的Agent,即修改AgentKey
     * 7、判断gitlab配置是否开启，同时判断是否需要为当前Agent创建gitlab仓库
     * 如果都符合则需要进行创建Agent的gitlab仓库
     * 8、获取当前Agent创建的用户所属的租户
     * 9、将Agent以及对应的租户信息进行绑定储存在数据库的映射表中（为了保证每次查询到的Agent列表都是当前用户所属的租户下）
     * 10、将Agent的gitlab仓库放在指定的租户下（为了保证同租户下的所有用户可以查看并拉取需要的Agent到本地进行使用）
     * 11、最后，将Agent数据保存在本地数据库
     *
     * @param agentKey
     * @return
     */
    @Transactional(rollbackFor = Exception.class)
    @Override
    public Agent copyAgent(String agentKey, String userId, boolean isGitLab) {
        Query query = new Query(Criteria.where("_id").is(agentKey));

        // 定义要忽略的属性列表，包括嵌套属性
        String[] ignoreProperties = {
                "agentKey",
                "audit",
                "agentTag"
//                "axns.scriptId",
//                "bts.btKey",
//                "bts.btnds.btndkey",
//                "bts.btnds.btndAxns.btndAxnKey",
//                "cognitiveConfig.plugins.pluginKey",
//                "commStackConfig.commStacks.commStackKey",
//                "commStackConfig.commStacks.comStackLayers.layerSignature",
//                "doctrines.doctSignature",
//                "fences.fenceKey",
//                "fldmds.fldmdkey",
//                "oodas.scriptId",
//                "pois.poiKey",
//                "subagents.asmKey",
//                "subagents.agentParent",
////                "subagents.childVolumeOffsets.offsetKey",
//                "tsmarks.tsmarkKey",
//                "waypoints.wpsKey",
//                "evalIndexes.evalIndexSig",
        };

        // 设置投影，排除上述定义的字段
        for (String ignoreProperty : ignoreProperties) {
            query.fields().exclude(ignoreProperty);
        }

        Agent agent = mongoTemplate.findOne(query, Agent.class);

        List<String> ignorePropertiesList = Arrays.asList(ignoreProperties);

        //获取用户信息
        LoginUser loginUser = getCurrentUser(userId);

        //获取用户名
        String username = loginUser.getUsername();


        Audit audit = new Audit();
        audit = AuditUtil.setCreateAudit(loginUser, audit);
        agent.setAudit(audit);


        //设置场域、感知域
//        List<Fldmd> fldmds = agent.getFldmds();
//        if (fldmds != null && !fldmds.isEmpty()) {
//            //感知域绑定场域id
//            for (Fldmd fldmd : fldmds) {
//                List<Smd> smds = fldmd.getSmds();
//                String fldmdkey = fldmd.getFldmdkey();
//                if (smds != null) {
//                    for (Smd smd : smds) {
//                        smd.setFldid(fldmdkey);
//                    }
//                    fldmd.setSmds(smds);
//                }
//            }
//        }
//        agent.setFldmds(fldmds);
//
//        //设置参数
//        List<Variable> vardefs = agent.getVardefs();
//        List<Variable> newVardefs = new ArrayList<Variable>();
//        if (vardefs != null && !vardefs.isEmpty()) {
//            ArrayList varpool = new ArrayList();
//            for (Variable vardef : vardefs) {
//                if (!vardef.getVarSig().equals(vardef.varKeyword)) {
//                    vardef.setVarSig(vardef.varKeyword);
//                }
//                newVardefs.add(vardef);
//                VarPool pool = new VarPool(vardef.getVarSig(), vardef.getVarDefault());
//                varpool.add(pool);
//            }
//            agent.setVardefs(newVardefs);
//            agent.setVarpool(varpool);
//        }

        //设置subAgent
        List<SubAgent> subAgents = agent.getSubagents();
        List<SubAgent> newSubAgents = new ArrayList<>();
        if (subAgents != null && !subAgents.isEmpty()) {
            for (SubAgent subAgent : subAgents) {
                subAgent.setAgentParent(agent.getAgentKey());
                newSubAgents.add(subAgent);
            }
            agent.setSubagents(newSubAgents);
        }

        //设置仓库用户组
        List<String> tenantId = loginUser.getTenantId();
        String token = loginUser.getGitLabToken();

        //如果gitLab可用，执行下述代码
        String projectId = "";
        boolean gitEnable = isGitLab && commonUtil.gitLabEnable;
        if (isGitLab && commonUtil.gitLabEnable) {
            String gitLabToken = loginUser.getGitLabToken();
            //创建仓库
            JSONObject project = gitLabUtil.createProject(agentKey, agentKey, gitLabToken, loginUser.getUsername());
            projectId = project.getStr("id");
            String projectUrl = gitLabUtil.getGitLabUrl() + username + "/" + agentKey + ".git";
            //获取本地仓库地址
            String localRepo = gitLabUtil.getLocalRepo() + agentKey;

            File file = new File(localRepo);
            if (!file.exists()) {
                file.mkdirs();
            }
            gitLabUtil.cloneFile(localRepo, projectUrl, username, token);
        }

        //将项目设置在创建项目的用户组下
        for (String id : tenantId) {
            Tenant tenant = mongoTemplate.findById(id, Tenant.class);
            TenantAgent tenantAgent = new TenantAgent(tenant.getTenantId(), agent.getAgentKey(), agent.getAgentName(), username);
            tenantAgentService.saveTenantAgent(tenantAgent, gitEnable);
            if (isGitLab && commonUtil.gitLabEnable) {
                gitLabUtil.addProjectToGroup(projectId, tenant.getGitLabGroupId());
            }
        }

        Agent agent1 = saveWithAgentName(agent);

        agent = mongoTemplate.findById(agentKey, Agent.class);
        agent.setUseCount(agent.getUseCount() + 1);
        mongoTemplate.save(agent);

        return agent1;
    }

    /**
     * 查询所有Agent
     *
     * @return
     */
    @Override
    public Page<Agent> getAllAgent(String campSig,
                                   String agentKwd,
                                   String pageNum,
                                   String pageSize,
                                   String userId,
                                   String findUserId,
                                   Integer agentTag,
                                   String businessType) {
        LoginUser loginUser = getCurrentUser(userId);

        List<String> tenantIds = loginUser.getTenantId();
        List<TenantAgent> tenantAgents = tenantAgentService.getTenantAgentByTenantId(tenantIds);

        List<String> agentKeys = tenantAgents.stream()
                .map(TenantAgent::getAgentKey)
                .collect(Collectors.toList());

        List<String> campSigs = new ArrayList<>();
        campSigs.add(campSig);

        Criteria criteria = Criteria.where("isDelete").is(false).and("agentTag").is(agentTag);
        if (campSig != null && !campSig.equals("")) {
            criteria.and("agentCamp").in(campSig);
        }
        if (agentKwd != null && !agentKwd.equals("")) {
            criteria.and("agentName").regex(".*" + agentKwd + ".*");
        }
        if (findUserId != null && !findUserId.equals("")) {
            criteria.and("audit.createdById").is(findUserId);
        }

        if (businessType != null && !businessType.equals("")) {
            criteria.and("businessType").is(businessType);
        }



        criteria.and("agentKey").in(agentKeys);
        Query query = new Query(criteria);
        long total = mongoTemplate.count(query, Agent.class);


        query.with(Sort.by(Sort.Direction.ASC, "audit.createdOn", "_id"));
        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
        query.with(pageable);

        List<Agent> agents = mongoTemplate.find(query, Agent.class);


        return new PageImpl<>(agents, pageable, total);
    }


    /**
     * Gets fields with keyword.
     *
     * @param obj the obj
     * @return the fields with keyword
     */
    public static Map<String, Object> getFieldsWithKeyword(Object obj) {
        Map<String, Object> map = new HashMap<>();
        Class<?> clazz = obj.getClass();
        Field[] fields = clazz.getFields();

        try {
            for (Field field : fields) {
                Object value = field.get(obj);

                if (field.getName().toLowerCase().contains("keyword") || field.getName().toLowerCase().contains("kwd")) {
                    map.put(field.getName(), value);
                }

                // 如果字段是一个对象，则递归调用获取其字段
                if (value != null && !field.getType().isPrimitive() && !field.getType().equals(String.class)) {
                    if (field.getType().equals(List.class)) {
                        // 处理列表类型的字段
                        List<?> list = (List<?>) value;
                        for (int i = 0; i < list.size(); i++) {
                            Object listItem = list.get(i);
                            Map<String, Object> nestedMap = getFieldsWithKeyword(listItem);
                            if (!nestedMap.isEmpty()) {
                                // 构建嵌套字段名并将结果放入主 Map
                                for (Map.Entry<String, Object> entry : nestedMap.entrySet()) {
                                    map.put(field.getName() + "[" + i + "]." + entry.getKey(), entry.getValue());
                                }
                            }
                        }
                    } else {
                        // 递归处理非列表类型的字段
                        Map<String, Object> nestedMap = getFieldsWithKeyword(value);
                        if (!nestedMap.isEmpty()) {
                            map.putAll(nestedMap.entrySet().stream()
                                    .collect(Collectors.toMap(entry -> field.getName() + "." + entry.getKey(), Map.Entry::getValue)));
                        }
                    }
                }
            }
        } catch (IllegalAccessException e) {
            e.printStackTrace();
        }

        return map;
    }


    /**
     * 添加Agent
     *
     * @param agent
     * @return
     */
    @Transactional(rollbackFor = Exception.class)
    @Override
    public Agent updateAgent(Agent agent, String userId) {
        //获取用户信息
        LoginUser loginUser = getCurrentUser(userId);

        Audit audit = agent.getAudit();
        if (audit == null) {
            audit = new Audit();
        }

        audit = AuditUtil.setUpdateAudit(loginUser, audit);
        agent.setAudit(audit);


        //校验一下插件默认设置是否为json格式
        boolean flag = true;
        List<MissionableDynamic> missionableDynamics = agent.getMissionableDynamics();
        for (MissionableDynamic missionableDynamic : missionableDynamics) {
            DynSetting dynSettings = missionableDynamic.getDynSettings();
            String pluginDefaultSettings = dynSettings.getPluginDefaultSettings();
            flag = schemaUtil.isValidJson(pluginDefaultSettings);
            if (!flag) {
                return null;
            }
        }

        List<FreelanceableDynamic> freelanceableDynamics = agent.getFreelanceableDynamics();
        for (FreelanceableDynamic freelanceableDynamic : freelanceableDynamics) {
            DynSetting dynSettings = freelanceableDynamic.getDynSettings();
            String pluginDefaultSettings = dynSettings.getPluginDefaultSettings();
            flag = schemaUtil.isValidJson(pluginDefaultSettings);
            if (!flag) {
                return null;
            }
        }

        List<NavigatableDynamic> navigatableDynamics = agent.getNavigatableDynamics();
        for (NavigatableDynamic navigatableDynamic : navigatableDynamics) {
            DynSetting dynSettings = navigatableDynamic.getDynSettings();
            String pluginDefaultSettings = dynSettings.getPluginDefaultSettings();
            flag = schemaUtil.isValidJson(pluginDefaultSettings);
            if (!flag) {
                return null;
            }
        }

        agentInstanceService.updateAgentInstance(agent, userId);

        agent = mongoTemplate.save(agent);

        return agent;
    }

    /**
     * 根据Agentid查询Agent
     * *
     *
     * @param agentKey
     * @return
     */
    @Override
    public Agent getAgent(String agentKey) {
        return mongoTemplate.findById(agentKey, Agent.class);
    }


    /**
     * 校验AgentData
     *
     * @param agentKeys
     * @return
     */
    @Override
    public AgentError checkAgent(List<String> agentKeys) {
        Query query = new Query(Criteria.where("agentKey").in(agentKeys));
        List<Agent> agents = mongoTemplate.find(query, Agent.class);
        Set<ValidationMessage> validate = schemaUtil.validateAgent(agents);
        AgentError error = new AgentError(agents, validate);
        return error;
    }

    /**
     * 修正AgentData
     *
     * @param agentError
     * @return
     */
    @Override
    public Agent fixAgent(AgentError agentError) {
        ObjectMapper mapper = new ObjectMapper();
        String agentKey = agentError.getAgentKey();
        Agent agent = getAgent(agentKey);

        JsonNode jsonNode = mapper.valueToTree(agent);

        Set<ValidationMessage> errors = agentError.getErrors();

        for (ValidationMessage error : errors) {
            String sourceJsonPath = error.getPath();
            sourceJsonPath = sourceJsonPath.replaceAll("\\s+", "");
            String jsonPath = sourceJsonPath;
            String[] split = jsonPath.split("/");

            jsonPath = "";
            for (int i = 0; i < split.length; i++) {
                if (i > 2) {
                    jsonPath += "/" + split[i];
                }
            }


            JsonNode sourceNode = jsonNode.at(jsonPath);

            //获取目标路径的父级路径
            JsonNode parentNode = jsonNode.at(jsonPath.substring(0, jsonPath.lastIndexOf('/')));


            if (!parentNode.isMissingNode() && parentNode instanceof ObjectNode) {
                if (sourceNode.isArray()) {
                    ArrayNode arrayNode = mapper.createArrayNode();
                    ((ObjectNode) parentNode).put(jsonPath.substring(jsonPath.lastIndexOf('/') + 1), arrayNode);
                } else if (sourceNode.isTextual()) {
                    //获取schema
                    String defaultValue = schemaUtil.getStringDefaultValue(sourceJsonPath);
                    ((ObjectNode) parentNode).put(jsonPath.substring(jsonPath.lastIndexOf('/') + 1), defaultValue);
                } else if (sourceNode.isBoolean()) {
                    ((ObjectNode) parentNode).put(jsonPath.substring(jsonPath.lastIndexOf('/') + 1), false);
                } else if (sourceNode.isDouble()) {
                    ((ObjectNode) parentNode).put(jsonPath.substring(jsonPath.lastIndexOf('/') + 1), 0.0);
                } else if (sourceNode.isInt()) {
                    ((ObjectNode) parentNode).put(jsonPath.substring(jsonPath.lastIndexOf('/') + 1), 0);
                } else if (sourceNode.isLong()) {
                    ((ObjectNode) parentNode).put(jsonPath.substring(jsonPath.lastIndexOf('/') + 1), 0L);
                }
            }
        }

        try {
            log.debug(jsonNode.toString());
            agent = mapper.treeToValue(jsonNode, Agent.class);
            agent = mongoTemplate.save(agent);
        } catch (JsonProcessingException e) {
            throw new RuntimeException(e);
        }

        return agent;
    }

    /**
     * 根据父级agent和子级agent获取Agent
     *
     * @param agentParent
     * @param agentChild
     * @return
     */
    @Override
    public Boolean getSubAgent(String agentParent, String agentChild) {

        Map<String, Integer> color = new HashMap<>();  // 存储每个节点的颜色
        Stack<String> stack = new Stack<>();  // 存储待访问的节点
        // 将当前Agent的agentChild添加到栈中
        stack.push(agentChild);
        // 将当前Agent的颜色设置为1（灰色）
        color.put(agentChild, 1);


        while (!stack.isEmpty()) {  // 当栈不为空时，继续查找
            String currentAgent = stack.pop();  // 从栈中取出一个agentChild

            log.debug("栈中----------" + currentAgent);

            try {
                Thread.sleep(1000);  // 模拟网络延迟);
            } catch (InterruptedException e) {
                e.printStackTrace();
            }

            // 创建新的查询条件，查找subagents中agentChild匹配新的agentParent的文档
            Query query = null;
            List<Agent> agents = new ArrayList<Agent>();

            if (currentAgent.equals(agentChild)) {
                query = new Query(Criteria.where("subagents.agentParent").is(agentParent)
                        .and("subagents.agentChild").is(currentAgent));
                Agent firstAgent = mongoTemplate.findOne(query, Agent.class);
                agents.add(firstAgent);

            } else {
                query = new Query(Criteria.where("subagents.agentChild").is(currentAgent));
                agents = mongoTemplate.find(query, Agent.class);  // 执行查询
            }

            for (Agent agent : agents) {  // 遍历查询结果
                String nextAgent = agent.getAgentKey();  // 获取下一个Agent的agentParent
                try {
                    Thread.sleep(1000);  // 模拟网络延迟);
                } catch (InterruptedException e) {
                    e.printStackTrace();
                }
                log.debug("栈中是否存在" + nextAgent + "--------------------" + color.containsKey(nextAgent));
                if (!color.containsKey(nextAgent)) {  // 如果下一个Agent还未访问过
                    stack.push(nextAgent);  // 将下一个Agent的agentChild添加到栈中
                    color.put(nextAgent, 1);  // 将下一个Agent的颜色设置为1（灰色）
                } else {  // 如果下一个Agent的颜色是1（灰色），说明存在环
                    return true; // 设置flag为true，表示存在环
                }
            }

            color.put(currentAgent, 2);  // 将当前Agent的颜色设置为2（黑色）
        }

        return false;  // 如果没有找到环，返回true
    }


    /**
     * 判断id是否存在
     *
     * @param agentKey
     * @return
     */
    @Override
    public Boolean isIdExists(String agentKey) {
        Query query = new Query();
        query.addCriteria(Criteria.where("_id").is(agentKey));
        return mongoTemplate.exists(query, Agent.class);
    }

    /**
     * 判断关键字
     *
     * @param agent
     * @return
     */
    @Override
    public Map<String, Object> duplicateKwd(Agent agent) {

        Map<String, Object> map = getFieldsWithKeyword(agent);

        Set<Map.Entry<String, Object>> entries = map.entrySet();

        Set<Object> seenValues = new HashSet<>();
        Map<String, Object> duplicateValues = new HashMap<>();


        for (Map.Entry<String, Object> entry : entries) {
            Object value = entry.getValue();
            if (!seenValues.add(value)) {
                duplicateValues.put(entry.getKey(), value);
            }
        }


        return duplicateValues;

    }


    /**
     * 导入多个agent
     *
     * @param agents
     * @param tenantIds
     * @return
     */
    @Override
    public Map<String, String> inputBatchAgent(Set<Agent> agents, List<String> tenantIds, String
            userId, String unzipUrl)  {
        LoginUser loginUser = getCurrentUser(userId);
        Camp builtInCamp = campService.getBuiltInCamp();

        agents = agents.stream()
                .filter(Objects::nonNull)
                .collect(Collectors.toSet());

        //AgentKey映射
        Map<String, String> agentKeyMap = new HashMap<String, String>();

        // 创建原始数据的深拷贝
//        Set<Agent> oldAgentList = new HashSet<>();
//        try {
//            ObjectMapper mapper = new ObjectMapper();
//            String json = mapper.writeValueAsString(agents);
//            oldAgentList = mapper.readValue(json, new TypeReference<Set<Agent>>() {
//            });
//        } catch (Exception e) {
//            log.error("创建Agent深拷贝失败", e);
//            throw new RuntimeException("创建Agent深拷贝失败", e);
//        }

        for (Agent agent : agents) {
            String newAgentKey = "AGENTKEY_" + SnowflakeIdGenerator.getInstance().nextId().toString();
            agentKeyMap.put(agent.getAgentKey(), newAgentKey);
            agent.setAgentKey(newAgentKey);
            agent.setAgentTag(0);
            Model model = agent.getModel();

            if (model != null) {
                System.out.println("导入三维模型");
                List<ModelUrl> urlsToUpdate = Arrays.asList(
                        model.getDimModelUrls(),
                        Collections.singletonList(model.getIcon()),
                        Collections.singletonList(model.getMapIconUrl()),
                        Collections.singletonList(model.getPakUrl()),
                        Collections.singletonList(model.getThumbnail())
                ).stream().flatMap(Collection::stream).filter(Objects::nonNull).collect(Collectors.toList());

                urlsToUpdate.forEach(url -> {
                    Optional.ofNullable(url).ifPresent(u -> {
                        try {
                            System.out.println(u);
                            File sourceFile = new File(directoryUtil.agentDir +  File.separator  + u.getUrl());
                            String uploadUrl = minioUtils.uploadFile(sourceFile, u.getOssSig());
                            u.setUrl(uploadUrl);
                        } catch (Exception e) {
                            System.out.println("三维模型文件缺失");
                        }
                    });
                });
                agent.setModel(model);
            }

            //设置创建人
            Audit audit = new Audit();
            audit = AuditUtil.setCreateAudit(loginUser, audit);
            agent.setAudit(audit);

            //设置参与方
            String agentCampName = agent.getAgentCampName();
            Camp camp = campService.getCampByCampName(agentCampName);
            if (camp == null) {
                camp = builtInCamp;
            }
            agent.setAgentCamp(camp.getCampSig());
            agent.setAgentCampName(camp.getCampName());

            //修改动作图标
            if (unzipUrl != null) {
                List<Action> axns = agent.getAxns();
                axns.forEach(url -> {
                    Optional.ofNullable(url).ifPresent(u -> {
                        try {
                            if (u != null) {
                                String fileNameWithExtension = u.getAxnIcon().substring(u.getAxnIcon().lastIndexOf('/') + 1);
                                File sourceFile = new File(directoryUtil.agentDir + File.separator + u.getAxnIcon());
                                String uploadUrl = minioUtils.uploadFile(sourceFile, fileNameWithExtension);
                                u.setAxnIcon(uploadUrl);
                            }
                        } catch (Exception e) {
                            System.out.println(unzipUrl + File.separator + u.getAxnName() + "不存在！未能导入成功！");
                        }
                    });
                });
            }

            // Rebase legacy absolute MinIO links that are copied from the
            // exported Agent JSON but are not represented by a ModelUrl.
            assetUrlResolver.normalizeAgent(agent);

            //设置自己实体的引用
            List<SubAgent> newSubAgents = new ArrayList<SubAgent>();
            List<SubAgent> subagents = agent.getSubagents();
            for (SubAgent subagent : subagents) {
                String subAgentKey = agentKeyMap.get(subagent.getAgentChild());
                if (subAgentKey != null) {
                    subagent.setAgentParent(agent.getAgentKey());
                    subagent.setAgentChild(subAgentKey);
                    newSubAgents.add(subagent);
                }
            }

            agent.setSubagents(newSubAgents);

            agent = saveWithAgentName(agent);
            saveTenantAgent(agent, tenantIds);

        }

//        fieldChange.saveFieldChange(oldAgentList, agents);

        return agentKeyMap;
    }




    /**
     * 校验AgentData的逻辑
     *
     * @param agent
     * @return
     */
    @Override
    public AgentError getCheckResult(Agent agent) {
        if (commonUtil.enableCheck) {
            ArrayList<Agent> agentKeyList = new ArrayList<>();
            agentKeyList.add(agent);
            Set<ValidationMessage> validate = schemaUtil.validateAgent(agentKeyList);
            AgentError error = new AgentError(agentKeyList, validate);
            if (!error.getErrors().isEmpty()) {
                return error;
            }
        }
        return null;
    }


    /**
     * 根据运行样式获取Agent
     *
     * @param agentPatternId
     * @param gaeactorUrl
     * @return
     */
    @Override
    public AgentListDto sendAgentToGaeactor(String agentPatternId, String gaeactorUrl) throws Exception {
        log.debug("-----------------------------------AgentData------------------------------------------");
        AgentListDto agentList = new AgentListDto();
        AgentRunningPattern agentPattern = mongoTemplate.findById(agentPatternId, AgentRunningPattern.class);
        if (agentPattern != null) {
            List<PatternAgent> patternAgents = agentPattern.getPatternAgents();
            for (PatternAgent patternAgent : patternAgents) {
                Agent agent = getAgent(patternAgent.getAgentKey());
                System.out.println(agent);
                agentList.getAgents().add(agent);
            }
        }
        gaeactorUtil.agentData(agentList, gaeactorUrl);

        return agentList;
    }


    /**
     * 根据运行样式获取Agent
     *
     * @param agentId
     * @param gaeactorUrl
     * @return
     */
    @Override
    public AgentListDto sendNewAgentToGaeactor(String agentId, String gaeactorUrl) throws Exception {
        log.debug("-----------------------------------AgentData------------------------------------------");
        List<AgentInstance> agentInstances = agentInstanceService.getAgentInstByParentIdWithSelf(agentId);
        Set<Agent> agents = new HashSet<>();
        for (AgentInstance agentInstance : agentInstances) {
            Agent agent = mongoTemplate.findById(agentInstance.getAgentKey(), Agent.class);
            agents.add(agent);
        }
        AgentListDto agentList = new AgentListDto();
        agentList.setAgents(agents);

        gaeactorUtil.agentData(agentList, gaeactorUrl);

        return agentList;
    }


    private int extractIndex(String name) {
        Pattern pattern = Pattern.compile("副本\\（(\\d+)\\）"); // 编译正则表达式，匹配 "副本（数字）" 的模式
        Matcher matcher = pattern.matcher(name);

        if (matcher.find()) {
            // 将匹配的数字字符串转换为整数
            return Integer.parseInt(matcher.group(1));
        } else {
            // 如果没有找到数字，可以返回一个默认值或抛出异常
            return -1; // 或者 throw new IllegalArgumentException("No number found in the input");
        }
    }


    /**
     * 清理Agent
     *
     * @param agentKeys
     * @return
     */
    @Override
    public Long clear(List<String> agentKeys) {
        //从本地删除
        if (agentKeys != null && agentKeys.size() > 0) {
            Query query = new Query(Criteria.where("agentKey").in(agentKeys));
            mongoTemplate.remove(query, Agent.class);

            return 0L;
        }
        Query query = new Query(Criteria.where("agentKey").in(agentKeys));
        DeleteResult result = mongoTemplate.remove(query, Agent.class);
        return result.getDeletedCount();
    }


    /**
     * 根据阵营和装备类型查询动作
     *
     * @param campId
     * @param agentKey
     * @return
     */
    @Override
    public ResponseResult getActionByCampAndAgentKey(String campId, String agentKey) {
        // 创建查询对象
        Query query = new Query(Criteria.where("agentCamp").is(campId));
        // 添加投影，只返回指定的字段
        query.fields().include("axns");

        // 执行查询
        List<Agent> results = mongoTemplate.find(query, Agent.class);

        // 使用flatMap将所有嵌套的列表合并成一个大的列表
        List<Action> axns = results.stream()
                .map(Agent::getAxns) // 假设getAxns方法返回的是List<String>
                .flatMap(List::stream) // 展平嵌套的列表
                .collect(Collectors.toList());


        //查询Agent下所有的子级实体
        Agent agent = mongoTemplate.findById(agentKey, Agent.class);
        List<SubAgent> subagents = agent.getSubagents();

        //获取subagents中的action
        for (SubAgent subagent : subagents) {
            String agentChilKey = subagent.getAgentChild();
            Agent subAgent = mongoTemplate.findById(agentChilKey, Agent.class);
            List<Action> subAxns = subAgent.getAxns();
            axns.addAll(subAxns);
        }

        //根据某个字段进行去重
        List<Action> uniqueActions = axns.stream()
                .distinct()
                .collect(Collectors.toMap(
                        Action::getAxnKeyword, // keyMapper - 使用id作为键
                        action -> action, // valueMapper - 使用Action对象本身作为值
                        (existing, replacement) -> existing, // mergeFunction - 如果键相同，保留现有的
                        LinkedHashMap::new // supplier - 使用LinkedHashMap以保持插入顺序
                ))
                .values()
                .stream()
                .collect(Collectors.toList());


        // 提取字段值并返回
        return ResponseResult.success(uniqueActions);
    }


    /**
     * 假删除Agent
     *
     * @param agentKey
     * @return
     */
    @Override
    public Boolean deleteAgent(String agentKey, String userId) {

        Query query = new Query(Criteria
                .where("agentKey").is(agentKey)
        );
        Agent agent = mongoTemplate.findById(agentKey, Agent.class);
        if (!userId.equals(agent.getAudit().getCreatedById())) {
            return false;
        }

        Update update = Update.update("isDelete", true);
        UpdateResult upsert = mongoTemplate.upsert(query, update, Agent.class);

        tenantAgentService.deleteAgent(agentKey);

        return upsert.getModifiedCount() > 0;
    }
}
