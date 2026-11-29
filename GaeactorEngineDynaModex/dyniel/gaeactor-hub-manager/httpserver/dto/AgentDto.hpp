#ifndef AGENTDTO_H_
#define AGENTDTO_H_
#include <functional>
#include <QJsonObject>
#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

/////////////////////////////////////////////////////////////////////////////////////////////////////
class aidinfoItemDto : public oatpp::DTO {

    DTO_INIT(aidinfoItemDto, DTO)
    DTO_FIELD(String, agnt_aid);
    DTO_FIELD(String, agnt_bid);
    DTO_FIELD(String, modsig);
    DTO_FIELD(String, fldmd_id);
    DTO_FIELD(Int32, frq_mnv);
    DTO_FIELD(Int32, frq_sdv);
    DTO_FIELD(Int32, frq_dst);
    DTO_FIELD(Int32, frq_scl);
    DTO_FIELD(Int32, frq_usg);
    DTO_FIELD(Float64, pwr0_watts);
    DTO_FIELD(Int32, ppgt_mdl);
    DTO_FIELD(Float64, alon);
    DTO_FIELD(Float64, alat);
    DTO_FIELD(Float64, ahgt);
    DTO_FIELD(Int32, aref);
    DTO_FIELD(Float64, blon);
    DTO_FIELD(Float64, blat);
    DTO_FIELD(Float64, bhgt);
    DTO_FIELD(Int32, bref);
    DTO_FIELD(Float64, distab);
    DTO_FIELD(String, timestamp);
    DTO_FIELD(Boolean, bvalid);
};

class modsigaidItemDto : public oatpp::DTO {

    DTO_INIT(modsigaidItemDto, DTO)
    DTO_FIELD(String, modsig);
    DTO_FIELD(String, bidmodsighkey);
    DTO_FIELD(Vector<Object<aidinfoItemDto>>, aidinfos);
};

class sensingInfoDto : public oatpp::DTO {

    DTO_INIT(sensingInfoDto, DTO)
    DTO_FIELD(String, bid);
    DTO_FIELD(Vector<Object<modsigaidItemDto>>, modsigaids);
};


class sensingInfosDto : public oatpp::DTO {

    DTO_INIT(sensingInfosDto, DTO)
    DTO_FIELD(Vector<Object<sensingInfoDto>>, sensingInfos);
};

class SensingQueryRunningDto : public oatpp::DTO {

    DTO_INIT(SensingQueryRunningDto, DTO)
    DTO_FIELD(Vector<String>, agentsId);
};


class AgentAttachInfoDto : public oatpp::DTO {

    DTO_INIT(AgentAttachInfoDto, DTO)
    DTO_FIELD(String, agentlabel);
    DTO_FIELD(Vector<String>, attachagentids);
};


class AgentAttachInfosDto : public oatpp::DTO {

    DTO_INIT(AgentAttachInfosDto, DTO)
    DTO_FIELD(String, parentagentid);
    DTO_FIELD(Vector<Object<AgentAttachInfoDto>>, agentattachinfos);
};


class AgentAttachParentInfosDto : public oatpp::DTO {

    DTO_INIT(AgentAttachParentInfosDto, DTO)
    DTO_FIELD(Vector<Object<AgentAttachInfosDto>>, parentagentattachinfos);
};


class AgentRelationItemInfo : public oatpp::DTO {

    DTO_INIT(AgentRelationItemInfo, DTO)
    DTO_FIELD(String, agentid);
    DTO_FIELD(String, relationtype);
};


class AgentRelationInfo : public oatpp::DTO {

    DTO_INIT(AgentRelationInfo, DTO)
    DTO_FIELD(String, agentid);
    DTO_FIELD(Vector<Object<AgentRelationItemInfo>>, agentrelations);
};


class AgentsRelationInfo : public oatpp::DTO {

    DTO_INIT(AgentsRelationInfo, DTO)
    DTO_FIELD(Vector<Object<AgentRelationInfo>>, agentsrelationinfos);
};

class AgentAttachQueryRunningDto : public oatpp::DTO {

