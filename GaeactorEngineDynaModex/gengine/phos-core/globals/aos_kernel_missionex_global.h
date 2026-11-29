#ifndef AOS_KERNEL_MISSIONPOINT_GLOBAL_H
#define AOS_KERNEL_MISSIONPOINT_GLOBAL_H

#include <QString>
#include <QMap>
#include <QJsonArray>
#include <QJsonObject>
#include "aos_kernel_global_base.h"
namespace aos {

/**
 * @brief The MissionExStatus enum
   NotBuilt   可生成
   BuiltWithIssues 可生成 可检查
   BuiltWell 可生成 可检查 可上传
   Uploaded 可生成 可检查 可上传 可启动飞行前检查
 */
enum MissionExStatus {

    MissionNotBuilt = 0,
    MissionBuiltWithIssues = 1,
    MissionBuiltWell = 2,
    MissionUploaded = 3,
    MissionSoloable = 10

};

enum MissionExUploadDownloadOption {

    MissionExUploadDownloadUndefined = -1,
    MissionExOptionUpload = 0,
    MissionExOptionDownload = 1

};


enum MissionExMappingType {

    /**
     * linearize the mpx tree
     */
    MxMappingLinear = 0,

    /**
     *
     * +-R     --->  [R,
     *   |            V1]
     *   +-V1
     *   |           [R0(empty),
     *   +-V2  --->   V2]
     *
     * +-R     --->  [R,
     *                V0(Empty)]
     *
     * +-R
     *
     */
    MxMappingRealVirtualPairPack = 1, //

    MxMappingRealDualVirtualPack = 2

};

struct MissionExMappingTypeHelper : public QMap<MissionExMappingType, QString>
{
    MissionExMappingTypeHelper()
    {
        operator[](MxMappingLinear) = "Linear";
        operator[](MxMappingRealVirtualPairPack) = "[Real/Virtual]Pair";
        operator[](MxMappingRealDualVirtualPack) = "[Real/DualVirtual]Tuple";
    }

