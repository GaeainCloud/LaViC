#ifndef AOS_KERNEL_CONFLUX_GLOBAL_H
#define AOS_KERNEL_CONFLUX_GLOBAL_H

#include <QString>
#include <QMap>
#include "aos_kernel_global_base.h"
namespace aos {

typedef double CflxPerceptionDistance;

typedef std::tuple<QStringList, QMap<QString, QPair<QString, QString> >, QStringList> AlgorithmType;

struct ConfluxBoundingBox {

    double left_longitude_;
    double top_altitude_;
    double right_longitude_;
    double bottom_altitude_;

};

DECLARE_CONSTANT_QSTRING(cflx_file_path_prefix , "CONFLUX_")
DECLARE_CONSTANT_QSTRING(cflx_default_proj_relative_orgpath , "temporary")
DECLARE_CONSTANT_QSTRING(cflx_default_proj_name , "cflx_default_proj")
DECLARE_CONSTANT_QSTRING(cflx_default_signature , "CONFLUX_DFLT_SIG_FdA2If2h0J")

DECLARE_CONSTANT_QSTRING(cflx_projects , "projects")
DECLARE_CONSTANT_QSTRING(cflx_general , "general")
DECLARE_CONSTANT_QSTRING(cflx_general_name , "name")
DECLARE_CONSTANT_QSTRING(cflx_general_note , "note")
DECLARE_CONSTANT_QSTRING(cflx_general_epoch , "epoch")
DECLARE_CONSTANT_QSTRING(cflx_general_labels , "labels")
DECLARE_CONSTANT_QSTRING(cflx_general_signature , "signature")
DECLARE_CONSTANT_QSTRING(cflx_general_num_of_actors , "numOfActors")
DECLARE_CONSTANT_QSTRING(cflx_general_num_of_missions , "numOfMissions")
DECLARE_CONSTANT_QSTRING(cflx_general_overviewpath , "overviewpath")
DECLARE_CONSTANT_QSTRING(cflx_general_bbox , "bbox")
DECLARE_CONSTANT_QSTRING(cflx_general_bbox_left , "left")
DECLARE_CONSTANT_QSTRING(cflx_general_bbox_top , "top")
DECLARE_CONSTANT_QSTRING(cflx_general_bbox_right , "right")
DECLARE_CONSTANT_QSTRING(cflx_general_bbox_bottom , "bottom")
DECLARE_CONSTANT_QSTRING(cflx_source_name , "sourceName")
DECLARE_CONSTANT_QSTRING(cflx_cloud_mission_id , "cloudMissionId")

DECLARE_CONSTANT_QSTRING(cflx_general_overview_image_file , "overview.png")

DECLARE_CONSTANT_QSTRING(cflx_instantiations , "instantiations")

DECLARE_CONSTANT_QSTRING(cflx_phasekey_separator , "/")

DECLARE_CONSTANT_QSTRING(payload_def_signature , "signature")
DECLARE_CONSTANT_QSTRING(payload_def_plugin , "plugin")
DECLARE_CONSTANT_QSTRING(payload_def_name , "name")
DECLARE_CONSTANT_QSTRING(payload_def_name_i18n , "nameI18n")
DECLARE_CONSTANT_QSTRING(payload_def_thumbnail , "thumbnail")
DECLARE_CONSTANT_QSTRING(payload_def_category , "category")
DECLARE_CONSTANT_QSTRING(payload_def_actions_allowed , "actionsAllowed")
DECLARE_CONSTANT_QSTRING(payload_def_features , "features")
DECLARE_CONSTANT_QSTRING(payload_def_feature_options , "featureOptions")
DECLARE_CONSTANT_QSTRING(payload_def_payloads , "payloaddefs")

DECLARE_CONSTANT_QSTRING(payload_advices , "advices")
DECLARE_CONSTANT_QSTRING(payload_advice_type , "type")
DECLARE_CONSTANT_QSTRING(payload_advice_vardefs , "vardefs")
DECLARE_CONSTANT_QSTRING(payload_advice_vd_separator , "/")

DECLARE_CONSTANT_QSTRING(payload_features_defs , "payloadFeaturesDefs")
DECLARE_CONSTANT_QSTRING(payload_features_signature , "signature")
DECLARE_CONSTANT_QSTRING(payload_features_brief , "brief")
DECLARE_CONSTANT_QSTRING(payload_features_name , "name")
DECLARE_CONSTANT_QSTRING(payload_features_plugin_signature , "plugin")
DECLARE_CONSTANT_QSTRING(payload_features_configs_def , "configsDef")
DECLARE_CONSTANT_QSTRING(payload_features_configs , "configs")
DECLARE_CONSTANT_QSTRING(payload_features_configs_ex , "configsEx")
DECLARE_CONSTANT_QSTRING(payload_features_values , "values")
DECLARE_CONSTANT_QSTRING(payload_features_features , "features")

DECLARE_CONSTANT_QSTRING(payload_categories , "categories")
DECLARE_CONSTANT_QSTRING(payload_category_name , "name")
DECLARE_CONSTANT_QSTRING(payload_category_note , "note")
DECLARE_CONSTANT_QSTRING(payload_category_icon , "icon")

DECLARE_CONSTANT_QSTRING(payload_features_mpx_defpack_sig , "mpxDefPackSig")
DECLARE_CONSTANT_QSTRING(payload_features_mpx_actions_allowed , "actionsAllowed")

DECLARE_CONSTANT_QSTRING(payload_configs_defs , "payloadCfgsDefs")
DECLARE_CONSTANT_QSTRING(payload_configs_variables , "variables")
DECLARE_CONSTANT_QSTRING(payload_configs_mediator , "mediator")

DECLARE_CONSTANT_QSTRING(payload_settings , "payloads")
DECLARE_CONSTANT_QSTRING(payload_payload_signature , "edpsig")
DECLARE_CONSTANT_QSTRING(payload_payload_def_signature , "epddefsig")

//DECLARE_CONSTANT_QSTRING(actor_roles_defs , "rolesDefs")
//DECLARE_CONSTANT_QSTRING(actor_roles_def_default , "VTOLFixedWingDrone")

DECLARE_CONSTANT_QSTRING(payload_actions_mpxdefpacksig , "mpxDefPackSig")
DECLARE_CONSTANT_QSTRING(payload_actions_actions , "actions")

DECLARE_CONSTANT_QSTRING(actor_configs_modifiers , "modifiers")
DECLARE_CONSTANT_QSTRING(actor_configs_modifier_plugin , "modifier")
DECLARE_CONSTANT_QSTRING(actor_configs_analyzers , "analyzers")
DECLARE_CONSTANT_QSTRING(actor_configs_analyzer_plugin , "analyzer")
DECLARE_CONSTANT_QSTRING(actor_configs_activated , "activated")

DECLARE_CONSTANT_QSTRING(payload_plugin_features , "features")
DECLARE_CONSTANT_QSTRING(payload_plugin_configs , "configs")
DECLARE_CONSTANT_QSTRING(payload_plugin_configs_template , "configsTemplate")
DECLARE_CONSTANT_QSTRING(payload_plugin_configs_initial_dominant , "configsInitialDominant")
DECLARE_CONSTANT_QSTRING(payload_plugin_advice , "advice")
DECLARE_CONSTANT_QSTRING(payload_plugin_advice_vdsigs , "vdsigs")

DECLARE_CONSTANT_QSTRING(sensing_media_lipper_key , "sensingMediaLippers")
DECLARE_CONSTANT_QSTRING(interaction_infos_key , "interactionInfos")

enum MissionBackgroundLayerType {