    DTO_INIT(AgentAttachQueryRunningDto, DTO)
    DTO_FIELD(Vector<String>, agentsId);
    DTO_FIELD(Vector<String>, agentLabels);
};


class TargetQueryRunningDto : public oatpp::DTO {

    DTO_INIT(TargetQueryRunningDto, DTO)
    DTO_FIELD(Vector<String>, targetsId);
};

class ModsigQueryRunningDto : public oatpp::DTO {

    DTO_INIT(ModsigQueryRunningDto, DTO)
    DTO_FIELD(Vector<String>, modsigsId);
};


class TargetModsigQueryRunningItemDto : public oatpp::DTO {

    DTO_INIT(TargetModsigQueryRunningItemDto, DTO)
    DTO_FIELD(String, targetId);
    DTO_FIELD(String, modsigId);
};


class TargetModsigQueryRunningDto : public oatpp::DTO {

    DTO_INIT(TargetModsigQueryRunningDto, DTO)
    DTO_FIELD(Vector<Object<TargetModsigQueryRunningItemDto>>, targetModsigsId);
};



class TargetModsigHandleAgentItemDto : public oatpp::DTO {

    DTO_INIT(TargetModsigHandleAgentItemDto, DTO)
    DTO_FIELD(String, targetId);
    DTO_FIELD(String, modsigId);
    DTO_FIELD(Vector<String>, handleagentsId);
};


class TargetModsigHandleAgentsDto : public oatpp::DTO {

    DTO_INIT(TargetModsigHandleAgentsDto, DTO)
    DTO_FIELD(Vector<Object<TargetModsigHandleAgentItemDto>>, TargetModsigHandleAgents);
};

class TargetModsigHandleAgentItemReturnDto : public oatpp::DTO {

    DTO_INIT(TargetModsigHandleAgentItemReturnDto, DTO)
    DTO_FIELD(String, targetId);
    DTO_FIELD(String, modsigId);
    DTO_FIELD(Boolean, status);
};


class TargetModsigHandleAgentsReturnDto : public oatpp::DTO {

    DTO_INIT(TargetModsigHandleAgentsReturnDto, DTO)
    DTO_FIELD(Vector<Object<TargetModsigHandleAgentItemReturnDto>>, TargetModsigHandleAgents);
};

class HandleAgentsItemDto : public oatpp::DTO {

    DTO_INIT(HandleAgentsItemDto, DTO)
    DTO_FIELD(String, handleId);
    DTO_FIELD(String, targetId);
    DTO_FIELD(Vector<String>, handleagentsId);
};


class HandleAgentsDto : public oatpp::DTO {

    DTO_INIT(HandleAgentsDto, DTO)
    DTO_FIELD(Vector<Object<HandleAgentsItemDto>>, handleagentids);
};


class HandleAgentsItemReturnDto : public oatpp::DTO {

    DTO_INIT(HandleAgentsItemReturnDto, DTO)
    DTO_FIELD(String, handleId);
    DTO_FIELD(String, targetId);
    DTO_FIELD(Boolean, status);
};


class HandleAgentsReturnDto : public oatpp::DTO {

    DTO_INIT(HandleAgentsReturnDto, DTO)
    DTO_FIELD(Vector<Object<HandleAgentsItemReturnDto>>, handleagentids);
};


class RunningModeSetttingsDto : public oatpp::DTO {

    DTO_INIT(RunningModeSetttingsDto, DTO)
    DTO_FIELD(Boolean, transposdata);
    DTO_FIELD(Boolean, transposdatapoi);
    DTO_FIELD(Boolean, transsensordata);
    DTO_FIELD(Boolean, transeventdata);
    DTO_FIELD(Boolean, transsmdinfodata);
    DTO_FIELD(Boolean, recordrecivedata);

    DTO_FIELD(Boolean, recordreviewdata);
    DTO_FIELD(Boolean, recordhdf5data);
    DTO_FIELD(Boolean, recordhdf5data_userdef);
    DTO_FIELD(Boolean, recordhdf5data_intervalvar);
    DTO_FIELD(Boolean, recordhdf5data_agentpos);
    DTO_FIELD(Boolean, recordsqlitedata);

