#ifndef AOS_KERNEL_MISSIONPOINTEX_GLOBAL_H
#define AOS_KERNEL_MISSIONPOINTEX_GLOBAL_H

#include <QString>
#include <QJsonArray>
#include <QMap>
#include "aos_kernel_global_base.h"
namespace aos {

enum MpxDefVirtuality {

    MpxDefAllVirtual = -1,
    MpxDefNoVirtualityBias = 0,
    MpxDefAllReal = 1
};

const int mpx_default_mpx_index = -1;

DECLARE_CONSTANT_QSTRING(mpx_mpd_name , "mpdn") // mission point w.r.t. mission point def name
DECLARE_CONSTANT_QSTRING(mpx_mpd_params , "params")
DECLARE_CONSTANT_QSTRING(mpx_mpd_type_label , "typelabel")

DECLARE_CONSTANT_QSTRING(mpx_def_pack_default_signature_locatable_only , "DyJcsFYpGE")
DECLARE_CONSTANT_QSTRING(mpx_def_default_waypoint , "defaultWaypoint")
DECLARE_CONSTANT_QSTRING(mpx_def_default_home , "defaultHome")
DECLARE_CONSTANT_QSTRING(mpx_def_default_null_loc , "defaultNullLocation")
DECLARE_CONSTANT_QSTRING(mpx_def_default_null_cmd , "defaultNullCommand")
DECLARE_CONSTANT_QSTRING(mpx_def_default_separate_point , "defaultSeparatePoint")

DECLARE_CONSTANT_QSTRING(mpx_def_sig , "mpdsig")
DECLARE_CONSTANT_QSTRING(mpx_def_name , "mpdn")
DECLARE_CONSTANT_QSTRING(mpx_vars , "variables")

DECLARE_CONSTANT_QSTRING(mpx_def_mpdn_hghtfrm , "mpdnHeightFrame")
DECLARE_CONSTANT_QSTRING(mpx_def_mpdn_hghtfrm_refs , "mpdnHeightFrameRefs")

// deprecated taylor, 20220301
//DECLARE_CONSTANT_QSTRING(mpx_def_pathplanner_estimator , "pathplannerEstimator")

DECLARE_CONSTANT_QSTRING(mpx_radvar , "radvar")
DECLARE_CONSTANT_QSTRING(mpx_rptvar , "rptvar")
DECLARE_CONSTANT_QSTRING(mpx_jdxvar , "jdxvar")
DECLARE_CONSTANT_QSTRING(mpx_hght_chngbl , "heightChangeable")
DECLARE_CONSTANT_QSTRING(mpx_jumpable , "jumpable")
DECLARE_CONSTANT_QSTRING(mpx_force_real , "forceReal")
DECLARE_CONSTANT_QSTRING(mpx_longitude , "longitude")     // IMPORTANT: longitude, is the keywork of KERNEL
DECLARE_CONSTANT_QSTRING(mpx_latitude , "latitude")       // IMPORTANT: latitude,  is the keywork of KERNEL
DECLARE_CONSTANT_QSTRING(mpx_height , "height")           // IMPORTANT: height,    is the keywork of KERNEL
DECLARE_CONSTANT_QSTRING(mpx_frame , "frame")             // IMPORTANT: frame,     is the keywork of KERNEL
DECLARE_CONSTANT_QSTRING(mpx_def_dirs , "dirs")
DECLARE_CONSTANT_QSTRING(mpx_def_dirbias , "dirbias")
DECLARE_CONSTANT_QSTRING(mpx_def_fan_angle , "fanAngle")
DECLARE_CONSTANT_QSTRING(mpx_def_attached , "attachedMissionPhase")
DECLARE_CONSTANT_QSTRING(mpx_is_land_at_home , "isLandAtHome")

DECLARE_CONSTANT_QSTRING(mpx_type_label_takeoff , "takeoff")
DECLARE_CONSTANT_QSTRING(mpx_type_label_landing , "landing")
DECLARE_CONSTANT_QSTRING(mpx_type_label_mission , "mission")
DECLARE_CONSTANT_QSTRING(mpx_type_label_strike , "strike")
DECLARE_CONSTANT_QSTRING(mpx_type_label_recycle , "recycle")
DECLARE_CONSTANT_QSTRING(mpx_type_label_emergency , "emergency")
DECLARE_CONSTANT_QSTRING(mpx_type_label_virtual , "virtual")
DECLARE_CONSTANT_QSTRING(mpx_type_label_undefined , "undefined")

DECLARE_CONSTANT_QSTRING(mpx_upload_func_alias , "uploadFuncAlias")
DECLARE_CONSTANT_QSTRING(mpx_download_func_alias , "downloadFuncAlias")
DECLARE_CONSTANT_QSTRING(mpx_prgrss_rlxtn_fctr , "progressRelaxationFactor")

DECLARE_CONSTANT_QSTRING(mpxs_reviewer , "reviewer")
DECLARE_CONSTANT_QSTRING(mpxs_max , "mpxsMax")
DECLARE_CONSTANT_QSTRING(max_mnlchk_valid_time_ , "maxManualCheckValidTime")
const int     mpmp_mpxs_max_default = 1000;
DECLARE_CONSTANT_QSTRING(mpxs_validator_plugin , "validator")
DECLARE_CONSTANT_QSTRING(mpxs_comparison_ignorable_indices , "comparisonIgnorableIndices")
DECLARE_CONSTANT_QSTRING(mpxs_excluded_sequences , "excludedSequences")
DECLARE_CONSTANT_QSTRING(mpxs_excluded_sequence , "excludedSequence")
DECLARE_CONSTANT_QSTRING(mpxs_excluded_sequence_signature , "excludedSequenceSig")
DECLARE_CONSTANT_QSTRING(mpxs_excluded_sequence_hot_indexes , "excludedSequenceHotIdxs")

DECLARE_CONSTANT_QSTRING(checker_checkers , "checkers")
DECLARE_CONSTANT_QSTRING(checker_index_real , "indexReal")
DECLARE_CONSTANT_QSTRING(checker_mpdn_real , "mpdnReal")
DECLARE_CONSTANT_QSTRING(checker_mpdn_virtuals , "mpdnVirtuals")
DECLARE_CONSTANT_QSTRING(checker_checks , "checks")
DECLARE_CONSTANT_QSTRING(checker_check_codes , "codes")
DECLARE_CONSTANT_QSTRING(checker_check_note , "note")
DECLARE_CONSTANT_QSTRING(checker_check_notei18n , "noteI18n")
DECLARE_CONSTANT_QSTRING(checker_check_height_recommended , "hghtRcmmd")
DECLARE_CONSTANT_QSTRING(checker_check_distance_recommended , "distRcmmd")
DECLARE_CONSTANT_QSTRING(checker_check_ignorable , "ignorable")

DECLARE_CONSTANT_QSTRING(geodist_prefix , "geodist")
DECLARE_CONSTANT_QSTRING(checker_code_func_prefix , "*")

DECLARE_CONSTANT_QSTRING(mpx_issue_type , "mpxIssueType")
DECLARE_CONSTANT_QSTRING(mpx_real_index , "mpxRealIndex")
DECLARE_CONSTANT_QSTRING(mpx_virtual_index , "mpxVirtualIndex")
DECLARE_CONSTANT_QSTRING(mpx_issue , "mpxIssue")
DECLARE_CONSTANT_QSTRING(mpx_issue_i18n , "mpxIssueI18n")
DECLARE_CONSTANT_QSTRING(mpx_chk_idx , "mpxCheckerIndex")
DECLARE_CONSTANT_QSTRING(mpx_hgt_rcmmdd , "mpxHgtRecommended")
DECLARE_CONSTANT_QSTRING(mpx_dst_rcmmdd , "mpxDstRecommended")
DECLARE_CONSTANT_QSTRING(mpx_vldt_lon , "mpxVldtLon")
DECLARE_CONSTANT_QSTRING(mpx_vldt_lat , "mpxVldtLat")
const int mpx_chk_idx_default = -1;


DECLARE_CONSTANT_QSTRING(adhoc_member_code , "Adhoc Member Code")
DECLARE_CONSTANT_QSTRING(adhoc_member_type , "Adhoc Member Type")
enum MpxJumpableOption {

    MPX_JUMPABLE_NONE = -1,
    MPX_JUMPABLE_AS_TARGET = 100,
    MPX_JUMPABLE_AS_SOURCE = 200

};

struct MpxJumpableOptionhelper : QMap<MpxJumpableOption, QString> {

    MpxJumpableOptionhelper() {
        operator[](MPX_JUMPABLE_NONE)      = "None";
        operator[](MPX_JUMPABLE_AS_TARGET) = "As Target";
        operator[](MPX_JUMPABLE_AS_SOURCE) = "As Source";
    }

    static QList<MpxJumpableOption> list() {
        return QList<MpxJumpableOption>()
               << MPX_JUMPABLE_NONE
               << MPX_JUMPABLE_AS_TARGET
               << MPX_JUMPABLE_AS_SOURCE
            ;
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(MpxJumpableOptionhelper , mpx_jumpable_option_helper)

}


#endif // AOS_KERNEL_MISSIONPOINTEX_GLOBAL_H
