#ifndef AGENTDTO_H_
#define AGENTDTO_H_
#include <functional>
#include <QJsonObject>
#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

/////////////////////////////////////////////////////////////////////////////////////////////////////
class Agent_fldmds_Smd_Dto : public oatpp::DTO {

    DTO_INIT(Agent_fldmds_Smd_Dto, DTO)

    DTO_FIELD(Int32, mode);
    DTO_FIELD(Float64, pitch);
    DTO_FIELD(Float64, azimuth);
    DTO_FIELD(Float64, dpch);
    DTO_FIELD(Float64, dazm);
    DTO_FIELD(Float64, epsln);
    DTO_FIELD(Float64, emgwpty);
    DTO_FIELD(Float64, sndwpty);
    DTO_FIELD(Float64, frqmean);
    DTO_FIELD(Float64, frqvarn);
    DTO_FIELD(Int32, frqdist);
    DTO_FIELD(Float64, wavescale);
    DTO_FIELD(UInt8, frqusage);
    DTO_FIELD(UInt8, wavesndrcv);
    DTO_FIELD(Float64, pwr_watts);
    DTO_FIELD(Int32, ppgt_mdl);
    DTO_FIELD(String, sensorCorePlugin);
    DTO_FIELD(String, sensorCorePluginSettings);
    DTO_FIELD(Int32, wave_hgtdiff_model);
    DTO_FIELD(Int32, wave_hgtdiff_param1);
    DTO_FIELD(Int32, wave_hgtdiff_param2);
    DTO_FIELD(Float64, silencegap);
    DTO_FIELD(String, fldid);
    DTO_FIELD(String, modsig);
    DTO_FIELD(Int32, stopSensingIn);
    DTO_FIELD(Int32, multiplier);
    DTO_FIELD(Float64, radius);
    DTO_FIELD(Int32, gaingraph);
    DTO_FIELD(String, frqdistcfg);
};

class Agent_i18nLabels_Dto : public oatpp::DTO {

    DTO_INIT(Agent_i18nLabels_Dto, DTO)
    DTO_FIELD(String, uuid);
    DTO_FIELD(String, transtgt);
};

class Agent_stopCond_Dto : public oatpp::DTO {

    DTO_INIT(Agent_stopCond_Dto, DTO)
    DTO_FIELD(Int32, stopCondType);
    DTO_FIELD(Float64, vicinityDist);
};

class Agent_fldmds_Dto : public oatpp::DTO {

    DTO_INIT(Agent_fldmds_Dto, DTO)
    DTO_FIELD(String, fldmdName);
    DTO_FIELD(String, fldmdNameI18n);
    DTO_FIELD(Vector<Object<Agent_i18nLabels_Dto>>, i18nLabels);
    DTO_FIELD(String, fldmdkwd);
    DTO_FIELD(String, fldmdkey);
    DTO_FIELD(Float64, offsetx);
    DTO_FIELD(Float64, offsety);
    DTO_FIELD(Float64, offsetz);
    DTO_FIELD(Int32, orient);
    DTO_FIELD(String, sensorFusionUnit);
    DTO_FIELD(String, sensorFusionUnitSettings);
    DTO_FIELD(Vector<Object<Agent_fldmds_Smd_Dto>>, smds);
    DTO_FIELD(Boolean, passive);
};


class Agent_waypointsitem_Dto : public oatpp::DTO {

    DTO_INIT(Agent_waypointsitem_Dto, DTO)
    DTO_FIELD(Vector<Float64>, wpsCore);
    DTO_FIELD(Int32, useExt);
    DTO_FIELD(Float64, speed);
    DTO_FIELD(Float64, roll);
    DTO_FIELD(Float64, pitch);
    DTO_FIELD(Float64, yaw);
    DTO_FIELD(Float64, yawEx);
};

class Agent_waypoints_Dto : public oatpp::DTO {

    DTO_INIT(Agent_waypoints_Dto, DTO)
    DTO_FIELD(String, wpsKey);
    DTO_FIELD(String, wpsUsage);
    DTO_FIELD(String, wpsKeyword);
    DTO_FIELD(Int32, wpsFrame);
    DTO_FIELD(Vector<Object<Agent_waypointsitem_Dto>>, wps);
    DTO_FIELD(Vector<String>, wpsGenPOIs);
    DTO_FIELD(String, wpsPathPlanner);
    DTO_FIELD(Vector<Vector<Float64>>, wpsGenFences);
    DTO_FIELD(Float64, wpsGenTimeConsumed);
    DTO_FIELD(Vector<String>, wpsTalk);
};

class Agent_vardefs_varschema_Dto : public oatpp::DTO {

    DTO_INIT(Agent_vardefs_varschema_Dto, DTO)

};
class Agent_vardefs_vardecorator_Dto : public oatpp::DTO {

    DTO_INIT(Agent_vardefs_vardecorator_Dto, DTO)

};



class Agent_vardefs_Dto : public oatpp::DTO {

    DTO_INIT(Agent_vardefs_Dto, DTO)
    DTO_FIELD(String, varKeyword);
    DTO_FIELD(String, varSig);
    DTO_FIELD(String, varName);
    DTO_FIELD(String, varNameI18n);
    DTO_FIELD(Vector<Object<Agent_i18nLabels_Dto>>, i18nLabels);

    DTO_FIELD(String, varType);
    DTO_FIELD(String, stdCode);
    DTO_FIELD(Object<Agent_vardefs_varschema_Dto>, varSchema);
    DTO_FIELD(String, varDecorator);
    DTO_FIELD(Object<Agent_vardefs_vardecorator_Dto>, varDecoratorSettings);

    DTO_FIELD(Vector<String>, varDefault);
    DTO_FIELD(Int32, access);
};

class Agent_varpool_Dto : public oatpp::DTO {

    DTO_INIT(Agent_varpool_Dto, DTO)
    DTO_FIELD(String, varSig);
    DTO_FIELD(Vector<String>, varData);
};


class AxnViewDetails_Dto : public oatpp::DTO {

    DTO_INIT(AxnViewDetails_Dto, DTO)
    DTO_FIELD(String, axnViewName);
    DTO_FIELD(String, axnViewKeyword);

};

class Agent_axns_Dto : public oatpp::DTO {

    DTO_INIT(Agent_axns_Dto, DTO)
    DTO_FIELD(String, scriptId);
    DTO_FIELD(String, axnKeyword);
    DTO_FIELD(String, axnName);
    DTO_FIELD(String, axnNameI18n);
    DTO_FIELD(Vector<Object<Agent_i18nLabels_Dto>>, i18nLabels);
    DTO_FIELD(String, axnIcon);
    DTO_FIELD(Vector<Object<Agent_vardefs_Dto>>, vardefs);

    DTO_FIELD(Int32, scriptLang);
    DTO_FIELD(String, actionTypeOODA);
    DTO_FIELD(Int32, axnVersion);
    DTO_FIELD(Boolean, axnActivated);
    DTO_FIELD(Int32, axnRunningPlan);
    DTO_FIELD(Boolean, axnAsync);
    DTO_FIELD(Vector<String>, axnScript);
    DTO_FIELD(Vector<String>, axnRunningConds);
    DTO_FIELD(Vector<Object<AxnViewDetails_Dto>>, axnViewDetails);
    DTO_FIELD(Vector<String>, scriptTalk);
};

////////////////////////////////////////////////////////////////////////////////
class Agent_evalIndexes_Dto : public oatpp::DTO {

    DTO_INIT(Agent_evalIndexes_Dto, DTO)
    DTO_FIELD(String, evalIndexSig);
    DTO_FIELD(String, evalIndexName);
    DTO_FIELD(String, evalIndexNameI18n);
    DTO_FIELD(String, evalIndexKeyword);
    DTO_FIELD(Vector<String>, evalIndexLabels);
    DTO_FIELD(String, evalIndexUnit);
    DTO_FIELD(String, evalIndexExpectedValue);
    DTO_FIELD(String, evalIndexType);
    DTO_FIELD(Vector<String>, evalIndexScripts);
    DTO_FIELD(Vector<String>, evalIndexTalks);
};

////////////////////////////////////////////////////////////////////////////////
class Agent_evalIdxSysSchema_Dto : public oatpp::DTO {

    DTO_INIT(Agent_evalIdxSysSchema_Dto, DTO)
};

class Agent_evalIdxSys_Dto : public oatpp::DTO {

    DTO_INIT(Agent_evalIdxSys_Dto, DTO)
    DTO_FIELD(String, evalIdxSysSig);
    DTO_FIELD(String, evalIdxSysKeyword);
    DTO_FIELD(String, evalIdxSysName);
    DTO_FIELD(String, evalIdxSysNameI18n);
    DTO_FIELD(String, evalIdxSysType);
    DTO_FIELD(Vector<String>, evalIdxSysDefault);
    DTO_FIELD(String, evalIdxSysUnit);
    DTO_FIELD(Object<Agent_evalIdxSysSchema_Dto>, evalIdxSysSchema);
    DTO_FIELD(Int32, evalIdxSysAccess);
    DTO_FIELD(String, evalIdxSysParentPath);
    DTO_FIELD(String, parentEvalSysSig);
    DTO_FIELD(Int32, evalIdxSysBranchType);
};
////////////////////////////////////////////////////////////////////////////////

