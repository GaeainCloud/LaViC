#pragma execution_character_set("utf-8")
#ifndef AOS_KERNEL_MISSIONS_GLOBAL_H
#define AOS_KERNEL_MISSIONS_GLOBAL_H

#include <QString>
#include <QMap>
#include "aos_kernel_global_base.h"
namespace aos {

DECLARE_CONSTANT_QSTRING(geometry_name_prefix , "geom_")

DECLARE_CONSTANT_QSTRING(camps , "camps")
DECLARE_CONSTANT_QSTRING(camp_info , "campInfo")
DECLARE_CONSTANT_QSTRING(camp_info_name , "name")
DECLARE_CONSTANT_QSTRING(camp_info_name_default , "Red")

DECLARE_CONSTANT_QSTRING(camp_app_registor , "appRegistor")

DECLARE_CONSTANT_QSTRING(missions , "missions")
DECLARE_CONSTANT_QSTRING(mission_name , "name")
DECLARE_CONSTANT_QSTRING(mission_configurations , "configurations")
DECLARE_CONSTANT_QSTRING(mission_scenesnapshot , "sceneSnapshot")

DECLARE_CONSTANT_QSTRING(mission_phase_pathplanner_default , "aosk_pathplanner_optimalcoverage")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_ctx_vector , "vector:")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_ctx_scalar , "scalar:")

DECLARE_CONSTANT_QSTRING(mission_phases , "phases")
DECLARE_CONSTANT_QSTRING(mission_phase_type , "type")
DECLARE_CONSTANT_QSTRING(mission_phase_name , "name")
DECLARE_CONSTANT_QSTRING(mission_phase_note , "note")
DECLARE_CONSTANT_QSTRING(mission_phase_name_en , "nameEn")
DECLARE_CONSTANT_QSTRING(mission_phase_name_i18n , "nameI18n")
DECLARE_CONSTANT_QSTRING(mission_phase_note_i18n , "noteI18n")
DECLARE_CONSTANT_QSTRING(mission_phase_type_label , "typeLabel")

DECLARE_CONSTANT_QSTRING(mission_general_name      , "name")
DECLARE_CONSTANT_QSTRING(mission_general_signature , "signature")
DECLARE_CONSTANT_QSTRING(mission_feature_note      , "note")
DECLARE_CONSTANT_QSTRING(mission_ferature_obj      , "featureObj")
DECLARE_CONSTANT_QSTRING(mission_features          , "features")
DECLARE_CONSTANT_QSTRING(mission_background_layers , "backgroundLayers")
DECLARE_CONSTANT_QSTRING(mission_background_layer_type , "bglyrType")
DECLARE_CONSTANT_QSTRING(mission_background_layer_signature , "bglyrSignature")
DECLARE_CONSTANT_QSTRING(mission_background_layer_name , "bglyrName")
DECLARE_CONSTANT_QSTRING(mission_background_layer_items , "bgItems")
DECLARE_CONSTANT_QSTRING(mission_background_layer_item_signature , "bgItemSig")
DECLARE_CONSTANT_QSTRING(mission_background_layer_item_name , "bgItemName")
DECLARE_CONSTANT_QSTRING(mission_background_layer_item_note , "bgItemNote")
DECLARE_CONSTANT_QSTRING(mission_background_layer_item_active , "bgItemActive")
DECLARE_CONSTANT_QSTRING(mission_background_layer_item_margin , "bgItemMargin")
DECLARE_CONSTANT_QSTRING(mission_background_layer_item_feature , "bgItemFeature")


DECLARE_CONSTANT_QSTRING(mission_phase_default_brief_def_name , "briefDefName")

DECLARE_CONSTANT_QSTRING(mission_phase_profile , "profile")
DECLARE_CONSTANT_QSTRING(mission_phase_profile_propagator , "propagator")
DECLARE_CONSTANT_QSTRING(mission_phase_profile_geojson , "geojson")
DECLARE_CONSTANT_QSTRING(mission_phase_profile_geojson_type , "type")
DECLARE_CONSTANT_QSTRING(mission_phase_profile_geojson_type_feature_collection , "FeatureCollection")
DECLARE_CONSTANT_QSTRING(mission_phase_profile_geojson_features , "features")
DECLARE_CONSTANT_QSTRING(mission_phase_profile_propagator_capacity , "capacity")
DECLARE_CONSTANT_QSTRING(mission_phase_profile_propagator_type , "type")
DECLARE_CONSTANT_QSTRING(mission_phase_profile_propagator_settings , "settings")
DECLARE_CONSTANT_QSTRING(mission_phase_configurations , "configurations")