    DTO_FIELD(Boolean, createbyruntimedata);
    DTO_FIELD(Boolean, experimentautostart);
    DTO_FIELD(Boolean, dealupdateevent);
    DTO_FIELD(Boolean, dealsensingfilter);
    DTO_FIELD(Boolean, dealattachfilter);
    DTO_FIELD(Boolean, dealattachgenerate);
    DTO_FIELD(Boolean, dealeventorder);
    DTO_FIELD(Boolean, generatesensebysweep);
    DTO_FIELD(Boolean, hightriplespeed);
    DTO_FIELD(Boolean, clearoldsensingforce);
    DTO_FIELD(Boolean, debuginfo);
    DTO_FIELD(Boolean, filtertarget);
    DTO_FIELD(Boolean, echogeneretedirect);
    DTO_FIELD(Boolean, runningparallel);
    DTO_FIELD(Boolean, mode939);
};

class simulationCtrlDto : public oatpp::DTO {

    DTO_INIT(simulationCtrlDto, DTO)
    DTO_FIELD(String, ctrltype);
    DTO_FIELD(String, ctrlparam);
    DTO_FIELD(String, simid);
};
/////////////////////////////////////////////////////////////////////////////////////////

class simulationReviewRangeDto : public oatpp::DTO {

    DTO_INIT(simulationReviewRangeDto, DTO)
//    DTO_FIELD(String, timestamp_min);
//    DTO_FIELD(String, timestamp_max);
//    DTO_FIELD(String, time_min);
//    DTO_FIELD(String, time_max);
    DTO_FIELD(String, timestamp_review_min);
    DTO_FIELD(String, time_review_min);
    DTO_FIELD(String, timestamp_review_max);
    DTO_FIELD(String, time_review_max);
    DTO_FIELD(String, timestamp_review_cur);
    DTO_FIELD(String, time_review_cur);
    DTO_FIELD(String, simname);
};

class simulationReviewDataDto : public oatpp::DTO {

    DTO_INIT(simulationReviewDataDto, DTO)
    DTO_FIELD(String, reviewdata);
    DTO_FIELD(String, operate);
};

class recordCtrlDto : public oatpp::DTO {

    DTO_INIT(recordCtrlDto, DTO)
    DTO_FIELD(Boolean, ctrl);
};

class simulationReviewItemDto : public oatpp::DTO {

    DTO_INIT(simulationReviewItemDto, DTO)
    DTO_FIELD(String, reviewdata);
    DTO_FIELD(UInt64, size);
    DTO_FIELD(String, date);
    DTO_FIELD(String, simid);
    DTO_FIELD(String, simname);
    DTO_FIELD(String, titlename);
    DTO_FIELD(Int64, iTimeStampStart);
    DTO_FIELD(Int64, iTimeStampEnd);
    DTO_FIELD(String, iTimeStampStartStr);
    DTO_FIELD(String, iTimeStampEndStr);
    DTO_FIELD(String, iTimeStampStr);
    DTO_FIELD(UInt64, iValidDataTotalLen);
    DTO_FIELD(UInt64, iFrames);
};

class simulationReviewReturnDto : public oatpp::DTO {

    DTO_INIT(simulationReviewReturnDto, DTO)
    DTO_FIELD(Vector<Object<simulationReviewItemDto>>, reviewdatas);
};

/////////////////////////////////////////////////////////////////////////////////////////

class simparamDto : public oatpp::DTO {

    DTO_INIT(simparamDto, DTO)
    DTO_FIELD(Int32, step_interval);
    DTO_FIELD(Float64, step_dt);
    DTO_FIELD(Float64, step_freq);
    DTO_FIELD(Float64, step_speed);
    DTO_FIELD(Int32, one_second_sim_step_second);
    DTO_FIELD(Float64, review_speed);
    DTO_FIELD(String, review_status);
};

class simulationCtrlReturnDto : public oatpp::DTO {

    DTO_INIT(simulationCtrlReturnDto, DTO)
    DTO_FIELD(String, ctrltype);
    DTO_FIELD(String, ctrlparam);
    DTO_FIELD(String, ctrlparam_status);
};