class Agent_specificAgentInstances_Dto : public oatpp::DTO {

    DTO_INIT(Agent_specificAgentInstances_Dto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, deputy);
};

class Agent_scenarioEvalIndexVars_Dto : public oatpp::DTO {

    DTO_INIT(Agent_scenarioEvalIndexVars_Dto, DTO)
};

class Agent_scenarioEvalIndexes_Dto : public oatpp::DTO {

    DTO_INIT(Agent_scenarioEvalIndexes_Dto, DTO)
    DTO_FIELD(String, scenarioEvalIndexSig);
    DTO_FIELD(String, scenarioEvalIndexName);
    DTO_FIELD(String, scenarioEvalIndexNameI18n);
    DTO_FIELD(Vector<Object<Agent_scenarioEvalIndexVars_Dto>>, scenarioEvalIndexVars);
    DTO_FIELD(Vector<String>, scenarioEvalIndexesScript);
};

class Agent_evalTemplate_Dto : public oatpp::DTO {

    DTO_INIT(Agent_evalTemplate_Dto, DTO)
    DTO_FIELD(String, evalTemplateSig);
    DTO_FIELD(String, evalTemplateName);
    DTO_FIELD(String, evalTemplateNameI18n);
    DTO_FIELD(Vector<Object<Agent_specificAgentInstances_Dto>>, specificAgentInstances);
    DTO_FIELD(Vector<Object<Agent_scenarioEvalIndexes_Dto>>, scenarioEvalIndexes);
};
////////////////////////////////////////////////////////////////////////////////


class Agent_oodas_Dto : public oatpp::DTO {

    DTO_INIT(Agent_oodas_Dto, DTO)
    DTO_FIELD(String, scriptId);
    DTO_FIELD(Int32, scriptLang);
    DTO_FIELD(Int32, oodaVersion);
    DTO_FIELD(Boolean, oodaActivated);
    DTO_FIELD(Int32, oodaUsageFilter);
    DTO_FIELD(Vector<String>, oodaScript);
};


class Agent_Dynamics_dynSettings_Dto : public oatpp::DTO {

    DTO_INIT(Agent_Dynamics_dynSettings_Dto, DTO)
    DTO_FIELD(String, pluginName);
    DTO_FIELD(String, pluginNote);
    DTO_FIELD(String, pluginNoteI18n);
    DTO_FIELD(String, pluginSignature);
    DTO_FIELD(String, pluginDefaultSettings);
};

class Agent_Dynamics_Dto : public oatpp::DTO {

    DTO_INIT(Agent_Dynamics_Dto, DTO)
    DTO_FIELD(String, dynPluginName);
    DTO_FIELD(String, dynKeyword);
    DTO_FIELD(Boolean, dynAsDefault);
    DTO_FIELD(String, initPathName);
    DTO_FIELD(Object<Agent_Dynamics_dynSettings_Dto>, dynSettings);

};

class Agent_modelUrlSymbols_Dto : public oatpp::DTO {

    DTO_INIT(Agent_modelUrlSymbols_Dto, DTO)
    DTO_FIELD(Int32, symbolSeries);
    DTO_FIELD(String, symbolName);
};


class Agent_geometry_Dto : public oatpp::DTO {

    DTO_INIT(Agent_geometry_Dto, DTO)
    DTO_FIELD(String, type);
    DTO_FIELD(Vector<Vector<Vector<Float64>>>, coordinates);
};

class Agent_properties_Dto : public oatpp::DTO {

    DTO_INIT(Agent_properties_Dto, DTO)
};

class Agent_features_Dto : public oatpp::DTO {

    DTO_INIT(Agent_features_Dto, DTO)
    DTO_FIELD(String, type);
    DTO_FIELD(Object<Agent_properties_Dto>, properties);
    DTO_FIELD(Object<Agent_geometry_Dto>, geometry);
};


class Agent_poiGeoJSON_Dto : public oatpp::DTO {

    DTO_INIT(Agent_poiGeoJSON_Dto, DTO)
    DTO_FIELD(String, type);
    DTO_FIELD(Vector<Object<Agent_features_Dto>>, features);
};

class Agent_poi_Dto : public oatpp::DTO {

    DTO_INIT(Agent_poi_Dto, DTO)
    DTO_FIELD(String, poiKey);
    DTO_FIELD(String, poiKeyword);
    DTO_FIELD(Int32, poiFrame);
    DTO_FIELD(Vector<Float64>, poiPoint);
    DTO_FIELD(String, poiName);
    DTO_FIELD(Vector<String>, poiLabels);
    DTO_FIELD(String, poiNameI18n);
    DTO_FIELD(Object<Agent_poiGeoJSON_Dto>, poiGeoJSON);
    DTO_FIELD(String, poiGeoJSONstr);
    DTO_FIELD(Vector<Object<Agent_vardefs_Dto>>, poiVarDefs);
};

class Agent_fence_Dto : public oatpp::DTO {

    DTO_INIT(Agent_fence_Dto, DTO)
    DTO_FIELD(String, fenceKey);
    DTO_FIELD(String, fenceKeyword);
    DTO_FIELD(Int32, fenceFrame);
    DTO_FIELD(Vector<Float64>, fencePoints);
    DTO_FIELD(String, fenceName);
    DTO_FIELD(String, fenceNameI18n);
};

class Agent_modelAbstracted_Dto : public oatpp::DTO {

    DTO_INIT(Agent_modelAbstracted_Dto, DTO)
    DTO_FIELD(Int32, abstProfileFrame);
    DTO_FIELD(Int32, abstProfileResolution);
    DTO_FIELD(Int32, abstHeightResolution);
    DTO_FIELD(Vector<Vector<Float64>>, abstProfileLonLat);
    DTO_FIELD(Vector<Vector<Float64>>, abstProfileCarteXY);
    DTO_FIELD(Vector<Vector<Float64>>, abstHeights);
};

class Agent_childVolumeOffsets_Dto : public oatpp::DTO {

    DTO_INIT(Agent_childVolumeOffsets_Dto, DTO)
    DTO_FIELD(String, subagentKeyword);
    DTO_FIELD(String, offsetName);
    DTO_FIELD(String, offsetNameI18n);
    DTO_FIELD(String, offsetKey);
    DTO_FIELD(Float64, offsetx0);
    DTO_FIELD(Float64, offsety0);
    DTO_FIELD(Float64, offsetz0);
    DTO_FIELD(Float64, offsetroll0);
    DTO_FIELD(Float64, offsetpitch0);
    DTO_FIELD(Float64, offsetyaw0);
    DTO_FIELD(Vector<String>, movaxes);
};


class Agent_subagents_Dto : public oatpp::DTO {

    DTO_INIT(Agent_subagents_Dto, DTO)
    DTO_FIELD(String, asmKey);
    DTO_FIELD(String, asmName);
    DTO_FIELD(String, asmNameI18n);
    DTO_FIELD(String, parentPath);
    DTO_FIELD(String, agentParent);
    DTO_FIELD(String, agentChild);
    DTO_FIELD(Int32, childVolume);
    DTO_FIELD(Vector<Object<Agent_childVolumeOffsets_Dto>>, childVolumeOffsets);
    DTO_FIELD(Boolean, detachable);
    DTO_FIELD(Boolean, attachable);
    DTO_FIELD(Boolean, byAssembled);
};


class Agent_clusterOptionalPlugins_clusterSettings_Dto : public oatpp::DTO {

    DTO_INIT(Agent_clusterOptionalPlugins_clusterSettings_Dto, DTO)
};


class Agent_clusterOptionalPlugins_Dto : public oatpp::DTO {

    DTO_INIT(Agent_clusterOptionalPlugins_Dto, DTO)
    DTO_FIELD(Vector<String>, agentIds);
    DTO_FIELD(String, agentIdOwner);
    DTO_FIELD(String, clusterPlugin);
    DTO_FIELD(Object<Agent_clusterOptionalPlugins_clusterSettings_Dto>, clusterSettings);
};

class Agent_clusterComms_Dto : public oatpp::DTO {

    DTO_INIT(Agent_clusterComms_Dto, DTO)
    DTO_FIELD(Vector<Object<Agent_clusterOptionalPlugins_Dto>>, clusterOptionalPlugins);
};

///////////////////////////////////////////////////////////////////////////////////
class Agent_physics_Dto : public oatpp::DTO {

    DTO_INIT(Agent_physics_Dto, DTO)
    DTO_FIELD(Float64, emgwpty);
    DTO_FIELD(Float64, sndwpty);
    DTO_FIELD(Float64, frqmean);
    DTO_FIELD(Float64, frqvarn);
    DTO_FIELD(Int32, frqdist);
    DTO_FIELD(Float64, wavescale);
    DTO_FIELD(UInt8, frqusage);
    DTO_FIELD(UInt8, wavesndrcv);
    DTO_FIELD(Float64, pwr_watts);
    DTO_FIELD(Int32, ppgt_mdl);

};

class Agent_mappings_Dto : public oatpp::DTO {

    DTO_INIT(Agent_mappings_Dto, DTO)
    DTO_FIELD(String, varKeyword);
    DTO_FIELD(String, frameParamName);
    DTO_FIELD(Int32, varArrayIndex);

};