DECLARE_CONSTANT_QSTRING(phase_config , "phsCfg")
DECLARE_CONSTANT_QSTRING(phase_config_payload_selected , "payloadCfgSelected")
DECLARE_CONSTANT_QSTRING(phase_config_pathplanner , "pathplanner")
DECLARE_CONSTANT_QSTRING(cflx_plgn_usrcfg_vars , "usrCfgVars")
DECLARE_CONSTANT_QSTRING(cflx_plgn_usrcfg_auto_or_manual , "autoOrManual")
DECLARE_CONSTANT_QSTRING(cflx_plgn_usrcfg_manual_apply_all , "manualApplyAll")

DECLARE_CONSTANT_QSTRING(phase_config_shadow_feature , "shadowFeature")
DECLARE_CONSTANT_QSTRING(phase_config_shadow_feature_offset , "offset")
DECLARE_CONSTANT_QSTRING(phase_config_shadow_feature_geojson , "geojson")



DECLARE_CONSTANT_QSTRING(phase_brief , "brief")

DECLARE_CONSTANT_QSTRING(actor_phase_brief_summary , "summary")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_phase_summaries , "phaseSummaries")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_phase_name_for_summary , "phaseNameForSummary")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_phase_summary , "phaseSummary")

DECLARE_CONSTANT_QSTRING(actors , "actors")
//DECLARE_CONSTANT_QSTRING(actor_sigs_order , "actorSigsOrder")
DECLARE_CONSTANT_QSTRING(actor_kernel_key , "kernelKey")
DECLARE_CONSTANT_QSTRING(actor_name , "name")
DECLARE_CONSTANT_QSTRING(actor_display_name , "displayName")
DECLARE_CONSTANT_QSTRING(actor_signature , "actorSig")
DECLARE_CONSTANT_QSTRING(actor_entity_sig , "entitySig")
DECLARE_CONSTANT_QSTRING(actor_subsignatures , "subActorSigs")
DECLARE_CONSTANT_QSTRING(actor_subsig_active , "subActorActive")
DECLARE_CONSTANT_QSTRING(actor_idsn , "idsn")
DECLARE_CONSTANT_QSTRING(actor_inscode , "inscode")
DECLARE_CONSTANT_QSTRING(actor_home , "home")
DECLARE_CONSTANT_QSTRING(actor_dest , "dest")
DECLARE_CONSTANT_QSTRING(actor_configs , "configs")
DECLARE_CONSTANT_QSTRING(actor_courses , "courses")
DECLARE_CONSTANT_QSTRING(actor_mpxs_upload , "mpxsUpload")
DECLARE_CONSTANT_QSTRING(actor_mpxs_download , "mpxsDownload")
DECLARE_CONSTANT_QSTRING(actor_mpxs_estimated , "mpxsEstimated")
DECLARE_CONSTANT_QSTRING(actor_course_segment_feature , "courseSegmentFeature")

DECLARE_CONSTANT_QSTRING(actor_logs , "logs")
DECLARE_CONSTANT_QSTRING(actor_logkey , "logkey")
DECLARE_CONSTANT_QSTRING(actor_logignorability , "ignorability")
DECLARE_CONSTANT_QSTRING(actor_logdata , "logdata")
DECLARE_CONSTANT_QSTRING(actor_passing_type , "passingtype")
DECLARE_CONSTANT_QSTRING(actor_passing_timestamp , "passingtimestamp")
DECLARE_CONSTANT_QSTRING(actor_force_ignore , "forceignore")
DECLARE_CONSTANT_QSTRING(actor_loginfo , "loginfo")

//
DECLARE_CONSTANT_QSTRING(actor_logkey_kernelinfo , "kernelInfo")
DECLARE_CONSTANT_QSTRING(actor_logkey_checklist , "checkList")
DECLARE_CONSTANT_QSTRING(actor_logkey_statesystemchecksnapshot , "stateSystemcheckSnapshot")
DECLARE_CONSTANT_QSTRING(actor_logkey_missioncompareresult , "missionCompareResult")
DECLARE_CONSTANT_QSTRING(actor_logkey_missioncheckresult , "missionCheckResult")

DECLARE_CONSTANT_QSTRING(actor_log_mission_check_force_ignore_height_check , "forceIgnoreHeightCheck")
DECLARE_CONSTANT_QSTRING(actor_log_mission_check_analyze_result_dumps , "analyzeResultDumps")

