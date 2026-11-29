#ifndef AOS_KERNEL_VARIABLE_CALLINGSUGAR_GLOBAL_H
#define AOS_KERNEL_VARIABLE_CALLINGSUGAR_GLOBAL_H

#include <QString>
#include "aos_kernel_global_base.h"

namespace aos {

DECLARE_CONSTANT_QSTRING(csgr_dto_func_alias , "funcAlias")
DECLARE_CONSTANT_QSTRING(csgr_dto_csgrsig , "csgrsig")
DECLARE_CONSTANT_QSTRING(csgr_dto_vdpjo , "vdpjo")

DECLARE_CONSTANT_QSTRING(knl_info_dto_online , "online")
DECLARE_CONSTANT_QSTRING(knl_info_dto_kernel_key , "kkey")
DECLARE_CONSTANT_QSTRING(knl_info_dto_idsn , "idsn")
DECLARE_CONSTANT_QSTRING(knl_info_dto_instname , "instname")
DECLARE_CONSTANT_QSTRING(knl_info_dto_instnote , "instnote")
DECLARE_CONSTANT_QSTRING(knl_info_dto_pid , "pid")
DECLARE_CONSTANT_QSTRING(knl_info_dto_avatar , "avatar")
DECLARE_CONSTANT_QSTRING(knl_info_dto_icon , "icon")
DECLARE_CONSTANT_QSTRING(knl_info_dto_thumbnail , "thumbnail")
DECLARE_CONSTANT_QSTRING(knl_info_dto_missionable , "missionable")
DECLARE_CONSTANT_QSTRING(knl_info_dto_soloable , "soloable")
DECLARE_CONSTANT_QSTRING(knl_info_dto_locatable , "locatable")
DECLARE_CONSTANT_QSTRING(knl_info_dto_manuallycheckable , "manuallycheckable")
DECLARE_CONSTANT_QSTRING(knl_info_dto_connected , "connected")
DECLARE_CONSTANT_QSTRING(knl_info_dto_heartbeating , "heartbeating")
DECLARE_CONSTANT_QSTRING(knl_info_dto_timeline_fingerprint , "tlfp")

DECLARE_CONSTANT_QSTRING(knl_info_dto_ksp_freq_in_hz , "kspFreqHz")

DECLARE_CONSTANT_QSTRING(knl_info_dto_pos_att_stas , "statesPosAtt")

DECLARE_CONSTANT_QSTRING(knl_info_dto_fnwk_stas , "statesFnwks")
DECLARE_CONSTANT_QSTRING(knl_info_dto_fnwk_status_overall , "statesFnwksOverall")
DECLARE_CONSTANT_QSTRING(knl_info_dto_mssn_wk_status , "StatusMssnWk")
DECLARE_CONSTANT_QSTRING(knl_info_dto_phys_wk_status , "StatusPhysWk")
DECLARE_CONSTANT_QSTRING(knl_info_dto_phys_vsncmptbl , "versionCompatible")
DECLARE_CONSTANT_QSTRING(knl_info_dto_phys_vsnhdwr , "versionHardware")
DECLARE_CONSTANT_QSTRING(knl_info_dto_phys_msg_cache_size , "msgCacheSize")
//DECLARE_CONSTANT_QSTRING(knl_info_dto_phys_issue , "physIssue")
//DECLARE_CONSTANT_QSTRING(knl_info_dto_phys_issue_i18n , "physIssueI18n")
DECLARE_CONSTANT_QSTRING(knl_info_dto_heartbeat_status , "heartbeatStatus")
DECLARE_CONSTANT_QSTRING(knl_info_dto_kernel_info_passed , "kernelInfoPassed")

DECLARE_CONSTANT_QSTRING(knl_info_dto_position , "position")
DECLARE_CONSTANT_QSTRING(knl_info_dto_lon_stasrc_ , "ssLon")
DECLARE_CONSTANT_QSTRING(knl_info_dto_lat_stasrc_ , "ssLat")
DECLARE_CONSTANT_QSTRING(knl_info_dto_alt_stasrc_ , "ssAlt")

DECLARE_CONSTANT_QSTRING(knl_info_dto_physical_info , "physicalInfo")
DECLARE_CONSTANT_QSTRING(knl_info_dto_physical_id_src , "physicalIdSrc")
DECLARE_CONSTANT_QSTRING(knl_info_dto_physical_id , "physicalId")
DECLARE_CONSTANT_QSTRING(knl_info_dto_serialnum_src , "serialNumSrc")
DECLARE_CONSTANT_QSTRING(knl_info_dto_serialnum , "serialNumber")
DECLARE_CONSTANT_QSTRING(knl_info_dto_serialnumex_src , "serialNumExSrc")
DECLARE_CONSTANT_QSTRING(knl_info_dto_serialnumex , "serialNumberEx")
DECLARE_CONSTANT_QSTRING(knl_info_dto_user_note_src , "userNoteSrc")
DECLARE_CONSTANT_QSTRING(knl_info_dto_user_note , "userNote")
DECLARE_CONSTANT_QSTRING(knl_info_dto_physical_version_src , "physicalVersionSrc")
DECLARE_CONSTANT_QSTRING(knl_info_dto_physical_version_formatter , "physicalVersionFormatter")
DECLARE_CONSTANT_QSTRING(knl_info_dto_physical_versions_compatible , "physicalVersionsCompatible")
DECLARE_CONSTANT_QSTRING(knl_info_dto_physical_heartbeat_src , "physicalHeartbeatSrc")
DECLARE_CONSTANT_QSTRING(knl_info_dto_physical_working_status_src , "physicalWorkingStatusSrc")
DECLARE_CONSTANT_QSTRING(knl_info_dto_physical_simulation_enabled_src , "physicalSimulationEnabledSrc")
DECLARE_CONSTANT_QSTRING(knl_info_dto_physical_simulation_enabled , "physicalSimulationEnabled")
DECLARE_CONSTANT_QSTRING(knl_info_dto_physical_updating_cycle_number , "physicalUpdatingCycleNumber")
DECLARE_CONSTANT_QSTRING(knl_info_dto_physical_version , "physicalVersion")
DECLARE_CONSTANT_QSTRING(knl_info_dto_physical_version_compatible , "physicalVersionCompatible")
DECLARE_CONSTANT_QSTRING(knl_info_dto_maintenance_description , "maintenanceDescription")
DECLARE_CONSTANT_QSTRING(knl_version_standard_splitter , ".")
DECLARE_CONSTANT_QSTRING(knl_version_standard_version_joint , "svj")
DECLARE_CONSTANT_QSTRING(knl_version_version_result , "ver")


DECLARE_CONSTANT_QSTRING(knl_info_dto_fnwk_name , "name")
DECLARE_CONSTANT_QSTRING(knl_info_dto_fnwk_settings , "settings")
DECLARE_CONSTANT_QSTRING(knl_info_dto_fnwk_state , "state")
DECLARE_CONSTANT_QSTRING(knl_info_dto_fnwk_status , "status")
DECLARE_CONSTANT_QSTRING(knl_info_dto_fnwk_dominant , "dominant")

DECLARE_CONSTANT_QSTRING(knl_info_dto_attitude , "attitude")
DECLARE_CONSTANT_QSTRING(knl_info_dto_roll_stasrc_ , "ssRoll")
DECLARE_CONSTANT_QSTRING(knl_info_dto_pitch_stasrc_ , "ssPitch")
DECLARE_CONSTANT_QSTRING(knl_info_dto_yaw_stasrc_ , "ssYaw")

DECLARE_CONSTANT_QSTRING(knl_info_dto_cycle_number_stasrc , "cn")

DECLARE_CONSTANT_QSTRING(appcntnr_app_name , "appName")
DECLARE_CONSTANT_QSTRING(appcntnr_name , "name")
DECLARE_CONSTANT_QSTRING(appcntnr_name_i18n , "nameI18n")
DECLARE_CONSTANT_QSTRING(appcntnr_icon , "icon")
DECLARE_CONSTANT_QSTRING(appcntnr_appdir , "appdir")

DECLARE_CONSTANT_QSTRING(cmpr_issues , "issues")
DECLARE_CONSTANT_QSTRING(cmpr_differences , "differences")
DECLARE_CONSTANT_QSTRING(cmpr_diff_index , "index")
DECLARE_CONSTANT_QSTRING(cmpr_diff_sign , "sign")
DECLARE_CONSTANT_QSTRING(cmpr_diff_upload , "diffUpload")
DECLARE_CONSTANT_QSTRING(cmpr_diff_download , "diffDownload")

DECLARE_CONSTANT_QSTRING(pharm_created_by , "createdBy")
DECLARE_CONSTANT_QSTRING(pharm_created_on , "createdOn")
DECLARE_CONSTANT_QSTRING(pharm_updated_by , "updatedBy")
DECLARE_CONSTANT_QSTRING(pharm_updated_on , "updatedOn")
DECLARE_CONSTANT_QSTRING(pharm_deleted , "deleted")

DECLARE_CONSTANT_QSTRING(pharm_overview , "overview")
DECLARE_CONSTANT_QSTRING(pharm_mission_plan_signature , "missionPlanSignature")
DECLARE_CONSTANT_QSTRING(pharm_stage , "stage")
DECLARE_CONSTANT_QSTRING(pharm_project_name , "projectName")

DECLARE_CONSTANT_QSTRING(pharm_original_geojson , "originalGeoJSON")
DECLARE_CONSTANT_QSTRING(pharm_layered_geometies , "layeredGeometies")
DECLARE_CONSTANT_QSTRING(pharm_layer_signature , "layerSignature")
DECLARE_CONSTANT_QSTRING(pharm_layer_name , "layerName")
DECLARE_CONSTANT_QSTRING(pharm_layer_note , "layerNote")
DECLARE_CONSTANT_QSTRING(pharm_layer_geojson , "layerGeoJSON")

DECLARE_CONSTANT_QSTRING(pharm_ctrl_geo_set , "ctrlGeomSet")
DECLARE_CONSTANT_QSTRING(pharm_ctrl_geom_geojson , "ctrlGeomGeoJSON")
DECLARE_CONSTANT_QSTRING(pharm_ctrl_geom_sig , "ctrlGeomSig")
DECLARE_CONSTANT_QSTRING(pharm_ctrl_geom_index , "ctrlGeomIndex")
DECLARE_CONSTANT_QSTRING(pharm_ctrl_geom_comment , "ctrlGeomComment")
DECLARE_CONSTANT_QSTRING(pharm_ctrl_geom_type , "ctrlType")

DECLARE_CONSTANT_QSTRING(pharm_proposals , "proposals")
DECLARE_CONSTANT_QSTRING(pharm_proposed_entity_sigs , "proposedEntitySigs")
DECLARE_CONSTANT_QSTRING(pharm_proposed_note , "proposedNote")
DECLARE_CONSTANT_QSTRING(pharm_proposed_performers , "proposedPerformers")
DECLARE_CONSTANT_QSTRING(pharm_propose_time , "proposedTime")

DECLARE_CONSTANT_QSTRING(pharm_mission_set , "missionSet")
DECLARE_CONSTANT_QSTRING(pharm_mission_signature , "missionSignature")
DECLARE_CONSTANT_QSTRING(pharm_layer_signature_selected , "layerSignatureSelected")
DECLARE_CONSTANT_QSTRING(pharm_performances , "performances")
DECLARE_CONSTANT_QSTRING(pharm_performance_signature , "performSignature")
DECLARE_CONSTANT_QSTRING(pharm_conflux_signature , "confluxSignature")
DECLARE_CONSTANT_QSTRING(pharm_mission_type , "missionType")
DECLARE_CONSTANT_QSTRING(pharm_mission_status , "missionStatus")
DECLARE_CONSTANT_QSTRING(pharm_mission_fruit , "missionFruit")
DECLARE_CONSTANT_QSTRING(pharm_task_name , "taskName")
DECLARE_CONSTANT_QSTRING(pharm_task_status , "taskStatus")

DECLARE_CONSTANT_QSTRING(pharm_datalink , "dataLink")
DECLARE_CONSTANT_QSTRING(pharm_uav , "uav")
DECLARE_CONSTANT_QSTRING(pharm_pod , "pod")
DECLARE_CONSTANT_QSTRING(pharm_uavsigs , "uavSigs")

DECLARE_CONSTANT_QSTRING(pharm_signature , "signature")
DECLARE_CONSTANT_QSTRING(pharm_subentities , "subentities")

enum CmdCmprDiffSignType {

    CmdCmprDiffSignDeleteMinus = -1,
    CmdCmprDiffSignEven        = 0,
    CmdCmprDiffSignInsertPlus  = 1,
    CmdCmprDiffSignAlter       = 2,
    CmdCmprDiffSignIgnore      = 3

};

enum DiffSignType {
    DiffSignDeleteMinus = -1,
    DiffSignEven = 0,
    DiffSignInsertPlus = 1
};

}

#endif // AOS_KERNEL_VARIABLE_CALLINGSUGAR_GLOBAL_H