    BKGRNDLYR_UDF = -1,
    BKGRNDLYR_TSK = 0,
    BKGRNDLYR_NFZ = 1,
    BKGRNDLYR_EFZ = 2,
    BKGRNDLYR_GCP = 3,
    BKGRNDLYR_DRF = 4,
    BKGRNDLYR_USM = 5

};

struct BackgroundLayerTypeToName : public QMap<MissionBackgroundLayerType, QString>
{
    BackgroundLayerTypeToName()
    {
        operator[](BKGRNDLYR_UDF) = "UndefType";
        operator[](BKGRNDLYR_TSK) = "TaskDomain";
        operator[](BKGRNDLYR_NFZ) = "NoFlyZone";
        operator[](BKGRNDLYR_EFZ) = "EFencingZone";
        operator[](BKGRNDLYR_GCP) = "GControlPoint";
        operator[](BKGRNDLYR_DRF) = "ReferenceArea";
        operator[](BKGRNDLYR_USM) = "UserMarks";
    }

    static QList<MissionBackgroundLayerType> list()
    {
        QList<MissionBackgroundLayerType> l;
        l << BKGRNDLYR_UDF
          << BKGRNDLYR_TSK
          << BKGRNDLYR_NFZ
          << BKGRNDLYR_EFZ
          << BKGRNDLYR_GCP
          << BKGRNDLYR_DRF
          << BKGRNDLYR_USM
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(BackgroundLayerTypeToName , bkgrndlyr_type_to_name)

struct BackgroundLayerNameToType : public QMap<QString, MissionBackgroundLayerType>
{
    BackgroundLayerNameToType()
    {
        operator[]("UndefType")    = BKGRNDLYR_UDF;
        operator[]("TaskDomain")   = BKGRNDLYR_TSK;
        operator[]("NoFlyZone")    = BKGRNDLYR_NFZ;
        operator[]("EFencingZone") = BKGRNDLYR_EFZ;
        operator[]("GControlPoint")= BKGRNDLYR_GCP;
        operator[]("ReferenceArea")= BKGRNDLYR_DRF;
        operator[]("UserMarks")    = BKGRNDLYR_USM;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(BackgroundLayerNameToType , bkgrndlyr_name_to_type)

DECLARE_CONSTANT_QSTRING(lipper_noflyzone_plugin_name , "aosk_lipper_noflyzone_approaching_report")
DECLARE_CONSTANT_QSTRING(lipper_e_fencing_plugin_name , "aosk_lipper_electric_fencing_approaching_report")

DECLARE_CONSTANT_QSTRING(assembled_actor_shared_memory_prefix , "AASHMPRFX")
DECLARE_CONSTANT_QSTRING(assembled_actor_shared_memory_separator , "#")
DECLARE_CONSTANT_QSTRING(assembled_actor_shared_memory_state_separator , ":")

}

#endif // AOS_KERNEL_CONFLUX_GLOBAL_H