DECLARE_CONSTANT_QSTRING(actor_kernel_cards_jo , "kernelCardsJSON")
DECLARE_CONSTANT_QSTRING(actor_is_selected , "selected")

DECLARE_CONSTANT_QSTRING(actr_runtime_cfgs , "rtcfgs")

DECLARE_CONSTANT_QSTRING(actor_parent_actor_sig , "parentActorSig")

DECLARE_CONSTANT_QSTRING(actor_role , "role")
DECLARE_CONSTANT_QSTRING(actor_cfgvarpack , "cfgvarpack")
//DECLARE_CONSTANT_QSTRING(actor_role_def , "roleDef")
//DECLARE_CONSTANT_QSTRING(actor_role_sig , "roleSig")
//DECLARE_CONSTANT_QSTRING(actor_role_vars , "vars")

//DECLARE_CONSTANT_QSTRING(actor_cfgvardef_packs , "actCfgVarDefPacks")
//DECLARE_CONSTANT_QSTRING(actor_cfgvardef_pack , "vardefpack")
//DECLARE_CONSTANT_QSTRING(actor_cfgvars , "variables")

DECLARE_CONSTANT_QSTRING(actor_sensing_media_self , "self")

DECLARE_CONSTANT_QSTRING(actor_course_sig , "actorCourseSig")
DECLARE_CONSTANT_QSTRING(actor_phases , "actorPhases")
DECLARE_CONSTANT_QSTRING(actor_phase , "phase")
DECLARE_CONSTANT_QSTRING(actor_phase_brief , "brief")
DECLARE_CONSTANT_QSTRING(actor_phase_mission , "mission")
DECLARE_CONSTANT_QSTRING(actor_phase_sig , "actPhsSig")
DECLARE_CONSTANT_QSTRING(actor_phase_mpxs , "mpxs")
DECLARE_CONSTANT_QSTRING(actor_phase_mpxpage , "mpxpage")


DECLARE_CONSTANT_QSTRING(actor_phase_mpx_actions , "mpxaxns")
DECLARE_CONSTANT_QSTRING(actor_phase_mpxdefpacksig , "mpxDefPackSig")
DECLARE_CONSTANT_QSTRING(actor_phase_mpx_iofield , "iofield")
DECLARE_CONSTANT_QSTRING(actor_phase_mpx_axns , "axns")
DECLARE_CONSTANT_QSTRING(actor_phase_mpx_axn_vmpx , "vmpx") // virtual mpx
DECLARE_CONSTANT_QSTRING(actor_phase_mpx_axn_vmpx_mpdn , "mpdn")
DECLARE_CONSTANT_QSTRING(actor_phase_mpx_axn_vmpx_params , "params")
DECLARE_CONSTANT_QSTRING(actor_phase_mpx_axn_vmap , "vmap") // virtual mpx update mapping
DECLARE_CONSTANT_QSTRING(actor_phase_mpx_axn_vmap_src , "src")
DECLARE_CONSTANT_QSTRING(actor_phase_mpx_axn_vmap_tgt , "tgt")

DECLARE_CONSTANT_QSTRING(actor_phase_brief_vdp , "briefVarDefPack")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_vp  , "briefVarNames")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_phase_type , "brfPhaseType")

DECLARE_CONSTANT_QSTRING(actor_phase_brief_course_range , "brfRange")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_course_duration , "brfDuration")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_course_area , "brfArea")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_waypoint_count , "brfMpxsCount")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_snapshot_count , "brfSnapshotCount")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_baf_count , "brfBackAndForthCount")

DECLARE_CONSTANT_QSTRING(actor_phase_brief_snps_dist_interv , "brfSnapshotDistanceInterval")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_snps_time_interv , "brfSnapshotTimesInterval")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_crsspc , "brfCourseSpacing")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_grnd_rsltn , "brfGrndResolution")

DECLARE_CONSTANT_QSTRING(npcbookcntnr , "npcbookcntnr")

DECLARE_CONSTANT_QSTRING(timelines , "timelines")
DECLARE_CONSTANT_QSTRING(timeline_actor_sig , "actorSig")
DECLARE_CONSTANT_QSTRING(timeline_tplus , "tPlus")

DECLARE_CONSTANT_QSTRING(groupings , "groupings")
DECLARE_CONSTANT_QSTRING(grouping_id , "id")
DECLARE_CONSTANT_QSTRING(grouping_signature , "gsig")
DECLARE_CONSTANT_QSTRING(grouping_actor_sigs , "actorSigs")