class groupStatusReturnDto : public oatpp::DTO {

    DTO_INIT(groupStatusReturnDto, DTO)
    DTO_FIELD(String, status);
    DTO_FIELD(Vector<String>, moudleready);
    DTO_FIELD(Vector<String>, moudleunready);
};

class logDirReturnDto : public oatpp::DTO {

    DTO_INIT(logDirReturnDto, DTO)
    DTO_FIELD(String, rootdir);
    DTO_FIELD(String, reviewsig);
    DTO_FIELD(Vector<String>, subdirs);
};



class HandleQueryRunningItmeDto : public oatpp::DTO {

    DTO_INIT(HandleQueryRunningItmeDto, DTO)
    DTO_FIELD(String, targetId);
    DTO_FIELD(String, handleId);
};

class HandleQueryRunningDto : public oatpp::DTO {

    DTO_INIT(HandleQueryRunningDto, DTO)
    DTO_FIELD(Vector<Object<HandleQueryRunningItmeDto>>, handlesId);
};

class ClearHandleAgentsDto : public oatpp::DTO {

    DTO_INIT(ClearHandleAgentsDto, DTO)
    DTO_FIELD(Vector<Object<HandleQueryRunningItmeDto>>, handleIds);
};


class modsighandleItemDto : public oatpp::DTO {

    DTO_INIT(modsighandleItemDto, DTO)
    DTO_FIELD(String, target_index);
    DTO_FIELD(String, sensor_modsig_id);
    DTO_FIELD(String, sensor_route_id);
    DTO_FIELD(String, agent_bid);
    DTO_FIELD(Float64, rt_target_lon);
    DTO_FIELD(Float64, rt_target_lat);
    DTO_FIELD(Float64, rt_target_hgt);
    DTO_FIELD(Float64, rt_target_sim_timestamp);
    DTO_FIELD(Int32, rt_target_ref);
    DTO_FIELD(Int32, lifespan_ms);
    DTO_FIELD(String, update_timestamp);
    DTO_FIELD(Boolean, bvalid);
    DTO_FIELD(String, handling_agnt_ids_hash_key);
    DTO_FIELD(String, iffcode);
    DTO_FIELD(String, biffcode);
    DTO_FIELD(Vector<String>, clusterCodes);
};

class targetmodsigInfoDto : public oatpp::DTO {

    DTO_INIT(targetmodsigInfoDto, DTO)
    DTO_FIELD(String, modsigid);
    DTO_FIELD(Object<modsighandleItemDto>, modsighandle);
};

class targetInfoDto : public oatpp::DTO {

    DTO_INIT(targetInfoDto, DTO)
    DTO_FIELD(String, targetId);
    DTO_FIELD(Vector<Object<targetmodsigInfoDto>>, targetmodsighandles);
};


class targetInfosDto : public oatpp::DTO {

    DTO_INIT(targetInfosDto, DTO)
    DTO_FIELD(Vector<Object<targetInfoDto>>, targetInfos);
};



class modsigtargetInfoDto : public oatpp::DTO {

    DTO_INIT(modsigtargetInfoDto, DTO)
    DTO_FIELD(String, targetId);
    DTO_FIELD(Object<modsighandleItemDto>, modsighandle);
};

class modsigInfoDto : public oatpp::DTO {

    DTO_INIT(modsigInfoDto, DTO)
    DTO_FIELD(String, modsigid);
    DTO_FIELD(Vector<Object<modsigtargetInfoDto>>, modsigtargethandles);
};


class modsigInfosDto : public oatpp::DTO {

    DTO_INIT(modsigInfosDto, DTO)
    DTO_FIELD(Vector<Object<modsigInfoDto>>, modsigInfos);
};

class handleInfoDetectDto : public oatpp::DTO {

    DTO_INIT(handleInfoDetectDto, DTO)
    DTO_FIELD(String, detect_agent_id);
    DTO_FIELD(Boolean, bvalid);
};

class handleInfoAccessDto : public oatpp::DTO {