class Agent_refFrameMappings_Dto : public oatpp::DTO {

    DTO_INIT(Agent_refFrameMappings_Dto, DTO)
    DTO_FIELD(String, refFrameEngine);
    DTO_FIELD(String, refFrameMsgkey);
    DTO_FIELD(Vector<Object<Agent_mappings_Dto>>, mappings);
};

class Agent_bindActions_Dto : public oatpp::DTO {

    DTO_INIT(Agent_bindActions_Dto, DTO)
    DTO_FIELD(String, actionTriggerMsgkey);
    DTO_FIELD(String, actionTriggerCondition);
    DTO_FIELD(String, actionKeyword);
};

class Agent_comStackLayers_pluginSettings_Dto : public oatpp::DTO {

    DTO_INIT(Agent_comStackLayers_pluginSettings_Dto, DTO)
};
class Agent_comStackLayers_Dto : public oatpp::DTO {

    DTO_INIT(Agent_comStackLayers_Dto, DTO)
    DTO_FIELD(String, layerSignature);
    DTO_FIELD(String, pluginName);
    DTO_FIELD(String, pluginSettings);

//    DTO_FIELD(Object<Agent_comStackLayers_pluginSettings_Dto>, pluginSettings);
};

class Agent_layerMetrics_Dto : public oatpp::DTO {

    DTO_INIT(Agent_layerMetrics_Dto, DTO)
};

class Agent_commStacks_Dto : public oatpp::DTO {

    DTO_INIT(Agent_commStacks_Dto, DTO)
    DTO_FIELD(String, commStackKey);
    DTO_FIELD(Object<Agent_physics_Dto>, physics);
    DTO_FIELD(String, usage);
    DTO_FIELD(Vector<Object<Agent_refFrameMappings_Dto>>, refFrameMappings);
    DTO_FIELD(Vector<Object<Agent_bindActions_Dto>>, bindActions);
    DTO_FIELD(Vector<Object<Agent_comStackLayers_Dto>>, comStackLayers);
    DTO_FIELD(Object<Agent_layerMetrics_Dto>, layerMetrics);
};

class Agent_commStackConfig_Dto : public oatpp::DTO {

    DTO_INIT(Agent_commStackConfig_Dto, DTO)
    DTO_FIELD(Vector<String>, refFrameEnginesSummary);
    DTO_FIELD(Vector<Object<Agent_commStacks_Dto>>, commStacks);
};

class Agent_cognitiveConfigplugins_Dto : public oatpp::DTO {

    DTO_INIT(Agent_cognitiveConfigplugins_Dto, DTO)
    DTO_FIELD(String, pluginKey);
    DTO_FIELD(String, pluginName);
    DTO_FIELD(String, cgntvKeyword);
    DTO_FIELD(Int32, runningInterval);
};

class Agent_cognitiveConfig_Dto : public oatpp::DTO {

    DTO_INIT(Agent_cognitiveConfig_Dto, DTO)
    DTO_FIELD(Vector<Object<Agent_cognitiveConfigplugins_Dto>>, plugins);
};
///////////////////////////////////////////////////////////////////////////////////


class AgentDto : public oatpp::DTO {

    DTO_INIT(AgentDto, DTO)

    DTO_FIELD(String, agentKey);
    DTO_FIELD(String, agentDesc);
    DTO_FIELD(String, entitySignature);
    DTO_FIELD(String, agentName);
    DTO_FIELD(String, agentNameI18n);
    DTO_FIELD(String, agentPath);
    DTO_FIELD(Vector<Object<Agent_i18nLabels_Dto>>, i18nLabels);
    DTO_FIELD(String, agentKeyword);
    DTO_FIELD(String, modelUrlSlim);
    DTO_FIELD(String, modelUrlFat);
    DTO_FIELD(String, modelUrlMedium);
    DTO_FIELD(String, modelUrlPAK);
    DTO_FIELD(Vector<String>, AgentUsageLabel);
    DTO_FIELD(Vector<Object<Agent_modelUrlSymbols_Dto>>, modelUrlSymbols);
    DTO_FIELD(Vector<Object<Agent_modelAbstracted_Dto>>, modelAbstracted);
    DTO_FIELD(Boolean, freelanceable);
    DTO_FIELD(Vector<Object<Agent_Dynamics_Dto>>, freelanceableDynamics);
    DTO_FIELD(Boolean, locatable);
    DTO_FIELD(Vector<Object<Agent_Dynamics_Dto>>, locatableDynamics);
    DTO_FIELD(Boolean, navigatable);
    DTO_FIELD(Vector<Object<Agent_Dynamics_Dto>>, navigatableDynamics);
    DTO_FIELD(Boolean, missionable);
    DTO_FIELD(Vector<Object<Agent_Dynamics_Dto>>, missionableDynamics);
    DTO_FIELD(Boolean, operatable);
    DTO_FIELD(Boolean, useIb);
    DTO_FIELD(Object<Agent_cognitiveConfig_Dto>, cognitiveConfig);
    DTO_FIELD(Object<Agent_stopCond_Dto>, stopCond);
    DTO_FIELD(String, agentType);
    DTO_FIELD(Object<Agent_clusterComms_Dto>, clusterComms);
    DTO_FIELD(Object<Agent_commStackConfig_Dto>, commStackConfig);
    DTO_FIELD(Vector<Object<Agent_subagents_Dto>>, subagents);
    DTO_FIELD(Vector<Object<Agent_fldmds_Dto>>, fldmds);
    DTO_FIELD(Vector<Object<Agent_waypoints_Dto>>, waypoints);
    DTO_FIELD(Vector<Object<Agent_vardefs_Dto>>, vardefs);
    DTO_FIELD(Vector<Object<Agent_varpool_Dto>>, varpool);
    DTO_FIELD(Vector<Object<Agent_axns_Dto>>, axns);
    DTO_FIELD(Vector<Object<Agent_oodas_Dto>>, oodas);

    DTO_FIELD(Vector<Object<Agent_poi_Dto>>, pois);
    DTO_FIELD(Vector<Object<Agent_fence_Dto>>, fences);
    DTO_FIELD(Vector<Object<Agent_evalIndexes_Dto>>, evalIndexes);

    DTO_FIELD(Boolean, isDelete);
};


class AgentListDto : public oatpp::DTO {

    DTO_INIT(AgentListDto, DTO)
    DTO_FIELD(Vector<Object<AgentDto>>, agents);
};
/////////////////////////////////////////////////////////////////////////////////////////////////////
class FormationMembersDto : public oatpp::DTO {

    DTO_INIT(FormationMembersDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(Float64, agentOffsetx);
    DTO_FIELD(Float64, agentOffsety);
    DTO_FIELD(Float64, agentOffsetz);
    DTO_FIELD(Boolean, isMainRoot);
    DTO_FIELD(String, memberLevelPath);
    DTO_FIELD(Int32, memberIndex);
};

class FormationsItemDto : public oatpp::DTO {

    DTO_INIT(FormationsItemDto, DTO)
    DTO_FIELD(String, formationSig);
    DTO_FIELD(String, formationCode);
    DTO_FIELD(String, formationName);
    DTO_FIELD(String, formationNameI18n);
    DTO_FIELD(Int32, formationPattern);
    DTO_FIELD(String, formationPatternParams);
    DTO_FIELD(Vector<Object<FormationMembersDto>>, formationMembers);
};

class FormationsListDto : public oatpp::DTO {

    DTO_INIT(FormationsListDto, DTO)
    DTO_FIELD(Vector<Object<FormationsItemDto>>, formations);
};

class FormationAgentsItemDto : public oatpp::DTO {

    DTO_INIT(FormationAgentsItemDto, DTO)
    DTO_FIELD(String, formationqueryinfo);
    DTO_FIELD(String, formationquerytype);
    DTO_FIELD(Vector<String>, agents);
};


class FormationAgentsDto : public oatpp::DTO {

    DTO_INIT(FormationAgentsDto, DTO)
    DTO_FIELD(Vector<Object<FormationAgentsItemDto>>, formationsagents);
};


class FormationQueryItemDto : public oatpp::DTO {

    DTO_INIT(FormationQueryItemDto, DTO)
    DTO_FIELD(String, formationqueryinfo);
    DTO_FIELD(String, formationquerytype);
};

class FormationQueryDto : public oatpp::DTO {

    DTO_INIT(FormationQueryDto, DTO)
    DTO_FIELD(Vector<Object<FormationQueryItemDto>>, formationsigs);
};

class AgentsFormationsItemDto : public oatpp::DTO {

    DTO_INIT(AgentsFormationsItemDto, DTO)
    DTO_FIELD(String, agentid);
    DTO_FIELD(Object<FormationsItemDto>, formation);
};

class AgentsFormationsDto : public oatpp::DTO {

    DTO_INIT(AgentsFormationsDto, DTO)
    DTO_FIELD(Vector<Object<AgentsFormationsItemDto>>, agentsformations);
};


class AgentsFormationsQueryDto : public oatpp::DTO {

    DTO_INIT(AgentsFormationsQueryDto, DTO)
    DTO_FIELD(Vector<String>, agentids);
};


class FormationsAgentsChangeItemDto : public oatpp::DTO {