DECLARE_CONSTANT_QSTRING(camp_host_sync_frame_engine , "FRAME_mantle_v1")

DECLARE_CONSTANT_QSTRING(actor_phase_brief_def_packs , "actorPhaseBriefDefs")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_def_context , "context")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_def_codes , "codes")
DECLARE_CONSTANT_QSTRING(actor_phase_brief_def_vardefpack , "varDefPack")

DECLARE_CONSTANT_QSTRING(mission_phase_brief_def_packs , "missionPhaseBriefDefs")

enum PhaseNaturalType {
    PhaseNaturalPoint = 0,
    PhaseNaturalCircle = 1,
    PhaseNaturalLineString = 11,
    PhaseNaturalPolygon = 300
};

struct PhaseNaturalTypeToName : public QMap<aos::PhaseNaturalType, QString>
{
    PhaseNaturalTypeToName()
    {
        operator[](aos::PhaseNaturalPoint) = "Point";
        operator[](aos::PhaseNaturalCircle) = "Circle";
        operator[](aos::PhaseNaturalLineString) = "LineString";
        operator[](aos::PhaseNaturalPolygon) = "Polygon";
    }

    static QList<aos::PhaseNaturalType> list()
    {
        return QList<aos::PhaseNaturalType>()
               << PhaseNaturalPoint
               << PhaseNaturalCircle
               << PhaseNaturalLineString
               << PhaseNaturalPolygon
            ;
    }
};

struct PhaseNaturalNameToType : public QMap<QString, aos::PhaseNaturalType>
{
    PhaseNaturalNameToType()
    {
        operator[]("Point") = aos::PhaseNaturalPoint;
        operator[]("Circle") = aos::PhaseNaturalCircle;
        operator[]("LineString") = aos::PhaseNaturalLineString;
        operator[]("Polygon") = aos::PhaseNaturalPolygon;
    }
};

struct PhaseNaturalTypeToDefaultBrief : public QMap<aos::PhaseNaturalType, QString>
{
    PhaseNaturalTypeToDefaultBrief()
    {
        operator[](aos::PhaseNaturalPoint) = "PointPhaseBrief";
        operator[](aos::PhaseNaturalCircle) = "PointPhaseBrief";
        operator[](aos::PhaseNaturalLineString) = "LineStringPhaseBrief";
        operator[](aos::PhaseNaturalPolygon)  = "PolygonPhotometryBrief";
    }
};