    DTO_INIT(handleInfoAccessDto, DTO)
    DTO_FIELD(String, plugin);
    DTO_FIELD(Vector<String>, evidences_in_support);
    DTO_FIELD(Int32, threatstatus);
};

class handleInfoDto : public oatpp::DTO {

    DTO_INIT(handleInfoDto, DTO)
    DTO_FIELD(String, handleId);
    DTO_FIELD(String, targetId);
    DTO_FIELD(String, iffcode);
    DTO_FIELD(String, biffcode);
    DTO_FIELD(String, threatstatus);
    DTO_FIELD(Float64, rt_target_lon_);
    DTO_FIELD(Float64, rt_target_lat_);
    DTO_FIELD(Float64, rt_target_hgt_);
    DTO_FIELD(Int32, rt_target_ref_);
    DTO_FIELD(Float64, rt_target_sim_timestamp);
    DTO_FIELD(Float64, speed);
    DTO_FIELD(Float64, roll);
    DTO_FIELD(Float64, pitch);
    DTO_FIELD(Float64, azimuth);
    DTO_FIELD(Vector<String>, clusterCodes);
    DTO_FIELD(Vector<String>, handleagentids);
    DTO_FIELD(Vector<Object<handleInfoDetectDto>>, detect_agents);
    DTO_FIELD(Vector<Object<handleInfoAccessDto>>, detect_assesses);
    DTO_FIELD(Boolean, bvalid);
};


class handleInfosDto : public oatpp::DTO {

    DTO_INIT(handleInfosDto, DTO)
    DTO_FIELD(Vector<Object<handleInfoDto>>, handleInfos);
};

class plugininstaceDto : public oatpp::DTO {

    DTO_INIT(plugininstaceDto, DTO)
    DTO_FIELD(String, pluginname);
    DTO_FIELD(String, pluginfilepath);
    DTO_FIELD(String, pluginsettings);
};
class pluginsItemDto : public oatpp::DTO {

    DTO_INIT(pluginsItemDto, DTO)
    DTO_FIELD(String, plugintype);
    DTO_FIELD(Vector<Object<plugininstaceDto>>, plugininstances);
};

class pluginsDto : public oatpp::DTO {

    DTO_INIT(pluginsDto, DTO)
    DTO_FIELD(Vector<Object<pluginsItemDto>>, plugins);
};

///////////////////////////////////////////////////////////////////////////////////////////////////

class Agent_i18nLabels_Dto : public oatpp::DTO {

    DTO_INIT(Agent_i18nLabels_Dto, DTO)
    DTO_FIELD(String, uuid);
    DTO_FIELD(String, transtgt);
};

class Agent_vardefs_varschema_Dto : public oatpp::DTO {

    DTO_INIT(Agent_vardefs_varschema_Dto, DTO)

};
class Agent_vardefs_vardecorator_Dto : public oatpp::DTO {

    DTO_INIT(Agent_vardefs_vardecorator_Dto, DTO)

};

class AxnViewDetails_Dto : public oatpp::DTO {

    DTO_INIT(AxnViewDetails_Dto, DTO)
    DTO_FIELD(String, axnViewName);
    DTO_FIELD(String, axnViewKeyword);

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


class Agent_axns_return_Dto : public oatpp::DTO {

    DTO_INIT(Agent_axns_return_Dto, DTO)
    DTO_FIELD(Object<Agent_axns_Dto>, script);
    DTO_FIELD(Boolean, checkstatus);
    DTO_FIELD(Vector<String>, errors);
};

class Agent_oodas_Dto : public oatpp::DTO {

    DTO_INIT(Agent_oodas_Dto, DTO)
    DTO_FIELD(String, scriptId);
    DTO_FIELD(Int32, scriptLang);
    DTO_FIELD(Int32, oodaVersion);
    DTO_FIELD(Boolean, oodaActivated);
    DTO_FIELD(Int32, oodaUsageFilter);
    DTO_FIELD(Vector<String>, oodaScript);
};

class Agent_oodas_return_Dto : public oatpp::DTO {