    DTO_INIT(FormationsAgentsChangeItemDto, DTO)
    DTO_FIELD(String, formationstr);
    DTO_FIELD(String, formationcode);
    DTO_FIELD(String, agentid);
    DTO_FIELD(String, operate);
    DTO_FIELD(Boolean, benableautocreatefromation);
    DTO_FIELD(Int32, status);
};

class FormationsAgentsChangeDto : public oatpp::DTO {

    DTO_INIT(FormationsAgentsChangeDto, DTO)
    DTO_FIELD(Vector<Object<FormationsAgentsChangeItemDto>>, formationagents);
};

/////////////////////////////////////////////////////////////////////////////////////////////////////
class EdgeInfosNodeDto : public oatpp::DTO {

    DTO_INIT(EdgeInfosNodeDto, DTO)
    DTO_FIELD(String, nodeSig);
    DTO_FIELD(Boolean, nodeCanRelay);
};

class EdgeInfosEdgeParamDto : public oatpp::DTO {

    DTO_INIT(EdgeInfosEdgeParamDto, DTO)
    DTO_FIELD(Vector<String>, modsig);
    DTO_FIELD(Vector<Float64>, snr);
    DTO_FIELD(Vector<Float64>, sinr);
    DTO_FIELD(Vector<Float64>, bandwidth);
    DTO_FIELD(Vector<Vector<Object<Agent_vardefs_Dto>>>, vardefs);
    DTO_FIELD(Vector<Vector<Object<Agent_varpool_Dto>>>, varpools);
};

class EdgeInfosEdgeDto : public oatpp::DTO {

    DTO_INIT(EdgeInfosEdgeDto, DTO)
    DTO_FIELD(String, n1);
    DTO_FIELD(String, n2);
    DTO_FIELD(Int32, linkStatus);
    DTO_FIELD(Object<EdgeInfosEdgeParamDto>, positive);
    DTO_FIELD(Object<EdgeInfosEdgeParamDto>, negative);
};

class EdgeInfosDto : public oatpp::DTO {

    DTO_INIT(EdgeInfosDto, DTO)
    DTO_FIELD(Vector<Object<EdgeInfosNodeDto>>, nodes);
    DTO_FIELD(Vector<Object<EdgeInfosEdgeDto>>, edges);
};


class EdgeInfosQueryDto : public oatpp::DTO {

    DTO_INIT(EdgeInfosQueryDto, DTO)
    DTO_FIELD(String, agentstart);
    DTO_FIELD(String, querytype);
};

class EdgeInfosQueryReturnDto : public oatpp::DTO {

    DTO_INIT(EdgeInfosQueryReturnDto, DTO)
    DTO_FIELD(String, agentstart);
    DTO_FIELD(String, querytype);
    DTO_FIELD(Vector<String>, results);
};


class EdgeInfosPathQueryDto : public oatpp::DTO {

    DTO_INIT(EdgeInfosPathQueryDto, DTO)
    DTO_FIELD(String, agentstart);
    DTO_FIELD(String, agentend);
};


class EdgeInfosPathQueryReturnDto : public oatpp::DTO {

    DTO_INIT(EdgeInfosPathQueryReturnDto, DTO)
    DTO_FIELD(String, agentstart);
    DTO_FIELD(String, agentend);
    DTO_FIELD(Boolean, success);
    DTO_FIELD(String, errorMessage);
    DTO_FIELD(Float64, result);
    DTO_FIELD(Vector<String>, path);
};



/////////////////////////////////////////////////////////////////////////////////////////////////////
class asmOffsetsDto : public oatpp::DTO {

    DTO_INIT(asmOffsetsDto, DTO)
    DTO_FIELD(Float64, offsetx0);
    DTO_FIELD(Float64, offsety0);
    DTO_FIELD(Float64, offsetz0);
    DTO_FIELD(Float64, offsetroll0);
    DTO_FIELD(Float64, offsetpitch0);
    DTO_FIELD(Float64, offsetyaw0);
};

class Runtime_patternAgents_Dto : public oatpp::DTO {

    DTO_INIT(Runtime_patternAgents_Dto, DTO)
    DTO_FIELD(String, agentKey);
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, agentInstId);
    DTO_FIELD(String, agentEntityId);
    DTO_FIELD(String, agentLabel);
    DTO_FIELD(String, agentNote);
    DTO_FIELD(String, agentIcon);
    DTO_FIELD(String, iffcode);
    DTO_FIELD(Boolean, freelanceable);
    DTO_FIELD(Vector<Object<Agent_Dynamics_Dto>>, freelanceableDynamics);
    DTO_FIELD(Boolean, locatable);
    DTO_FIELD(Vector<Object<Agent_Dynamics_Dto>>, locatableDynamics);
    DTO_FIELD(Boolean, navigatable);
    DTO_FIELD(Vector<Object<Agent_Dynamics_Dto>>, navigatableDynamics);
    DTO_FIELD(Boolean, missionable);
    DTO_FIELD(Vector<Object<Agent_Dynamics_Dto>>, missionableDynamics);
    DTO_FIELD(Vector<String>, clusterCodes);
    DTO_FIELD(Int32, waypointsIndexActive);
    DTO_FIELD(Float64, azimuth);
    DTO_FIELD(Float64, speed0);
    DTO_FIELD(Int32, ncycles);
    DTO_FIELD(String, asmParentPath);
    DTO_FIELD(Object<asmOffsetsDto>, asmOffsets);
    DTO_FIELD(Vector<Object<Agent_waypoints_Dto>>, waypoints);
};

class Agent_timeEventAgentInfo_Dto : public oatpp::DTO {

    DTO_INIT(Agent_timeEventAgentInfo_Dto, DTO)

};


class Agent_timeEventDependencies_Dto : public oatpp::DTO {

    DTO_INIT(Agent_timeEventDependencies_Dto, DTO)

};

class Agent_timeEventPayloads_Dto : public oatpp::DTO {

    DTO_INIT(Agent_timeEventPayloads_Dto, DTO)

};

class Agent_axnCondGate_Dto : public oatpp::DTO {

    DTO_INIT(Agent_axnCondGate_Dto, DTO)

};

class Agent_axnDefaultParams_Dto : public oatpp::DTO {

    DTO_INIT(Agent_axnDefaultParams_Dto, DTO)
};

class Agent_axnDefaultParamsExt_Dto : public oatpp::DTO {

    DTO_INIT(Agent_axnDefaultParamsExt_Dto, DTO)
};

class Agent_axnsTimeOut_Dto : public oatpp::DTO {

    DTO_INIT(Agent_axnsTimeOut_Dto, DTO)
    DTO_FIELD(Int32, axnTimingOffset);
    DTO_FIELD(Vector<Object<Agent_axnCondGate_Dto>>, axnCondGate);
    DTO_FIELD(String, axnKeyword);

    DTO_FIELD(Object<Agent_axnCondGate_Dto>, axnDefaultParams);
    DTO_FIELD(Vector<Object<Agent_axnCondGate_Dto>>, axnDefaultParamsExt);
    DTO_FIELD(Boolean, axnQueryDialog);
};

class Agent_timeEvents_Dto : public oatpp::DTO {

    DTO_INIT(Agent_timeEvents_Dto, DTO)
    DTO_FIELD(String, baseEventType);
    DTO_FIELD(String, timeEventId);
    DTO_FIELD(String, timeEventName);
    DTO_FIELD(String, timeEventStart);
    DTO_FIELD(String, timeEventEnd);
    DTO_FIELD(Vector<Object<Agent_timeEventDependencies_Dto>>, timeEventDependencies);
    DTO_FIELD(Vector<Object<Agent_timeEventPayloads_Dto>>, timeEventPayloads);

    DTO_FIELD(Vector<Object<Agent_axnsTimeOut_Dto>>, axnsTimeOut);

};


class Runtime_timelines_Dto : public oatpp::DTO {

    DTO_INIT(Runtime_timelines_Dto, DTO)
    DTO_FIELD(String, timeEventAgentId);
    DTO_FIELD(Object<Agent_timeEventAgentInfo_Dto>, timeEventAgentInfo);
    DTO_FIELD(Vector<Object<Agent_timeEvents_Dto>>, timeEvents);
};

class RuntimeDto : public oatpp::DTO {

    DTO_INIT(RuntimeDto, DTO)
    DTO_FIELD(String, patternSig);
    DTO_FIELD(Vector<Object<Runtime_patternAgents_Dto>>, patternAgents);
    DTO_FIELD(Vector<Object<Runtime_timelines_Dto>>, timelines);

};

class RuntimeReturnDto : public oatpp::DTO {

    DTO_INIT(RuntimeReturnDto, DTO)
    DTO_FIELD(String, websocketUrl);
};


/////////////////////////////////////////////////////////////////////////////////////////////////////

class TransDto : public oatpp::DTO {

    DTO_INIT(TransDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, sensingmediamodsig);
    DTO_FIELD(Boolean, transswitch);
    DTO_FIELD(Boolean, bset);
};

class TransReturnDto : public oatpp::DTO {

    DTO_INIT(TransReturnDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, sensingmediamodsig);
    DTO_FIELD(Boolean, transswitch);
    DTO_FIELD(Boolean, bset);
    DTO_FIELD(Vector<Int32>, detectedTargetIds);
    DTO_FIELD(Int32, curselectTargetId);
    DTO_FIELD(String, statuserror);
};