struct PhaseNaturalTypeToPrefix : public QMap<aos::PhaseNaturalType, QString>
{
    PhaseNaturalTypeToPrefix()
    {
        operator[](aos::PhaseNaturalPoint) = "POINT_";
        operator[](aos::PhaseNaturalCircle) = "CIRCLE_";
        operator[](aos::PhaseNaturalLineString) = "LINESTRING_";
        operator[](aos::PhaseNaturalPolygon) = "POLYGON_";
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(PhaseNaturalTypeToPrefix , phase_naturaltype_to_prefix)
DECLARE_CONSTANT_STRUCT_TYPEDEF(PhaseNaturalTypeToName , phase_naturaltype_to_name)
DECLARE_CONSTANT_STRUCT_TYPEDEF(PhaseNaturalNameToType , phase_naturalname_to_type)
DECLARE_CONSTANT_STRUCT_TYPEDEF(PhaseNaturalTypeToDefaultBrief , phase_naturaltype_to_default_brief)

DECLARE_CONSTANT_QSTRING(missionphase_template_file_prefix , "missionphase")
DECLARE_CONSTANT_QSTRING(missionphase_template_file_suffix , "template.json")

DECLARE_CONSTANT_QSTRING(missionphase_natrual_types , "MissionPhaseNaturalTypes")
DECLARE_CONSTANT_QSTRING(missionphase_natrual_type_name , "name")
DECLARE_CONSTANT_QSTRING(missionphase_natrual_type_name_i18n , "nameI18n")

//--------------------------------

enum PropagatorType {
    PropagatorTypeSquare = 0,
    PropagatorTypeSpan = 1,
    PropagatorTypeTriangle = 2,
    PropagatorTypePolysplit = 3,
    PropagatorTypePolyOne = 10
};

struct PropagatorTypeToName : public QMap<aos::PropagatorType, QString>
{
    PropagatorTypeToName()
    {
        operator[](aos::PropagatorTypeSquare) = "Square";
        operator[](aos::PropagatorTypeSpan) = "Span";
        operator[](aos::PropagatorTypeTriangle) = "Triangle";
        operator[](aos::PropagatorTypePolysplit) = "PolySplit";
        operator[](aos::PropagatorTypePolyOne) = "PolyOne";
    }

    static QList<aos::PropagatorType> list()
    {
        return QList<aos::PropagatorType>()
               << PropagatorTypeSquare
               << PropagatorTypeSpan
               << PropagatorTypeTriangle
               << PropagatorTypePolysplit
               << PropagatorTypePolyOne
            ;
    }
};

struct PropagatorNameToType : public QMap<QString, aos::PropagatorType>
{
    PropagatorNameToType()
    {
        operator[]("Square") = aos::PropagatorTypeSquare;
        operator[]("Span") = aos::PropagatorTypeSpan;
        operator[]("Triangle") = aos::PropagatorTypeTriangle;
        operator[]("PolySplit") = aos::PropagatorTypePolysplit;
        operator[]("PolyOne") = aos::PropagatorTypePolyOne;
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(PropagatorTypeToName , propagator_type_to_name)
DECLARE_CONSTANT_STRUCT_TYPEDEF(PropagatorNameToType , propagator_name_to_type)

enum PhaseHeightType {

    PhaseHeightUndefined = 0,
    PhaseHeightAboveSeaLevel = 1,
    PhaseHeightAboveGround = 2,
    PhaseHeightAboveMissionHome = 3
};

struct PhaseHeightTypeHelper : public QMap<aos::PhaseHeightType, QString>
{
    PhaseHeightTypeHelper()
    {
        operator[](aos::PhaseHeightUndefined) = "Undefined";
        operator[](aos::PhaseHeightAboveSeaLevel) = "Above Sea Level";
        operator[](aos::PhaseHeightAboveGround) = "Above Ground";
        operator[](aos::PhaseHeightAboveMissionHome) = "Above Mission Home";
    }

    static QList<aos::PhaseHeightType> list()
    {
        return QList<aos::PhaseHeightType>()
               << PhaseHeightUndefined
               << PhaseHeightAboveSeaLevel
               << PhaseHeightAboveGround
               << PhaseHeightAboveMissionHome
            ;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(PhaseHeightTypeHelper , phase_height_type_helper)


enum MissionExHeightType {

    MISSION_HEIGHT_TYPE_UNDEFINED               = -999999,
    MISSION_HEIGHT_TYPE_ABOVE_MEAN_SEA_LEVEL    = 100,          // absolute height
    MISSION_HEIGHT_TYPE_ABOVE_GROUND            = 200,          // relative height
    MISSION_HEIGHT_TYPE_ABOVE_MISSION_HOME      = 300           // field height
};

struct MissionExHeightTypeHelper : public QMap<aos::MissionExHeightType, QString>
{
    MissionExHeightTypeHelper()
    {
        operator[](aos::MISSION_HEIGHT_TYPE_UNDEFINED)              = "Undefined";
        operator[](aos::MISSION_HEIGHT_TYPE_ABOVE_MEAN_SEA_LEVEL)   = "Ref.A.M.S.L.";
        operator[](aos::MISSION_HEIGHT_TYPE_ABOVE_GROUND)           = "Ref.A.Ground";
        operator[](aos::MISSION_HEIGHT_TYPE_ABOVE_MISSION_HOME)     = "Ref.A.M.Home";
    }

    static QList<aos::MissionExHeightType> list()
    {
        return QList<aos::MissionExHeightType>()
               << MISSION_HEIGHT_TYPE_UNDEFINED
               << MISSION_HEIGHT_TYPE_ABOVE_MEAN_SEA_LEVEL
               << MISSION_HEIGHT_TYPE_ABOVE_GROUND
               << MISSION_HEIGHT_TYPE_ABOVE_MISSION_HOME
            ;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(MissionExHeightTypeHelper , mission_ex_height_type_helper)

const double missionex_height_conversion_default_undefined = 9999999999.99999;


DECLARE_CONSTANT_QSTRING(mpxdefpack_hghtfrm_mappings , "hts")
DECLARE_CONSTANT_QSTRING(mpxdefpack_hghtfrm_type , "ht")
DECLARE_CONSTANT_QSTRING(mpxdefpack_hghtfrm_enable , "enabled")
DECLARE_CONSTANT_QSTRING(mpxdefpack_hghtfrm_value , "value")

}


#endif // AOS_KERNEL_MISSIONS_GLOBAL_H
