#ifndef INSTAGENTGLOBALS_H
#define INSTAGENTGLOBALS_H

#include <QString>
#include <QList>
#include <armadillo>
#include "instagent_export_globals.h"
#include <QJsonObject>

namespace iagnt {

typedef quint64 AgentIdType;
typedef QList<AgentIdType> AgentIdTypes;

typedef quint64 ScriptEngineIdType;

/**
 * @brief IFFCode
 * 敌我识别码, 设定了共同的敌我识别码后，实体之间就会天然构成同一个阵营(Side)
 */
typedef QByteArray IFFCode;

#define IFFCODE_OFFSET (58)

//IFFCODE 所在位 为 1，其余位为0
#define IFFCODE_RES_MASK (63 << IFFCODE_OFFSET)

//IFFCODE 所在位 为 0，其余位为 1
#define IFFCODE_RES_MASK_NEGATIVE (~IFFCODE_RES_MASK)

#define GET_IFFCODE(MODSIG) ((int)((((MODSIG)&IFFCODE_RES_MASK) >> H3_RES_OFFSET)))

#define SET_IFFCODE(MODSIG, IFFCODE) (MODSIG) = (((MODSIG)&IFFCODE_RES_MASK_NEGATIVE) | (((uint64_t)(IFFCODE)) << IFFCODE_OFFSET))


typedef quint64 DataFusionedAgentIdType;
typedef QList<DataFusionedAgentIdType> DataFusionedAgentIdTypes;

enum InstagentIntelligentBoardTypes {

    InstagentIntelligentBoardByEMW = 0,   // 基于电磁波的情报板
    InstagentIntelligentBoardByVLT  = 1,  // 基于可见光的情报板
    InstagentIntelligentBoardBySNC  = 2   // 基于声波的情报板

};

enum InstagentWaypointEnums {

    instwp_key_lon   = 0,
    instwp_key_lat   = 1,
    instwp_key_hgt   = 2,
    instwp_key_ref   = 3,
    instwp_key_t     = 4,

    instwp_use_ext_t = 5,
    instwp_speed_t   = 6,
    instwp_roll_t    = 7,
    instwp_pitch_t   = 8,
    instwp_yaw_t     = 9,
    instwp_yawex_t   = 10

};

enum POSITION_FRAME {

    POSITION_FRAME_ABS_LLA = 0,
    POSITION_FRAME_REL_XYZ = 1

};

#define DELETELATER_PTR(_PTR) \
{\
        if(_PTR)\
    {\
            delete _PTR;\
            /*_PTR->deleteLater();*/\
            _PTR = nullptr;\
    }\
}


#define DELETE_PTR(_PTR) \
{\
        if(_PTR)\
    {\
            delete _PTR;\
            _PTR = nullptr;\
    }\
}



#define DELETELATER_CONTAINER_MAP(_CONTAINER) \
{\
        auto itor = _CONTAINER.begin();\
        while(itor != _CONTAINER.end())\
    {\
            if(itor.value())\
        {\
                delete itor.value();\
                /*itor.value()->deleteLater();*/\
        }\
            itor++;\
    }\
        _CONTAINER.clear();\
}


#define DELETELATER_CONTAINER_UNORDER_MAP(_CONTAINER) \
{\
        auto itor = _CONTAINER.begin();\
        while(itor != _CONTAINER.end())\
    {\
            if(itor->second)\
        {\
                delete itor->second;\
                /*itor->second->deleteLater();*/\
        }\
            itor++;\
    }\
        _CONTAINER.clear();\
}

#define DELETELATER_CONTAINER_LIST(_CONTAINER) \
{\
        auto itor = _CONTAINER.begin();\
        while(itor != _CONTAINER.end())\
    {\
            if(*itor)\
        {\
                delete (*itor);\
                /*(*itor)->deleteLater();*/\
        }\
            itor++;\
    }\
        _CONTAINER.clear();\
}



#define DECLARE_CONST_VARIABLE(VARIABLE_NAME)  const QString key_##VARIABLE_NAME = #VARIABLE_NAME;

struct INSTAGENT_EXPORT InstagentKeys {