class TransTargetDto : public oatpp::DTO {

    DTO_INIT(TransTargetDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, sensingmediamodsig);
    DTO_FIELD(Int32, selecttargetid);
};

class TransTargetReturnDto : public oatpp::DTO {

    DTO_INIT(TransTargetReturnDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, sensingmediamodsig);
    DTO_FIELD(Int32, selecttargetid);
    DTO_FIELD(Int32, curselectTargetId);
    DTO_FIELD(String, statuserror);
};




class ActionDto : public oatpp::DTO {

    DTO_INIT(ActionDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, axnKeyword);
};

class ActionReturnDto : public oatpp::DTO {

    DTO_INIT(ActionReturnDto, DTO)
    DTO_FIELD(Object<ActionDto>, agentAction);
    DTO_FIELD(String, axnStatus);
    DTO_FIELD(String, axnError);
};



/////////////////////////////////////////////////////////////////////////////////////////////////////
class inputVarSelectionsDto : public oatpp::DTO {

    DTO_INIT(inputVarSelectionsDto, DTO)
    DTO_FIELD(String, varSelectionSig);
    DTO_FIELD(String, agentVarType);
    DTO_FIELD(String, paramName);
    DTO_FIELD(String, paramPath);
    DTO_FIELD(Float64, samplingBottom);
    DTO_FIELD(Float64, samplingTop);
    DTO_FIELD(String, samplingDist);
    DTO_FIELD(Boolean, active);
};

class outputVarSelectionsDto : public oatpp::DTO {

    DTO_INIT(outputVarSelectionsDto, DTO)
    DTO_FIELD(String, varSelectionSig);
    DTO_FIELD(String, agentVarType);
    DTO_FIELD(String, paramName);
    DTO_FIELD(String, paramPath);
    DTO_FIELD(Float64, samplingBottom);
    DTO_FIELD(Float64, samplingTop);
    DTO_FIELD(String, samplingDist);
    DTO_FIELD(Boolean, active);
};


class varSelectionsDto : public oatpp::DTO {

    DTO_INIT(varSelectionsDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(Vector<Object<inputVarSelectionsDto>>, inputVarSelections);
    DTO_FIELD(Vector<Object<outputVarSelectionsDto>>, outputVarSelections);
};

class CriterionsExprDto : public oatpp::DTO {

    DTO_INIT(CriterionsExprDto, DTO)
    DTO_FIELD(String, criterionKeyword);
    DTO_FIELD(String, criterionAgentId);
    DTO_FIELD(String, criterionAgentLabel);
    DTO_FIELD(String, criterionAgentFileters);
    DTO_FIELD(String, criterionType);
    DTO_FIELD(Vector<String>, criterionVariables);
    DTO_FIELD(String, criterionExpr);
};

class CriterionsSummaryDto : public oatpp::DTO {

    DTO_INIT(CriterionsSummaryDto, DTO)
    DTO_FIELD(String, criterionSummaryExpr);
};

class criterionsDto : public oatpp::DTO {

    DTO_INIT(criterionsDto, DTO)
    DTO_FIELD(Vector<Object<CriterionsExprDto>>, enteringCriterions);
    DTO_FIELD(Object<CriterionsSummaryDto>, enteringCriterionsSummary);
    DTO_FIELD(Vector<Object<CriterionsExprDto>>, exitingCriterions);
    DTO_FIELD(Object<CriterionsSummaryDto>, exitingCriterionsSummary);
};


class scenarioLifecycleCtrlsDto : public oatpp::DTO {

    DTO_INIT(scenarioLifecycleCtrlsDto, DTO)
    DTO_FIELD(String, sostepSig);
    DTO_FIELD(Object<criterionsDto>, criterions);
};

class varSamplesDto : public oatpp::DTO {

    DTO_INIT(varSamplesDto, DTO)
    DTO_FIELD(String, varSampleSig);
    DTO_FIELD(String, varSelectionSig);
    DTO_FIELD(Vector<String>, varSampleValue);
};


class doeInstanceDto : public oatpp::DTO {

    DTO_INIT(doeInstanceDto, DTO)
    DTO_FIELD(String, doeInstSignature);
    DTO_FIELD(String, attachedDoEConfigSig);
    DTO_FIELD(Vector<Object<varSamplesDto>>, varSamples);
};


class ExperimentConfigDto : public oatpp::DTO {
    DTO_INIT(ExperimentConfigDto, DTO)
    DTO_FIELD(String, doeConfigSig);
    DTO_FIELD(String, attachedScenarioSig);
    DTO_FIELD(String, topic);
    DTO_FIELD(String, background);
    DTO_FIELD(String, purpose);
    DTO_FIELD(String, samplingMethod);
    DTO_FIELD(String, factorDesign);
    DTO_FIELD(Int32, runningInstanceNumMax);
    DTO_FIELD(Vector<Object<varSelectionsDto>>, varSelections);
    DTO_FIELD(Object<scenarioLifecycleCtrlsDto>, scenarioLifecycleCtrls);
    DTO_FIELD(Object<doeInstanceDto>, doeInstance);
};



class LoadedExperimentConfigsDto : public oatpp::DTO {
    DTO_INIT(LoadedExperimentConfigsDto, DTO)
    DTO_FIELD(Vector<Object<ExperimentConfigDto>>, experimentConfigs);
};

class ExperimentReturnDto : public oatpp::DTO {
    DTO_INIT(ExperimentReturnDto, DTO)
    DTO_FIELD(String, status);
};


class DoctrinesItemi18nDto : public oatpp::DTO {
    DTO_INIT(DoctrinesItemi18nDto, DTO)
};


class handlingAgentActionsDto : public oatpp::DTO {
    DTO_INIT(handlingAgentActionsDto, DTO)
    DTO_FIELD(String, subject);
    DTO_FIELD(String, keyword);
    DTO_FIELD(Int32, timeOffset);
    DTO_FIELD(String, inputVar);
};

class DoctrinesItemdoctActionsDto : public oatpp::DTO {
    DTO_INIT(DoctrinesItemdoctActionsDto, DTO)
    DTO_FIELD(Vector<String>, handlingAgentFileters);
    DTO_FIELD(String, handlingAgentSelectorVer);
    DTO_FIELD(String, repeatStatus);
    DTO_FIELD(Vector<String>, handlingAgentSelector);
    DTO_FIELD(Vector<Object<handlingAgentActionsDto>>, handlingAgentActions);
};


class DoctrinesItemdoctRangeConditionDto : public oatpp::DTO {
    DTO_INIT(DoctrinesItemdoctRangeConditionDto, DTO)
    DTO_FIELD(Float64, rangeLowerLimit);
    DTO_FIELD(Float64, rangeHigherLimit);
    DTO_FIELD(String, rangeExpression);
};


class DoctrinesItemDto : public oatpp::DTO {
    DTO_INIT(DoctrinesItemDto, DTO)
    DTO_FIELD(String, doctKeyword);
    DTO_FIELD(String, doctName);
    DTO_FIELD(String, doctNameI18n);
    DTO_FIELD(Object<DoctrinesItemi18nDto>, i18n);
    DTO_FIELD(String, doctSignature);
    DTO_FIELD(String, doctOwnerAgentId);
    DTO_FIELD(Vector<Object<DoctrinesItemdoctActionsDto>>, doctActions);
    DTO_FIELD(Vector<String>, doctTargetCgntvEMSigFeats);
    DTO_FIELD(Vector<String>, doctTargetCgntvSWSigFeats);
    DTO_FIELD(Vector<String>, doctTargetCgntvIFFs);
    DTO_FIELD(Vector<String>, doctTimeCondition);
    DTO_FIELD(Object<DoctrinesItemdoctRangeConditionDto>, doctRangeCondition);
};

class DoctrinesConfigDto : public oatpp::DTO {
    DTO_INIT(DoctrinesConfigDto, DTO)
    DTO_FIELD(Vector<Object<DoctrinesItemDto>>, doctrines);
};


class AgentInstanceDataInfoDto : public oatpp::DTO {

    DTO_INIT(AgentInstanceDataInfoDto, DTO)
    DTO_FIELD(Object<Runtime_patternAgents_Dto>, patterndata);
    DTO_FIELD(Object<AgentDto>, agentdata);
};


class AgentRuntimeDataDto : public oatpp::DTO {

    DTO_INIT(AgentRuntimeDataDto, DTO)
    DTO_FIELD(String, patternSig);
    DTO_FIELD(Vector<Object<AgentInstanceDataInfoDto>>, patternAgents);
    DTO_FIELD(Vector<Object<Runtime_timelines_Dto>>, timelines);
};


class ExperimentDataReturnItemDto : public oatpp::DTO {

    DTO_INIT(ExperimentDataReturnItemDto, DTO)
    DTO_FIELD(String, doeInstSignature);
    DTO_FIELD(Object<ExperimentConfigDto>, experimentConfig);
    DTO_FIELD(Vector<Object<AgentRuntimeDataDto>>, patternDatas);
};

class ExperimentDataReturnDto : public oatpp::DTO {