    static QList<MissionExMappingType> list()
    {
        QList<MissionExMappingType> l;
        l << MxMappingLinear
          << MxMappingRealVirtualPairPack
          << MxMappingRealDualVirtualPack
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(MissionExMappingTypeHelper , mx_mapping_type_helper)

enum MissionExSourceMappingDataType {

    MxSrcMappingDataUndef = 0,
    MxSrcMappingDataInt8 = 8,
    MxSrcMappingDataUint8 = 9,
    MxSrcMappingDataInt16 = 16,
    MxSrcMappingDataUint16 = 17,
    MxSrcMappingDataInt32 = 32,
    MxSrcMappingDataUint32 = 33,
    MxSrcMappingDataInt64 = 64,
    MxSrcMappingDataUint64 = 65,
    MxSrcMappingDataFloat = 100,
    MxSrcMappingDataDouble = 200

};

struct MissionExSourceMappingDataTypeByteSize : public QMap<MissionExSourceMappingDataType, int>
{
    MissionExSourceMappingDataTypeByteSize()
    {
        operator[](MxSrcMappingDataUndef) = 0;
        operator[](MxSrcMappingDataInt8) = 1;
        operator[](MxSrcMappingDataUint8) = 1;
        operator[](MxSrcMappingDataInt16) = 2;
        operator[](MxSrcMappingDataUint16) = 2;
        operator[](MxSrcMappingDataInt32) = 4;
        operator[](MxSrcMappingDataUint32) = 4;
        operator[](MxSrcMappingDataInt64) = 8;
        operator[](MxSrcMappingDataUint64) = 8;
        operator[](MxSrcMappingDataFloat) = 4;
        operator[](MxSrcMappingDataDouble) = 8;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(MissionExSourceMappingDataTypeByteSize , mx_src_mapping_data_byte_size)

struct MissionExSourceMappingDataTypeName : public QMap<MissionExSourceMappingDataType, QString>
{
    MissionExSourceMappingDataTypeName()
    {
        operator[](MxSrcMappingDataUndef)  = "undefined";
        operator[](MxSrcMappingDataInt8)   = "int8";
        operator[](MxSrcMappingDataUint8)  = "uint8";
        operator[](MxSrcMappingDataInt16)  = "int16";
        operator[](MxSrcMappingDataUint16) = "uint16";
        operator[](MxSrcMappingDataInt32)  = "int32";
        operator[](MxSrcMappingDataUint32) = "uint32";
        operator[](MxSrcMappingDataInt64)  = "int64";
        operator[](MxSrcMappingDataUint64) = "uint64";
        operator[](MxSrcMappingDataFloat)  = "float";
        operator[](MxSrcMappingDataDouble) = "double";
    }

    static QList<MissionExSourceMappingDataType> list()
    {
        QList<MissionExSourceMappingDataType> l;
        l << MxSrcMappingDataUndef
          << MxSrcMappingDataInt8
          << MxSrcMappingDataUint8
          << MxSrcMappingDataInt16
          << MxSrcMappingDataUint16
          << MxSrcMappingDataInt32
          << MxSrcMappingDataUint32
          << MxSrcMappingDataInt64
          << MxSrcMappingDataUint64
          << MxSrcMappingDataFloat
          << MxSrcMappingDataDouble
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(MissionExSourceMappingDataTypeName , mx_src_mapping_data_name)

enum MissionExWorkingStatus {

    MissionExWorkingUndefined = -1,
    MissionExWorkingIdle      = 0,
    MissionExWorkingEngaging  = 1

};

// mission point def 
DECLARE_CONSTANT_QSTRING(mpd_name , "name")
DECLARE_CONSTANT_QSTRING(mpd_name_i18n , "nameI18n")
DECLARE_CONSTANT_QSTRING(mpd_params , "params")

// mission point parameter def mission_point_def_packs.json
DECLARE_CONSTANT_QSTRING(mppd_name , "name")
DECLARE_CONSTANT_QSTRING(mppd_type , "type")

// mission point def packs mission_point_def_packs.json
DECLARE_CONSTANT_QSTRING(mpd_version_default , "1.0")
DECLARE_CONSTANT_QSTRING(mpd_version , "version")
DECLARE_CONSTANT_QSTRING(mpd_packs , "missionPointDefPacks")
DECLARE_CONSTANT_QSTRING(mpd_pack_signature , "signature")
DECLARE_CONSTANT_QSTRING(mpd_pack_description , "description")
DECLARE_CONSTANT_QSTRING(mpd_pack_defs , "missionPointDefs")
DECLARE_CONSTANT_QSTRING(mpd_pack_vars , "vars")
DECLARE_CONSTANT_QSTRING(mpd_pack_cfg_name , "cfgName")
DECLARE_CONSTANT_QSTRING(mpd_pack_payload_binds , "binds")
DECLARE_CONSTANT_QSTRING(mpd_pack_payload_bind_signature , "bindSig")
DECLARE_CONSTANT_QSTRING(mpd_pack_payload_bind_iofield , "iofield")
DECLARE_CONSTANT_QSTRING(mpd_pack_payload_bind_common_advardef , "adVarDef")
DECLARE_CONSTANT_QSTRING(mpd_pack_payload_bind_auto_action_mpdn , "autoActionMpdn")
DECLARE_CONSTANT_QSTRING(mpd_pack_payload_bind_auto_action_mpdn_varname , "autoActionMpdnVar")

DECLARE_CONSTANT_QSTRING(mpd_pack_batch_editable_vars , "batchEditableVars");
DECLARE_CONSTANT_QSTRING(mpd_pack_batch_editable_var , "var");
DECLARE_CONSTANT_QSTRING(mpd_pack_batch_editable_cnds , "cnds");

DECLARE_CONSTANT_QSTRING(mpd_pack_batch_editable_cnd_varname , "varname");
DECLARE_CONSTANT_QSTRING(mpd_pack_batch_editable_cnd_mpdn    , "mpdn");
DECLARE_CONSTANT_QSTRING(mpd_pack_batch_editable_cnd_mpxtypelabel , "mpxtypelabel");

DECLARE_CONSTANT_QSTRING(mpd_pack_wildcard_real_exclude_force_real, "[MpxDefReal(Exclude ForceReal)]")
DECLARE_CONSTANT_QSTRING(mpd_pack_wildcard_real_include_force_real, "[MpxDefReal(Include ForceReal)]")
DECLARE_CONSTANT_QSTRING(mpd_pack_wildcard_virtual                , "[MpxDefVirtual]")

// mission points samples.json
DECLARE_CONSTANT_QSTRING(mpnts_version , "version")
DECLARE_CONSTANT_QSTRING(mpnts_mpd_sig , "mpdefSig")
DECLARE_CONSTANT_QSTRING(mpnts_mpnts , "missionPoints") // mission points
DECLARE_CONSTANT_QSTRING(mpnts_mpx   , "missionPoints")
DECLARE_CONSTANT_QSTRING(mpnts_mpd_name , "mpdn") // mission point w.r.t. mission point def name
DECLARE_CONSTANT_QSTRING(mpnts_mpd_params , "params")

// mission map mission.json
DECLARE_CONSTANT_QSTRING(mpmp_missions , "missions")
DECLARE_CONSTANT_QSTRING(mpmp_mpdefpsig , "missionPointDefPackSig")
DECLARE_CONSTANT_QSTRING(mpmp_dflt_real_mpdn , "dfltRealMpdn")
DECLARE_CONSTANT_QSTRING(mpmp_dflt_virtual_mpdn , "dfltVirtualMpdn")
//DECLARE_CONSTANT_QSTRING(mpmp_max_courses , "maxCourses")
DECLARE_CONSTANT_QSTRING(mpmp_mssn_populator_plugin , "mssnPopulatorPlugin")
DECLARE_CONSTANT_QSTRING(mpmp_mssn_tunnel_check_plugin , "mssnTunnelCheckPlugin")
DECLARE_CONSTANT_QSTRING(mpmp_mssn_populator_plugin_default , "aosk_missionpopulator_default")
DECLARE_CONSTANT_QSTRING(mpmp_mssn_prgss_rlxn_fctr , "progressRelaxationFactor")
const double mpmp_mssn_prgss_rlxn_fctr_default = 1.0;
const double mpmp_mssn_prgss_rlxn_fctr_max = 2.0;
DECLARE_CONSTANT_QSTRING(mpmp_mssn_wk_status_state , "mssnWkStatusState")
DECLARE_CONSTANT_QSTRING(mpmp_mssn_tunnel_check_plugin_default , "aosk_pathanalyzer_mission_tunnel_check")
//const int mpmp_max_courses_default = 1;
DECLARE_CONSTANT_QSTRING(mpmp_engine , "engine")
DECLARE_CONSTANT_QSTRING(mpmp_download , "download")
DECLARE_CONSTANT_QSTRING(mpmp_upload , "upload")
DECLARE_CONSTANT_QSTRING(mpmp_planners , "planners")
DECLARE_CONSTANT_QSTRING(mpmp_validators , "validators")
DECLARE_CONSTANT_QSTRING(mpmp_modifiers , "modifiers")
DECLARE_CONSTANT_QSTRING(mpmp_analyzers , "analyzers")
DECLARE_CONSTANT_QSTRING(mpmp_estimators , "estimators")
DECLARE_CONSTANT_QSTRING(mpmp_max_mnlchk_validtime , "maxMnlchkValidTime")
DECLARE_CONSTANT_QSTRING(mpmp_editable_state , "editableState")
DECLARE_CONSTANT_QSTRING(mpmp_editable_sugg , "editableSugg")
DECLARE_CONSTANT_QSTRING(mpmp_editable_sugg_i18n , "editableSuggI18n")
const int mpmp_max_mnlchk_validtime_default_min = 300;
DECLARE_CONSTANT_QSTRING(mpmp_missionpoints , "missionpoints")
DECLARE_CONSTANT_QSTRING(mpmp_mxmapping , "mpxmapping")
const MissionExMappingType mpmp_mxmapping_default = aos::MxMappingLinear;
DECLARE_CONSTANT_QSTRING(mpmp_validation_valid , "valid")
DECLARE_CONSTANT_QSTRING(mpmp_validation_issues , "info")


DECLARE_CONSTANT_QSTRING(mpmp_mssn_editable , "editable")
DECLARE_CONSTANT_QSTRING(mpmp_mssn_sugg_if_not_editable , "sugg")
DECLARE_CONSTANT_QSTRING(mpmp_mssn_sugg_if_not_editable_i18n , "suggI18n")

DECLARE_CONSTANT_QSTRING(mpmp_performer , "performer")
DECLARE_CONSTANT_QSTRING(mpmp_performer_funcalias , "funcAlias")

DECLARE_CONSTANT_QSTRING(mpmp_mp_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING(mpmp_mp_seq , "seq")
DECLARE_CONSTANT_QSTRING(mpmp_mp_command , "command")
DECLARE_CONSTANT_QSTRING(mpmp_mp_command_ex , "commandex")
DECLARE_CONSTANT_QSTRING(mpmp_mp_command_frame_param , "frameParam")
DECLARE_CONSTANT_QSTRING(mpmp_mp_command_sgrvartype , "type")
DECLARE_CONSTANT_QSTRING(mpmp_mp_command_rvs_endnns , "rvsEndnns")

DECLARE_CONSTANT_QSTRING(mpmp_mp_mappings , "mappings")
DECLARE_CONSTANT_QSTRING(mpmp_mappings_mpdn , "missionPointDefName")
DECLARE_CONSTANT_QSTRING(mpmp_mappings_constant , "constant")
DECLARE_CONSTANT_QSTRING(mpmp_mappings_command , "command")
DECLARE_CONSTANT_QSTRING(mpmp_mappings_mapping , "mapping")

DECLARE_CONSTANT_QSTRING(mpmp_source_param , "sourceParam")
DECLARE_CONSTANT_QSTRING(mpmp_source_params_ex , "sourceParamsEx")
DECLARE_CONSTANT_QSTRING(mpmp_source_param_expr , "sourceParamExpr")
DECLARE_CONSTANT_QSTRING(mpmp_frame_param , "frameParam")
DECLARE_CONSTANT_QSTRING(mpmp_source_type , "sourceType")
DECLARE_CONSTANT_QSTRING(mpmp_to_frama_rate , "toFramaRate")

DECLARE_CONSTANT_QSTRING(mpmp_mappings_command_vartype , "type")

DECLARE_CONSTANT_QSTRING(mpmp_quantity , "quantity")
DECLARE_CONSTANT_QSTRING(mpmp_quantity_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING(mpmp_quantity_frame_param , "frameParam")

DECLARE_CONSTANT_QSTRING(mpmp_provoker , "provoker")
DECLARE_CONSTANT_QSTRING(mpmp_provoker_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING(mpmp_provoker_mappings , "mappings")
DECLARE_CONSTANT_QSTRING(mpmp_provoker_frame_value , "frameValue")
DECLARE_CONSTANT_QSTRING(mpmp_provoker_frame_param , "frameParam")

// function \frames\org\aossci\mavlink1\FRAME_mavlink1_waypoint_up2.function.json.json
DECLARE_CONSTANT_QSTRING(mpfn_functors , "functors")
DECLARE_CONSTANT_QSTRING(mpfn_connector , "connector")
DECLARE_CONSTANT_QSTRING(mpfn_settings , "settings")
DECLARE_CONSTANT_QSTRING(mpfn_states , "states")
DECLARE_CONSTANT_QSTRING(mpfn_respKey , "respKey")

// definition \frames\org\aossci\mavlink1\FRAME_mavlink1.definition.json
DECLARE_CONSTANT_QSTRING(mpdef_frame , "frame")
DECLARE_CONSTANT_QSTRING(mpdef_payload , "payload")
DECLARE_CONSTANT_QSTRING(mpdef_conditions , "conditions")
DECLARE_CONSTANT_QSTRING(mpdef_triggerEnum , "triggerEnum")
DECLARE_CONSTANT_QSTRING(mpdef_parameters , "parameters")

// funcExample
DECLARE_CONSTANT_QSTRING(mpfe_funcExample , "funcExample")
DECLARE_CONSTANT_QSTRING(mpfe_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING(mpfe_params , "params")

// func_parames.json
DECLARE_CONSTANT_QSTRING(mpfp_funcParams , "funcParams")
DECLARE_CONSTANT_QSTRING(mpfp_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING(mpfp_sugars , "sugars")
DECLARE_CONSTANT_QSTRING(mpfp_paramIndex , "paramIndex")
DECLARE_CONSTANT_QSTRING(mpfp_paramName , "paramName")
DECLARE_CONSTANT_QSTRING(mpfp_valueType , "valueType")
DECLARE_CONSTANT_QSTRING(mpfp_type , "type")


// mission download, download_func_return_jo_
DECLARE_CONSTANT_QSTRING(mdfr_funcReturn , "funcReturn")
DECLARE_CONSTANT_QSTRING(mdfr_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING(mdfr_sugars , "sugars")
DECLARE_CONSTANT_QSTRING(mdfr_paramName , "paramName")
DECLARE_CONSTANT_QSTRING(mdfr_paramIndex , "paramIndex")
DECLARE_CONSTANT_QSTRING(mdfr_valueType , "valueType")
//DECLARE_CONSTANT_QSTRING(mdfr_type , "type")

// mission download, download_func_return_data
DECLARE_CONSTANT_QSTRING(mdfrdata_code , "code")
DECLARE_CONSTANT_QSTRING(mdfrdata_data , "data")
DECLARE_CONSTANT_QSTRING(mdfrdata_func , "func")
DECLARE_CONSTANT_QSTRING(mdfrdata_output , "output")
DECLARE_CONSTANT_QSTRING(mdfrdata_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING(mdfrdata_params , "params")

DECLARE_CONSTANT_QSTRING(mpx_checker_index , "index")
DECLARE_CONSTANT_QSTRING(mpx_checker_mpdn , "mpdn")
DECLARE_CONSTANT_QSTRING(mpx_checker_checks , "checks")
DECLARE_CONSTANT_QSTRING(mpx_checker_check_variables , "variables")
DECLARE_CONSTANT_QSTRING(mpx_checker_check_codes , "codes")
DECLARE_CONSTANT_QSTRING(mpx_checker_check_note , "note")
DECLARE_CONSTANT_QSTRING(mpx_checker_check_noteI18n , "noteI18n")

enum MissionExReverseEndiannessType {

    MissionExReverseEndiannessNone = -1,
    MissionExReverseEndiannessSome = 0,
    MissionExReverseEndiannessAll = 1

};

struct MpxStardardPack {

    QJsonArray mpxs;
    QString mpx_def_pack_sig;
    QString version;

    explicit MpxStardardPack(QJsonObject standard_mpx_jo)
        : mpxs(standard_mpx_jo[aos::mpnts_mpnts].toArray())
        , mpx_def_pack_sig(standard_mpx_jo[aos::mpnts_mpd_sig].toString())
        , version(standard_mpx_jo[aos::mpnts_mpd_sig].toString())
    {}

};

DECLARE_CONSTANT_QSTRING(mssn_ppl_settings , "settings")

DECLARE_CONSTANT_QSTRING(mssn_ppl_packs , "mppPacks")
DECLARE_CONSTANT_QSTRING(mssn_ppl_pack_name , "mppTypeName")
DECLARE_CONSTANT_QSTRING(mssn_ppl_pack_name_i18n , "mppTypeNameI18n")
DECLARE_CONSTANT_QSTRING(mssn_ppl_pack_max_population , "maxPopulation")
const int mssn_ppl_pack_max_population_default = -1;

DECLARE_CONSTANT_QSTRING(mssn_crsphstypes_packs , "crsPhsTypes")
DECLARE_CONSTANT_QSTRING(mssn_crsphstypes_pack_tmpl , "crsPhsTmpl")
DECLARE_CONSTANT_QSTRING(mssn_crsphstypes_pack_phase_bind , "crsPhsMssnPhsBind")
DECLARE_CONSTANT_QSTRING(mssn_crsphstypes_pack_name , "crsPhsTypeName")
DECLARE_CONSTANT_QSTRING(mssn_crsphstypes_pack_name_i18n , "crsPhsTypeNameI18n")

DECLARE_CONSTANT_QSTRING(mssn_crsphstypes_pack_mpx_def_apply , "crsPhsTypeMpxDefApply")
DECLARE_CONSTANT_QSTRING(mssn_crsphstypes_pack_mpx_def_apply_vars , "vars")
DECLARE_CONSTANT_QSTRING(mssn_crsphstypes_pack_mpx_def_apply_expr_assign , "exprAssign")
DECLARE_CONSTANT_QSTRING(mssn_crsphstypes_pack_mpx_def_apply_expr_select , "exprSelect")


DECLARE_CONSTANT_QSTRING(mppl_tak_keyed_courses , "keyedCourses")
DECLARE_CONSTANT_QSTRING(mppl_tak_keyed_crs_actcrskey , "actCrsKey")
DECLARE_CONSTANT_QSTRING(mppl_tak_keyed_crs_mpp_type_name , "mppTypeName")
DECLARE_CONSTANT_QSTRING(mppl_tak_keyed_crs_display , "crsKeyDisplay")
DECLARE_CONSTANT_QSTRING(mppl_tak_keyed_crs_display_i18n , "crsKeyDisplayI18n")

enum E_MissionValidationResultIssueTypes {

    E_MissionValidationResultIssueUndef         = 0,
    E_MissionValidationResultIssueMpxNum        = 1,
    E_MissionValidationResultIssueMpxType       = 2,
    E_MissionValidationResultIssueMpxHgtDist    = 3,
    E_MissionValidationResultIssueMpxTypeSeq    = 4

};



}

#endif // AOS_KERNEL_MISSIONPOINT_GLOBAL_H