    DECLARE_CONST_VARIABLE(agentKey)
    DECLARE_CONST_VARIABLE(agentDesc);
    DECLARE_CONST_VARIABLE(entitySignature);
    DECLARE_CONST_VARIABLE(agentId);
    DECLARE_CONST_VARIABLE(agentInstId);
    DECLARE_CONST_VARIABLE(agentKeyword);
    DECLARE_CONST_VARIABLE(agentOffsetKey);
    DECLARE_CONST_VARIABLE(asmKey);
    DECLARE_CONST_VARIABLE(agentPath);
    DECLARE_CONST_VARIABLE(agentType);
    DECLARE_CONST_VARIABLE(modelUrlSlim);
    DECLARE_CONST_VARIABLE(modelUrlFat);
    DECLARE_CONST_VARIABLE(modelUrlMedium);
    DECLARE_CONST_VARIABLE(modelUrlSymbols);
    DECLARE_CONST_VARIABLE(symbolSeries);
    DECLARE_CONST_VARIABLE(symbolName);
    DECLARE_CONST_VARIABLE(agentName);
    DECLARE_CONST_VARIABLE(agentNameI18n);
    //    DECLARE_CONST_VARIABLE(subagentInstances);

    DECLARE_CONST_VARIABLE(recoveryProperty);
    DECLARE_CONST_VARIABLE(fldmds);
    DECLARE_CONST_VARIABLE(stopCond);
    DECLARE_CONST_VARIABLE(freelanceable);
    DECLARE_CONST_VARIABLE(locatable);
    DECLARE_CONST_VARIABLE(navigatable);
    DECLARE_CONST_VARIABLE(missionable);

    DECLARE_CONST_VARIABLE(freelanceableDynamics);
    DECLARE_CONST_VARIABLE(locatableDynamics);
    DECLARE_CONST_VARIABLE(navigatableDynamics);
    DECLARE_CONST_VARIABLE(missionableDynamics);

    DECLARE_CONST_VARIABLE(initDynamics);
    DECLARE_CONST_VARIABLE(dynamicsPredictedNSteps);

    DECLARE_CONST_VARIABLE(operatable);
    DECLARE_CONST_VARIABLE(useIb);

    DECLARE_CONST_VARIABLE(subagents);

    DECLARE_CONST_VARIABLE(waypointsIndexActive);
    DECLARE_CONST_VARIABLE(waypoints);
    DECLARE_CONST_VARIABLE(varpool);
    DECLARE_CONST_VARIABLE(vardefs);
    DECLARE_CONST_VARIABLE(axns);
    DECLARE_CONST_VARIABLE(oodas);
    DECLARE_CONST_VARIABLE(bts);
    DECLARE_CONST_VARIABLE(agentsId);

    DECLARE_CONST_VARIABLE(pois);
    DECLARE_CONST_VARIABLE(fences);
    DECLARE_CONST_VARIABLE(tsmarks);

    DECLARE_CONST_VARIABLE(rSchedulers);

    DECLARE_CONST_VARIABLE(speed);
    DECLARE_CONST_VARIABLE(azimuth0);


};

struct INSTAGENT_EXPORT InstagentDynamicsKeys {

    DECLARE_CONST_VARIABLE(dynPluginName);
    DECLARE_CONST_VARIABLE(dynKeyword);
    DECLARE_CONST_VARIABLE(dynAsDefault);
    DECLARE_CONST_VARIABLE(dynSettings);
};

struct INSTAGENT_EXPORT InstagentRscSchedulerKeys {

    DECLARE_CONST_VARIABLE(pluginName);
    DECLARE_CONST_VARIABLE(rscType);
    DECLARE_CONST_VARIABLE(rSchedulerKey);
    DECLARE_CONST_VARIABLE(rSchedulerKeyword);
    DECLARE_CONST_VARIABLE(rSchedulerName);
    DECLARE_CONST_VARIABLE(rSchedulerNameI18n);
};

struct INSTAGENT_EXPORT InstagentVarDecoratorKeys {

    DECLARE_CONST_VARIABLE(pluginName);
    DECLARE_CONST_VARIABLE(varDecoratorKey);
    DECLARE_CONST_VARIABLE(varDecoratorKeyword);
    DECLARE_CONST_VARIABLE(varDecoratorName);
    DECLARE_CONST_VARIABLE(varDecoratorNameI18n);
    DECLARE_CONST_VARIABLE(varDecoratorSettings);
};

struct INSTAGENT_EXPORT InstagentWpntsKeys {

    DECLARE_CONST_VARIABLE(wpsUsage);
    DECLARE_CONST_VARIABLE(wpsKeyword);
    DECLARE_CONST_VARIABLE(wps);

};
struct INSTAGENT_EXPORT InstagentVarsKeys {