    DTO_INIT(ExperimentDataReturnDto, DTO)
    DTO_FIELD(Vector<Object<ExperimentDataReturnItemDto>>, experimentDatas);
};

class ExperimentStartDto : public oatpp::DTO {
    DTO_INIT(ExperimentStartDto, DTO)
    DTO_FIELD(String, doeConfigSig);
    DTO_FIELD(String, doeInstSignature);
    DTO_FIELD(String, operate);

};
/////////////////////////////////////////////////////////////////////////////////////////////////////

class AgentOperateDto : public oatpp::DTO {

    DTO_INIT(AgentOperateDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, operate);
};

class AgentOperateReturnDto : public oatpp::DTO {

    DTO_INIT(AgentOperateReturnDto, DTO)
    DTO_FIELD(Object<AgentOperateDto>, agentOperate);
    DTO_FIELD(String, operateStatus);
    DTO_FIELD(String, operateError);
};


/////////////////////////////////////////////////////////////////////////////////////////////////////

class AgentRuntimeQueryDto : public oatpp::DTO {

    DTO_INIT(AgentRuntimeQueryDto, DTO)
    DTO_FIELD(Vector<String>, agentRuntimeIds);
};

class AgentRuntimeQueryReturnSubDto : public oatpp::DTO {

    DTO_INIT(AgentRuntimeQueryReturnSubDto, DTO)
    DTO_FIELD(String, agentRuntimeId);
    DTO_FIELD(Vector<String>, agentsId);
    DTO_FIELD(String, operateStatus);
    DTO_FIELD(String, operateError);
};

class AgentRuntimeQueryReturnDto : public oatpp::DTO {

    DTO_INIT(AgentRuntimeQueryReturnDto, DTO)
    DTO_FIELD(Vector<Object<AgentRuntimeQueryReturnSubDto>>, agentRuntime);
};



///////////////////////////////////////////////////////////////////////////
class AgentsLoadedInfoDto : public oatpp::DTO {

    DTO_INIT(AgentsLoadedInfoDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(Object<Runtime_patternAgents_Dto>, patternData);
    DTO_FIELD(Object<AgentDto>, agentData);
};


///////////////////////////////////////////////////////////////////////////
class AgentsLoadedInfosDto : public oatpp::DTO {

    DTO_INIT(AgentsLoadedInfosDto, DTO)
    DTO_FIELD(String, doeConfigSig);
    DTO_FIELD(String, doeInstSignature);
    DTO_FIELD(Vector<String>, agentsId);
    DTO_FIELD(Vector<Object<AgentsLoadedInfoDto>>, loadedagents);
    DTO_FIELD(Object<ExperimentConfigDto>, experimentConfig);
};

///////////////////////////////////////////////////////////////////////////
class AgentsLoadedInstancesDto : public oatpp::DTO {

    DTO_INIT(AgentsLoadedInstancesDto, DTO)
    DTO_FIELD(Vector<String>, agentsId);
    DTO_FIELD(Vector<Object<Runtime_patternAgents_Dto>>, patternAgents);
};

///////////////////////////////////////////////////////////////////////////
class patternAgentsItemDto : public oatpp::DTO {

    DTO_INIT(patternAgentsItemDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, agentKey);
};

class patternAgentsLoadedInstancesItemDto : public oatpp::DTO {

    DTO_INIT(patternAgentsLoadedInstancesItemDto, DTO)
    DTO_FIELD(String, patternSig);
    DTO_FIELD(Vector<Object<patternAgentsItemDto>>, agentitems);
};


class patternAgentsLoadedInstancesDto : public oatpp::DTO {

    DTO_INIT(patternAgentsLoadedInstancesDto, DTO)
    DTO_FIELD(Vector<Object<patternAgentsLoadedInstancesItemDto>>, patternAgents);
};

class RunningSpeedDto : public oatpp::DTO {

    DTO_INIT(RunningSpeedDto, DTO)
    DTO_FIELD(Float64, speed);
    DTO_FIELD(String, stepinterval);
    DTO_FIELD(String, ctrlparam);
    DTO_FIELD(String, ctrltype);

};


class ParametersDto : public oatpp::DTO {

    DTO_INIT(ParametersDto, DTO)
    DTO_FIELD(String, axnKeyword);
    DTO_FIELD(Vector<String>, axnVars);
};

class PoiCmdDto : public oatpp::DTO {

    DTO_INIT(PoiCmdDto, DTO)
    DTO_FIELD(String, poiname);
    DTO_FIELD(String, poicmd);
    DTO_FIELD(String, patternId);
    DTO_FIELD(String, agentId);
    DTO_FIELD(Vector<Object<ParametersDto>>, parameters);

};

class PoiCmdRSADto : public oatpp::DTO {
    DTO_INIT(PoiCmdRSADto, DTO)
    DTO_FIELD(String, payload);
    DTO_FIELD(String, keyPath);
    DTO_FIELD(String, padding);
};

/////////////////////////////////////////////////////////////////////////////////////////////////////
// Runtime-agent executor command protocol (GAEA-823)
/////////////////////////////////////////////////////////////////////////////////////////////////////

class AgentExecutorAvailabilityDto : public oatpp::DTO {
    DTO_INIT(AgentExecutorAvailabilityDto, DTO)
    DTO_FIELD(Boolean, available);
    DTO_FIELD(String, reason);
};

class AgentExecutorCatalogItemDto : public oatpp::DTO {
    DTO_INIT(AgentExecutorCatalogItemDto, DTO)
    DTO_FIELD(String, executorId);
    DTO_FIELD(String, name);
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, agentInstanceId);
    DTO_FIELD(String, agentName);
    DTO_FIELD(String, agentNameI18n);
    DTO_FIELD(String, agentType);
    DTO_FIELD(String, actionKeyword);
    DTO_FIELD(Object<AgentExecutorAvailabilityDto>, availability);
    DTO_FIELD(String, invocationKind);
    DTO_FIELD(String, riskLevel);
    DTO_FIELD(String, contractRef);
    DTO_FIELD(String, contractDigest);
};

class AgentExecutorCatalogNodeDto : public oatpp::DTO {
    DTO_INIT(AgentExecutorCatalogNodeDto, DTO)
    DTO_FIELD(String, categoryId);
    DTO_FIELD(String, name);
    DTO_FIELD(Vector<Object<AgentExecutorCatalogItemDto>>, children);
};

class AgentExecutorCatalogDto : public oatpp::DTO {
    DTO_INIT(AgentExecutorCatalogDto, DTO)
    DTO_FIELD(String, catalogVersion);
    DTO_FIELD(String, etag);
    DTO_FIELD(String, view);
    DTO_FIELD(Vector<Object<AgentExecutorCatalogItemDto>>, executors);
    DTO_FIELD(Vector<Object<AgentExecutorCatalogNodeDto>>, nodes);
};

class AgentExecutorContractDto : public oatpp::DTO {
    DTO_INIT(AgentExecutorContractDto, DTO)
    DTO_FIELD(String, contractId);
    DTO_FIELD(String, contractDigest);
    DTO_FIELD(Int32, contractVersion);
    DTO_FIELD(String, executorId);
    DTO_FIELD(String, name);
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, agentInstanceId);
    DTO_FIELD(String, agentName);
    DTO_FIELD(String, agentNameI18n);
    DTO_FIELD(String, agentType);
    DTO_FIELD(String, actionKeyword);
    DTO_FIELD(String, dynKeyword);
    DTO_FIELD(Int32, dynMode);
    DTO_FIELD(Any, dispatch);
    DTO_FIELD(Any, invocation);
    DTO_FIELD(Any, paramSchema);
    DTO_FIELD(Any, requestSchema);
    DTO_FIELD(Any, executionSchema);
    DTO_FIELD(Any, resolvers);
    DTO_FIELD(Any, contractErrors);
    DTO_FIELD(Any, paramMapping);
    DTO_FIELD(Any, resourceBinding);
    DTO_FIELD(Vector<String>, preconditions);
    DTO_FIELD(Any, effects);
    DTO_FIELD(Any, successCriteria);
    DTO_FIELD(String, riskLevel);
    DTO_FIELD(Boolean, requiresApproval);
    DTO_FIELD(Any, source);
    DTO_FIELD(Boolean, runtimeSafe);
    DTO_FIELD(Any, entityReferences);
};

class AgentCommandErrorDto : public oatpp::DTO {
    DTO_INIT(AgentCommandErrorDto, DTO)
    DTO_FIELD(String, code);
    DTO_FIELD(String, message);
    DTO_FIELD(Vector<String>, path);
    DTO_FIELD(Any, details);
};

class AgentCommandDispatchPlanDto : public oatpp::DTO {
    DTO_INIT(AgentCommandDispatchPlanDto, DTO)
    DTO_FIELD(String, adapter);
    DTO_FIELD(String, engineEndpoint);
};

class RuntimeControlDto : public oatpp::DTO {
    DTO_INIT(RuntimeControlDto, DTO)
    DTO_FIELD(Any, data);
};

class AgentCommandDto : public oatpp::DTO {
    DTO_INIT(AgentCommandDto, DTO)
    DTO_FIELD(String, commandId);
    DTO_FIELD(String, taskGoalId);
    DTO_FIELD(String, executorId);
    DTO_FIELD(String, contractId);
    DTO_FIELD(String, contractDigest);
    DTO_FIELD(String, agentId);
    DTO_FIELD(Any, params);
    DTO_FIELD(Boolean, dryRun);
    DTO_FIELD(Any, approval);
    DTO_FIELD(String, traceId);
    DTO_FIELD(Any, runtimeContext);
};