    DTO_INIT(Agent_oodas_return_Dto, DTO)
    DTO_FIELD(Object<Agent_oodas_Dto>, script);
    DTO_FIELD(Boolean, checkstatus);
    DTO_FIELD(Vector<String>, errors);
};
///////////////////////////////////////////////////////////////////////////////////////////////////

class GeoJson_linestring_id_Dto : public oatpp::DTO {

    DTO_INIT(GeoJson_linestring_id_Dto, DTO)
    DTO_FIELD(String, agentid);
    DTO_FIELD(Int32, routeid);
};

class GeoJson_linestring_properties_Dto : public oatpp::DTO {

    DTO_INIT(GeoJson_linestring_properties_Dto, DTO)
    DTO_FIELD(Object<GeoJson_linestring_id_Dto>, agentrouteid);
    DTO_FIELD(String, color);
    DTO_FIELD(Float64, heightlimitdown);
    DTO_FIELD(Float64, heightlimitup);
};

class GeoJson_point_properties_Dto : public oatpp::DTO {

    DTO_INIT(GeoJson_point_properties_Dto, DTO)
    DTO_FIELD(Int32, pointid);
    DTO_FIELD(Float64, height);
    DTO_FIELD(String, color);
    DTO_FIELD(Vector<Object<GeoJson_linestring_id_Dto>>, agentrouteids);
};
///////////////////////////////////////////////////////////
class GeoJson_geometry_linestring_Dto : public oatpp::DTO {

    DTO_INIT(GeoJson_geometry_linestring_Dto, DTO)
    DTO_FIELD(String, type);
    DTO_FIELD(Vector<Vector<Float64>>, coordinates);
};


class GeoJson_features_linstring_Dto : public oatpp::DTO {

    DTO_INIT(GeoJson_features_linstring_Dto, DTO)
    DTO_FIELD(String, type);
    DTO_FIELD(Object<GeoJson_linestring_properties_Dto>, properties);
    DTO_FIELD(Object<GeoJson_geometry_linestring_Dto>, geometry);
};
///////////////////////////////////////////////////////////
class GeoJson_geometry_point_Dto : public oatpp::DTO {

    DTO_INIT(GeoJson_geometry_point_Dto, DTO)
    DTO_FIELD(String, type);
    DTO_FIELD(Vector<Float64>, coordinates);
};

class GeoJson_features_point_Dto : public oatpp::DTO {

    DTO_INIT(GeoJson_features_point_Dto, DTO)
    DTO_FIELD(String, type);
    DTO_FIELD(Object<GeoJson_point_properties_Dto>, properties);
    DTO_FIELD(Object<GeoJson_geometry_point_Dto>, geometry);
};
///////////////////////////////////////////////////////////

class GeoJson_linestring_Dto : public oatpp::DTO {

    DTO_INIT(GeoJson_linestring_Dto, DTO)
    DTO_FIELD(String, type);
    DTO_FIELD(Int32, resolution);
    DTO_FIELD(Vector<Object<GeoJson_features_linstring_Dto>>, features);
};

class GeoJson_point_Dto : public oatpp::DTO {

    DTO_INIT(GeoJson_point_Dto, DTO)
    DTO_FIELD(String, type);
    DTO_FIELD(Int32, resolution);
    DTO_FIELD(Vector<Object<GeoJson_features_point_Dto>>, features);
};
///////////////////////////////////////////////////////////

class GeoJson_Return_Dto : public oatpp::DTO {

    DTO_INIT(GeoJson_Return_Dto, DTO)
    DTO_FIELD(Object<GeoJson_linestring_Dto>, routes);
    DTO_FIELD(Object<GeoJson_point_Dto>, points);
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
///////////////////////////////////////////////////////////////////////////////////////////////////

#include OATPP_CODEGEN_END(DTO)

enum E_DATA_TYPE
{
    E_DATA_TYPE_SIM_DATA,
    E_DATA_TYPE_SIM_CTRL,
    E_DATA_TYPE_RECORD_CTRL,
    E_DATA_TYPE_SIM_REVIEW_DATA,
    E_DATA_TYPE_SIM_REVIEW_CTRL,
};
typedef std::function<bool (E_DATA_TYPE, const QJsonObject &)> http_receive_callback;


#endif /* AGENTDTO_H_ */