    DECLARE_CONST_VARIABLE(varSig);
    DECLARE_CONST_VARIABLE(varKeyword);
    DECLARE_CONST_VARIABLE(varName);
    DECLARE_CONST_VARIABLE(varNameI18n);
    DECLARE_CONST_VARIABLE(i18nLabels);
    DECLARE_CONST_VARIABLE(varType);
    DECLARE_CONST_VARIABLE(stdCode);
    DECLARE_CONST_VARIABLE(varDefault);
    DECLARE_CONST_VARIABLE(access);
    DECLARE_CONST_VARIABLE(varSchema);
    DECLARE_CONST_VARIABLE(varDecorator);
    DECLARE_CONST_VARIABLE(varDecoratorSettings);

};

struct INSTAGENT_EXPORT InstagentScriptKeys {

    DECLARE_CONST_VARIABLE(scriptId)
    DECLARE_CONST_VARIABLE(scriptLang)

};

struct INSTAGENT_EXPORT InstagentAxnsKeys {

    DECLARE_CONST_VARIABLE(scriptId)
    DECLARE_CONST_VARIABLE(axnKeyword)
    DECLARE_CONST_VARIABLE(axnName);
    DECLARE_CONST_VARIABLE(axnNameI18n)
    DECLARE_CONST_VARIABLE(i18nLabels)
    DECLARE_CONST_VARIABLE(axnIcon)
    DECLARE_CONST_VARIABLE(axnVardefs)
    DECLARE_CONST_VARIABLE(scriptLang)
    DECLARE_CONST_VARIABLE(axnVersion)
    DECLARE_CONST_VARIABLE(axnScript)
    DECLARE_CONST_VARIABLE(axnActivated)
    DECLARE_CONST_VARIABLE(axnRunningPlan)
    DECLARE_CONST_VARIABLE(patternAgents)
    DECLARE_CONST_VARIABLE(scriptTalk)
    DECLARE_CONST_VARIABLE(axnAsync)
    DECLARE_CONST_VARIABLE(axnRunningConds)
    DECLARE_CONST_VARIABLE(axnViewDetails)

};
struct INSTAGENT_EXPORT InstagentOODAKeys {

    DECLARE_CONST_VARIABLE(scriptId)
    DECLARE_CONST_VARIABLE(scriptLang)
    DECLARE_CONST_VARIABLE(oodaVersion)
    DECLARE_CONST_VARIABLE(oodaUsageFilter)
    DECLARE_CONST_VARIABLE(oodaScript)
    DECLARE_CONST_VARIABLE(oodaActivated)
    DECLARE_CONST_VARIABLE(scriptTalk)

};

struct INSTAGENT_EXPORT InstagentPOIKeys {

    DECLARE_CONST_VARIABLE(pois)
    DECLARE_CONST_VARIABLE(poiKey)
    DECLARE_CONST_VARIABLE(poiKeyword)
    DECLARE_CONST_VARIABLE(poiFrame)
    DECLARE_CONST_VARIABLE(poiLabels)
    DECLARE_CONST_VARIABLE(poiDirection)
    DECLARE_CONST_VARIABLE(poiPoint)
    DECLARE_CONST_VARIABLE(poiGeoJson)
    DECLARE_CONST_VARIABLE(poiName)
    DECLARE_CONST_VARIABLE(poiNameI18n)
    DECLARE_CONST_VARIABLE(poiTalk)

};

struct INSTAGENT_EXPORT InstagentControlFenceKeys {

    DECLARE_CONST_VARIABLE(fences)
    DECLARE_CONST_VARIABLE(fenceKey)
    DECLARE_CONST_VARIABLE(fenceKeyword)
    DECLARE_CONST_VARIABLE(fenceFrame)
    DECLARE_CONST_VARIABLE(fenceLabels)
    DECLARE_CONST_VARIABLE(fenceGeoJson)
    DECLARE_CONST_VARIABLE(fenceName)
    DECLARE_CONST_VARIABLE(fenceNameI18n)
    DECLARE_CONST_VARIABLE(fenceTalk)

};

struct INSTAGENT_EXPORT InstagentTimeSpaceMarkKeys {

    DECLARE_CONST_VARIABLE(tsmarks)
    DECLARE_CONST_VARIABLE(tsmarkKey)
    DECLARE_CONST_VARIABLE(tsmarkKeyword)
    DECLARE_CONST_VARIABLE(tsmarkGeojson)
    DECLARE_CONST_VARIABLE(tsmarkName)
    DECLARE_CONST_VARIABLE(tsmarkNameI18n)
    DECLARE_CONST_VARIABLE(tsmarkTalk)

};

struct INSTAGENT_EXPORT InstagentWaypointsKeys {