class AgentCommandValidateReturnDto : public oatpp::DTO {
    DTO_INIT(AgentCommandValidateReturnDto, DTO)
    DTO_FIELD(Boolean, valid);
    DTO_FIELD(String, commandId);
    DTO_FIELD(String, contractId);
    DTO_FIELD(String, contractDigest);
    DTO_FIELD(Any, requestParams);
    DTO_FIELD(Any, resolvedParams);
    DTO_FIELD(Any, executionParams);
    DTO_FIELD(Any, normalizedParams);
    DTO_FIELD(Any, orderedParams);
    DTO_FIELD(Object<AgentCommandDispatchPlanDto>, dispatchPlan);
    DTO_FIELD(Vector<Object<AgentCommandErrorDto>>, errors);
};

class AgentCommandStatusDto : public oatpp::DTO {
    DTO_INIT(AgentCommandStatusDto, DTO)
    DTO_FIELD(Boolean, accepted);
    DTO_FIELD(String, commandId);
    DTO_FIELD(String, taskGoalId);
    DTO_FIELD(String, executorId);
    DTO_FIELD(String, contractId);
    DTO_FIELD(String, contractDigest);
    DTO_FIELD(String, state);
    DTO_FIELD(String, message);
    DTO_FIELD(Any, executionEvidence);
    DTO_FIELD(Any, normalizedParams);
    DTO_FIELD(Any, requestParams);
    DTO_FIELD(Any, resolvedParams);
    DTO_FIELD(Any, executionParams);
    DTO_FIELD(Any, orderedParams);
    DTO_FIELD(Object<AgentCommandDispatchPlanDto>, dispatchPlan);
    DTO_FIELD(Vector<Object<AgentCommandErrorDto>>, errors);
};

class AgentCommandEventDto : public oatpp::DTO {
    DTO_INIT(AgentCommandEventDto, DTO)
    DTO_FIELD(String, commandId);
    DTO_FIELD(String, taskGoalId);
    DTO_FIELD(String, state);
    DTO_FIELD(String, timestamp);
    DTO_FIELD(String, reason);
    DTO_FIELD(Object<AgentCommandErrorDto>, error);
    DTO_FIELD(Any, evidence);
};

class AgentCommandEventsDto : public oatpp::DTO {
    DTO_INIT(AgentCommandEventsDto, DTO)
    DTO_FIELD(String, commandId);
    DTO_FIELD(Vector<Object<AgentCommandEventDto>>, events);
};

class AgentDtDto : public oatpp::DTO {
    DTO_INIT(AgentDtDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, type);
    DTO_FIELD(Float64, dt);
    DTO_FIELD(Int32, ncycles);
    DTO_FIELD(String, status);
};

class AgentsDtDto : public oatpp::DTO {
    DTO_INIT(AgentsDtDto, DTO)
    DTO_FIELD(Vector<Object<AgentDtDto>>, agentsdt);
};


class AgentSensingmeidaDto : public oatpp::DTO {
    DTO_INIT(AgentSensingmeidaDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, sensingmediaId);
    DTO_FIELD(Int32, requestCode);
    DTO_FIELD(Int32, requestRes);
};

class ScriptVersionDto : public oatpp::DTO {
    DTO_INIT(ScriptVersionDto, DTO)
    DTO_FIELD(Int32, versionCode);
};


class ScriptContentDto : public oatpp::DTO {
    DTO_INIT(ScriptContentDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, scriptId);
    DTO_FIELD(Boolean, scriptActivated);
    //DTO_FIELD(Int32, scriptRunningPlan);
    DTO_FIELD(Vector<String>, scriptContent);
};

class ScriptDebugDto : public oatpp::DTO {
    DTO_INIT(ScriptDebugDto, DTO)
    DTO_FIELD(Int32, scriptDebugPrintMode);
};

class coordinatesFreqDto : public oatpp::DTO {

    DTO_INIT(coordinatesFreqDto, DTO)
    DTO_FIELD(Float64, lng);
    DTO_FIELD(Float64, lat);
    DTO_FIELD(Float64, hgt);
    DTO_FIELD(Int32, ref);
    DTO_FIELD(Float64, loss);
    DTO_FIELD(Float64, gain);
    DTO_FIELD(Float64, powergained);
};


class AgentSensingmeidaReturnDto : public oatpp::DTO {
    DTO_INIT(AgentSensingmeidaReturnDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, sensingmediaId);
    DTO_FIELD(Int32, requestCode);
    DTO_FIELD(Int32, requestRes);
    DTO_FIELD(Float64, sensorCenterLng);
    DTO_FIELD(Float64, sensorCenterLat);
    DTO_FIELD(Float64, sensorCenterHgt);
    DTO_FIELD(Int32, sensorCenterRef);
    DTO_FIELD(Float64, sensorPitch);
    DTO_FIELD(Float64, sensorAzimuth);
    DTO_FIELD(Int32, res);
    DTO_FIELD(Vector<Object<coordinatesFreqDto>>, coordinateFreqs);
};

class EventsNumDto : public oatpp::DTO {

    DTO_INIT(EventsNumDto, DTO)
    DTO_FIELD(Int32, num);
};

class AgentActionMetricsDto : public oatpp::DTO {

    DTO_INIT(AgentActionMetricsDto, DTO)
    DTO_FIELD(Int64, serviceUptimeMs);

    DTO_FIELD(Int64, actionInputTotal);
    DTO_FIELD(Int64, actionProcessedTotal);
    DTO_FIELD(Int64, actionOverwriteTotal);
    DTO_FIELD(Int64, actionEstimatedDroppedTotal);
    DTO_FIELD(Int64, actionEstimatedInflightTotal);

    DTO_FIELD(Int64, actionPendingAgents);
    DTO_FIELD(Int64, actionCachedLatestAgents);

    DTO_FIELD(Float64, actionInputAvgHz);
    DTO_FIELD(Float64, actionProcessedAvgHz);

    DTO_FIELD(Int64, actionLastInputAgeMs);
    DTO_FIELD(Int64, actionLastProcessedAgeMs);
    DTO_FIELD(Boolean, processCtrlBusy);

    DTO_FIELD(Boolean, envServiceConnected);
    DTO_FIELD(Boolean, envOverviewOk);
    DTO_FIELD(String, envErrorMessage);
    DTO_FIELD(Int64, envWeatherCustomAreaCount);
    DTO_FIELD(Int64, envBuildingFeatureCount);
    DTO_FIELD(Int64, envBuildingAreaCount);
};


class ChildAgentDto : public oatpp::DTO {

    DTO_INIT(ChildAgentDto, DTO)
    DTO_FIELD(String, childagentId);
    DTO_FIELD(String, childName);
    DTO_FIELD(String, childDesc);
};

class AttachAgentDto : public oatpp::DTO {

    DTO_INIT(AttachAgentDto, DTO)
    DTO_FIELD(String, parentagentId);
    DTO_FIELD(String, parentName);
    DTO_FIELD(String, parentDesc);
    DTO_FIELD(Vector<Object<ChildAgentDto>>, attachchilds);
};

class AttachAgentsDto : public oatpp::DTO {

    DTO_INIT(AttachAgentsDto, DTO)
    DTO_FIELD(Vector<Object<AttachAgentDto>>, attachagents);
};

///////////////////////////////////////////////////////////////////////////
class AgentQueryRunningDto : public oatpp::DTO {

    DTO_INIT(AgentQueryRunningDto, DTO)
    DTO_FIELD(Vector<String>, agentsId);
};
///////////////////////////////////////////////////////////////////////////
class AgentSensingMediaStatusDto : public oatpp::DTO {

    DTO_INIT(AgentSensingMediaStatusDto, DTO)
    DTO_FIELD(String, sensingMediaId);
    DTO_FIELD(String, sensingMediaFieldId);
    DTO_FIELD(String, sensingMediaFieldKey);
    DTO_FIELD(String, sensingMediaModsig);
};


class AgentStatusDto : public oatpp::DTO {

    DTO_INIT(AgentStatusDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, agentKey);
    DTO_FIELD(String, agentStatus);
    DTO_FIELD(String, agentError);
    DTO_FIELD(Vector<Object<AgentSensingMediaStatusDto>>, agentsSeningMediasStatus);
};

class AgentQueryStatusDto : public oatpp::DTO {

    DTO_INIT(AgentQueryStatusDto, DTO)
    DTO_FIELD(Vector<Object<AgentStatusDto>>, agentsStatus);
};
///////////////////////////////////////////////////////////////////////////

class SeningMediaQueryItemReturnDto : public oatpp::DTO {

    DTO_INIT(SeningMediaQueryItemReturnDto, DTO)
    DTO_FIELD(String, seningMediaId);
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, sensingMediaFieldId);
    DTO_FIELD(String, sensingMediaFieldKey);
    DTO_FIELD(String, sensingMediaModsig);
    DTO_FIELD(String, errorreason);
};

class SeningMediaQueryStatusReturnDto : public oatpp::DTO {