    DECLARE_CONST_VARIABLE(wpsKey)
    DECLARE_CONST_VARIABLE(wpsUsage)
    DECLARE_CONST_VARIABLE(wpsKeyword)
    DECLARE_CONST_VARIABLE(wpsFrame)
    DECLARE_CONST_VARIABLE(wps)
    DECLARE_CONST_VARIABLE(wpsGenPois)
    DECLARE_CONST_VARIABLE(wpsGenFences)
    DECLARE_CONST_VARIABLE(wpsPathPlanner)
    DECLARE_CONST_VARIABLE(wpsGenTimeConsumed)
    DECLARE_CONST_VARIABLE(wpsTalk)

};


struct INSTAGENT_EXPORT EvaluatorKeys {
    DECLARE_CONST_VARIABLE(fbb_alon);
    DECLARE_CONST_VARIABLE(fbb_alat);
    DECLARE_CONST_VARIABLE(fbb_ahgt);
    DECLARE_CONST_VARIABLE(fbb_aref);
    DECLARE_CONST_VARIABLE(fbb_asimtime);
    DECLARE_CONST_VARIABLE(fbb_aid);
    DECLARE_CONST_VARIABLE(fbb_abdist);
    DECLARE_CONST_VARIABLE(fbb_usage);
    DECLARE_CONST_VARIABLE(fbb_modsig);
    DECLARE_CONST_VARIABLE(fbb_field);

    ////////////////////////////////////////////////////////////

    DECLARE_CONST_VARIABLE(fbb_poi_key);
    DECLARE_CONST_VARIABLE(fbb_bid);
    DECLARE_CONST_VARIABLE(fbb_blon);
    DECLARE_CONST_VARIABLE(fbb_blat);
    DECLARE_CONST_VARIABLE(fbb_bhgt);
    DECLARE_CONST_VARIABLE(fbb_bref);
    DECLARE_CONST_VARIABLE(fbb_bsimtime);

    DECLARE_CONST_VARIABLE(fbb_event_type);
    DECLARE_CONST_VARIABLE(fbb_event_timestamp);

    DECLARE_CONST_VARIABLE(fbb_a_sensingid);
    ////////////////////////////////////////////////////////////
    DECLARE_CONST_VARIABLE(fbb_self_id);
    DECLARE_CONST_VARIABLE(fbb_self_iffcode);
    DECLARE_CONST_VARIABLE(fbb_a_iffcode);
    DECLARE_CONST_VARIABLE(fbb_b_iffcode);

    DECLARE_CONST_VARIABLE(fbb_sensorulidType);
    DECLARE_CONST_VARIABLE(fbb_entityulidType);

};

enum AgentStoppingType {

    AgentStoppingCourseEnd = 0,
    AgentStoppingAttached  = 1,
    AgentStoppingExploded  = 2

};

enum AgentWaypointsVersion {

    AgentWaypointsVersion_Undefined = -1,
    AgentWaypointsVersion_Version0 = 0,
    AgentWaypointsVersion_Version1 = 1,

};


struct INSTAGENT_EXPORT AgentStopConditionKeys {

    DECLARE_CONST_VARIABLE(stopCondType)
    DECLARE_CONST_VARIABLE(vicinityDist)

};

struct INSTAGENT_EXPORT AgentsRelationKeys {

    DECLARE_CONST_VARIABLE(asmKey)
    DECLARE_CONST_VARIABLE(asmName)
    DECLARE_CONST_VARIABLE(asmNameI18n)

    //    DECLARE_CONST_VARIABLE(parentPath)
    DECLARE_CONST_VARIABLE(agentParent)
    DECLARE_CONST_VARIABLE(agentChild)

    DECLARE_CONST_VARIABLE(childVolume)
    DECLARE_CONST_VARIABLE(childVolumeOffsets)

    DECLARE_CONST_VARIABLE(subagentKeyword)
    DECLARE_CONST_VARIABLE(offsetName)
    DECLARE_CONST_VARIABLE(offsetNameI18n)
    DECLARE_CONST_VARIABLE(offsetKey)
    DECLARE_CONST_VARIABLE(offsetx0)
    DECLARE_CONST_VARIABLE(offsety0)
    DECLARE_CONST_VARIABLE(offsetz0)

    DECLARE_CONST_VARIABLE(offsetroll0)
    DECLARE_CONST_VARIABLE(offsetpitch0)
    DECLARE_CONST_VARIABLE(offsetyaw0)

    DECLARE_CONST_VARIABLE(detachable)
    DECLARE_CONST_VARIABLE(attachable)
    DECLARE_CONST_VARIABLE(byAssembled)
};

enum InstagentRelationChildInstanceManagedBy {

    InstagentRelationChildInstanceManagedByBatch = -1,
    InstagentRelationChildInstanceManagedByInstance = 1

};

const double small_dt = 0.005;
const double extremely_small_dt = 0.001;


enum BehaviorTreeNodeType {

    BTND_TYPE_UNDFND = -1,
    BTND_TYPE_ACTION = 0,
    BTND_TYPE_CONDTN = 1,
    BTND_TYPE_SEQNCE = 2,
    BTND_TYPE_SELECT = 3,
    BTND_TYPE_CMBINE = 4

};

enum BehaviorTreeNodeReturnType {

    BTND_RETTYPE_UNDEFND = -1,
    BTND_RETTYPE_SUCCESS = 0,
    BTND_RETTYPE_FAILURE = 1,
    BTND_RETTYPE_RUNNING = 2,
    BTND_RETTYPE_ONERROR = 3

};

typedef QJsonObject BehaviorTreeNodeActionInputObject;

typedef QString BehaviorTreeNodeIdType;
const QString BehavorTreeConditionalNodeResult = "btResult";

}


namespace ifldmd {

struct INSTAGENT_EXPORT ModPackKeys {

    DECLARE_CONST_VARIABLE(commCode)

};

struct INSTAGENT_EXPORT SphAngleConsts {

    const double min_pitch = 0.01; // in degree
    const double min_semi_pitch = min_pitch * 0.5; // in degree
    const double max_pitch = 179.99; // in degree

    const double min_azimuth = 0.01; // in degree
    const double min_semi_azimuth = min_azimuth * 0.5; // in degree
    const double max_azimuth = 359.99; // in degree

};

enum PitchTopBottomRange {

    PitchTopRange_LT_90 = 1,
    PitchTopRange_GE_90 = 2,

    PitchBottomRange_LT_90 = 4,
    PitchBottomRange_GE_90 = 8

};

enum PitchTopBottomHorizontalRangeOverallCondition {

    PitchTopBottomAllRanges_LT_90 = PitchTopRange_LT_90 + PitchBottomRange_LT_90,
    PitchTopBottomRanges_OVER_90  = PitchTopRange_LT_90 + PitchBottomRange_GE_90,
    PitchTopBottomAllRanges_GT_90 = PitchTopRange_GE_90 + PitchBottomRange_GE_90

};

struct INSTAGENT_EXPORT SpherialAngleHorizontalBorderParameters {

    PitchTopBottomHorizontalRangeOverallCondition overall_condition;
    arma::vec3 pitch_top_normal;
    arma::vec3 pitch_bottom_normal;
    double radius;

};

struct INSTAGENT_EXPORT SpherialAngleVerticalBorderParameters {

    PitchTopBottomHorizontalRangeOverallCondition overall_condition;
    arma::vec3 pitch_top_normal;
    arma::vec3 pitch_bottom_normal;
    double radius;

};

struct INSTAGENT_EXPORT PhysicsConstants {

    const double general_g0 = 9.80;

};

struct INSTAGENT_EXPORT IntelligenceDataKeys {

    DECLARE_CONST_VARIABLE(iSig)
    DECLARE_CONST_VARIABLE(iBriefLon)
    DECLARE_CONST_VARIABLE(iBriefLat)
    DECLARE_CONST_VARIABLE(iBriefHgt)
    DECLARE_CONST_VARIABLE(iBriefRef)

    DECLARE_CONST_VARIABLE(iGeoJSON)

    DECLARE_CONST_VARIABLE(iDirHeading)
    DECLARE_CONST_VARIABLE(iDirEgress)

    DECLARE_CONST_VARIABLE(iDirHeadingNote)
    DECLARE_CONST_VARIABLE(iDirEgressNote)
    DECLARE_CONST_VARIABLE(iPubTimeEpoch)
    DECLARE_CONST_VARIABLE(iPubSource)
    DECLARE_CONST_VARIABLE(iPubMarker)


    DECLARE_CONST_VARIABLE(iPackage)

};


struct INSTAGENT_EXPORT IntelligenceDataPackageKeys {

    DECLARE_CONST_VARIABLE(iUsage)
    DECLARE_CONST_VARIABLE(iPatchObjects)
    DECLARE_CONST_VARIABLE(iMultimediaObjects)

};

}

#endif // INSTAGENTGLOBALS_H