    DTO_INIT(SeningMediaQueryStatusReturnDto, DTO)
    DTO_FIELD(Vector<Object<SeningMediaQueryItemReturnDto>>, seningMediaQueryRet);
};


class SeningMediaQueryStatusDto : public oatpp::DTO {

    DTO_INIT(SeningMediaQueryStatusDto, DTO)
    DTO_FIELD(Vector<String>, seningMediaIds);
};


class EventsPageQueryDto : public oatpp::DTO {

    DTO_INIT(EventsPageQueryDto, DTO)
    DTO_FIELD(Int32, pageNum);
    DTO_FIELD(Int32, agentsPerPage );
};


class EventsPageQueryReturnDto : public oatpp::DTO {

    DTO_INIT(EventsPageQueryReturnDto, DTO)
    DTO_FIELD(Vector<Object<Runtime_timelines_Dto>>, timelines);
};

class WeatherCustomDto : public oatpp::DTO {
    DTO_INIT(WeatherCustomDto, DTO)
    DTO_FIELD(String, areaId);
    DTO_FIELD(String, modelJson);
};

class WeatherCustomReturnDto : public oatpp::DTO {
    DTO_INIT(WeatherCustomReturnDto, DTO)
    DTO_FIELD(Boolean, ok);
    DTO_FIELD(String, areaId);
    DTO_FIELD(String, errorMessage);
};

class BuildingCustomDto : public oatpp::DTO {
    DTO_INIT(BuildingCustomDto, DTO)
    DTO_FIELD(String, areaId);
    DTO_FIELD(String, geoJson);
};

class BuildingCustomReturnDto : public oatpp::DTO {
    DTO_INIT(BuildingCustomReturnDto, DTO)
    DTO_FIELD(Boolean, ok);
    DTO_FIELD(String, areaId);
    DTO_FIELD(String, errorMessage);
};

class HgtImportDto : public oatpp::DTO {
    DTO_INIT(HgtImportDto, DTO)
    DTO_FIELD(String, path);
    DTO_FIELD(Vector<String>, paths);
};

class HgtImportReturnDto : public oatpp::DTO {
    DTO_INIT(HgtImportReturnDto, DTO)
    DTO_FIELD(Boolean, ok);
    DTO_FIELD(Boolean, partial);
    DTO_FIELD(Int32, attemptedCount);
    DTO_FIELD(Int32, importedCount);
    DTO_FIELD(Int32, errorCount);
    DTO_FIELD(String, errorMessage);
    DTO_FIELD(String, resultJson);
};

class HgtRemoveDto : public oatpp::DTO {
    DTO_INIT(HgtRemoveDto, DTO)
    DTO_FIELD(String, path);
    DTO_FIELD(String, tile);
    DTO_FIELD(Float64, latitude);
    DTO_FIELD(Float64, longitude);
};

class HgtRemoveReturnDto : public oatpp::DTO {
    DTO_INIT(HgtRemoveReturnDto, DTO)
    DTO_FIELD(Boolean, ok);
    DTO_FIELD(Boolean, removed);
    DTO_FIELD(String, tile);
    DTO_FIELD(String, errorMessage);
    DTO_FIELD(String, resultJson);
};

class HgtQueryDto : public oatpp::DTO {
    DTO_INIT(HgtQueryDto, DTO)
    DTO_FIELD(Float64, latitude);
    DTO_FIELD(Float64, longitude);
};

class HgtQueryReturnDto : public oatpp::DTO {
    DTO_INIT(HgtQueryReturnDto, DTO)
    DTO_FIELD(Boolean, ok);
    DTO_FIELD(Float64, height);
    DTO_FIELD(String, tile);
    DTO_FIELD(String, errorMessage);
    DTO_FIELD(String, resultJson);
};

class HgtFileDto : public oatpp::DTO {
    DTO_INIT(HgtFileDto, DTO)
    DTO_FIELD(String, tile);
    DTO_FIELD(String, path);
    DTO_FIELD(String, fileName);
    DTO_FIELD(String, status);
    DTO_FIELD(Boolean, loaded);
    DTO_FIELD(Int32, southLat);
    DTO_FIELD(Int32, westLon);
    DTO_FIELD(Int32, samples);
    DTO_FIELD(Int64, sizeBytes);
    DTO_FIELD(Float64, bboxSouth);
    DTO_FIELD(Float64, bboxWest);
    DTO_FIELD(Float64, bboxNorth);
    DTO_FIELD(Float64, bboxEast);
};

class HgtListReturnDto : public oatpp::DTO {
    DTO_INIT(HgtListReturnDto, DTO)
    DTO_FIELD(Boolean, ok);
    DTO_FIELD(String, mountPath);
    DTO_FIELD(String, fixedMountPath);
    DTO_FIELD(Int32, allCount);
    DTO_FIELD(Int32, loadedCount);
    DTO_FIELD(Int32, activeCount);
    DTO_FIELD(Int32, maxLoadedCount);
    DTO_FIELD(Boolean, envServiceConnected);
    DTO_FIELD(Boolean, loadedStateAvailable);
    DTO_FIELD(Vector<Object<HgtFileDto>>, allHgtFiles);
    DTO_FIELD(Vector<Object<HgtFileDto>>, loadedHgtFiles);
    DTO_FIELD(String, errorMessage);
    DTO_FIELD(String, resultJson);
};

/////////////////////////////////////////////////////////////////////////////////////////////////////
//  Runtime Agent HTTP Endpoints (新增) — 为 runtime-agent 提供实时 agent 状态和事件
/////////////////////////////////////////////////////////////////////////////////////////////////////

class AgentRuntimePositionDto : public oatpp::DTO {
    DTO_INIT(AgentRuntimePositionDto, DTO)
    DTO_FIELD(Float64, lon);
    DTO_FIELD(Float64, lat);
    DTO_FIELD(Float64, alt);
    DTO_FIELD(Int32, ref);
};

class AgentRuntimeAttitudeDto : public oatpp::DTO {
    DTO_INIT(AgentRuntimeAttitudeDto, DTO)
    DTO_FIELD(Float64, roll);
    DTO_FIELD(Float64, pitch);
    DTO_FIELD(Float64, yaw);
};

class AgentRuntimeStateItemDto : public oatpp::DTO {
    DTO_INIT(AgentRuntimeStateItemDto, DTO)
    DTO_FIELD(String, agentId);
    DTO_FIELD(String, agentKey);
    DTO_FIELD(String, agentLabel);
    DTO_FIELD(String, iffcode);
    DTO_FIELD(Object<AgentRuntimePositionDto>, position);
    DTO_FIELD(Object<AgentRuntimeAttitudeDto>, attitude);
    DTO_FIELD(Float64, speed);
    DTO_FIELD(Int32, ncycles);
    DTO_FIELD(String, status);
    DTO_FIELD(String, mode);
    DTO_FIELD(String, entityRevision);
    DTO_FIELD(Boolean, ewSuppressed);
    DTO_FIELD(String, radarScanState);
    DTO_FIELD(String, suppressionSourceAgentId);
    DTO_FIELD(String, effectState);
    DTO_FIELD(String, effectSourceAgentId);
    DTO_FIELD(String, effectReason);
};

class AgentRuntimeStateListDto : public oatpp::DTO {
    DTO_INIT(AgentRuntimeStateListDto, DTO)
    DTO_FIELD(Vector<Object<AgentRuntimeStateItemDto>>, agents);
};

class AgentRuntimeEventItemDto : public oatpp::DTO {
    DTO_INIT(AgentRuntimeEventItemDto, DTO)
    DTO_FIELD(String, eventId);
    DTO_FIELD(String, type);
    DTO_FIELD(Float64, timestamp);
    DTO_FIELD(String, sourceAgentId);
    DTO_FIELD(String, targetAgentId);
    DTO_FIELD(String, description);
};

class AgentRuntimeEventListDto : public oatpp::DTO {
    DTO_INIT(AgentRuntimeEventListDto, DTO)
    DTO_FIELD(Vector<Object<AgentRuntimeEventItemDto>>, events);
    DTO_FIELD(Boolean, hasMore);
    DTO_FIELD(Float64, nextStartTime);
};


#include OATPP_CODEGEN_END(DTO)

enum E_DATA_TYPE
{
    E_DATA_TYPE_NULL,
    E_DATA_TYPE_AGENT,
    E_DATA_TYPE_RUNTIME_PREPARE,
    E_DATA_TYPE_EXPERIMENTCONFIG,
    E_DATA_TYPE_EXPERIMENTSTART,
    E_DATA_TYPE_DOCTRINESCONFIG,
    E_DATA_TYPE_FORMATIONS,
    E_DATA_TYPE_RUNNINGSPEED,
    E_DATA_TYPE_PROCESSCTRL,
    E_DATA_TYPE_STEPINTERVALCTRL,
    E_DATA_TYPE_POICMD,
    E_DATA_TYPE_ACTIONCMD,
    E_DATA_TYPE_SWITCHTRANS,
    E_DATA_TYPE_SELECTTRANSTARGET,
    E_DATA_TYPE_REQUESTAGENTSENSING,
    E_DATA_TYPE_UPDATESCRIPTCONTENT,
};
typedef std::function<bool (E_DATA_TYPE, const QJsonObject &)> http_receive_callback;


#endif /* AGENTDTO_H_ */
