#ifndef AOS_KERNEL_CONFLUX_PLUGINS_H
#define AOS_KERNEL_CONFLUX_PLUGINS_H

#include <QString>
#include "aos_kernel_global_base.h"

namespace aos {

DECLARE_CONSTANT_QSTRING(cflx_plugins_ctx_cfg , "context")
DECLARE_CONSTANT_QSTRING(cflx_plugins_usr_cfg , "usrCfg")
DECLARE_CONSTANT_QSTRING(cflx_plugins_default_switch_on , "defaultSwitchOn")
DECLARE_CONSTANT_QSTRING(cflx_plugins_ignorable , "ignorable")
DECLARE_CONSTANT_QSTRING(cflx_plugins_shown , "shown")

DECLARE_CONSTANT_QSTRING(cflx_plugins_results , "results")
DECLARE_CONSTANT_QSTRING(cflx_plugins_infos , "infos")
DECLARE_CONSTANT_QSTRING(cflx_plugins_warnings , "warnings")
DECLARE_CONSTANT_QSTRING(cflx_plugins_errors , "errors")
DECLARE_CONSTANT_QSTRING(cflx_plugins_result_indices , "resultIndices")

DECLARE_CONSTANT_QSTRING(cflx_plugins_result_signature , "signature")
DECLARE_CONSTANT_QSTRING(cflx_plugins_result_topic , "topic")
DECLARE_CONSTANT_QSTRING(cflx_plugins_result_topic_i18n , "topicI18n")
DECLARE_CONSTANT_QSTRING(cflx_plugins_result_topic_show , "topicShow")
DECLARE_CONSTANT_QSTRING(cflx_plugins_result_suggest_tmpl , "suggest")
DECLARE_CONSTANT_QSTRING(cflx_plugins_result_suggest_i18n_tmpl , "suggestI18n")
DECLARE_CONSTANT_QSTRING(cflx_plugins_result_suggest_geojson , "suggestGeoJSON")

DECLARE_CONSTANT_QSTRING(cflx_cpsgr_precheck_user_input_var_prefix , "@@")
DECLARE_CONSTANT_QSTRING(cflx_cpsgr_precheck_consensus_var_prefix , "##")
DECLARE_CONSTANT_QSTRING(cflx_cpsgr_precheck_expression_var_prefix , "$$")
DECLARE_CONSTANT_QSTRING(cflx_cpsgr_precheck_expression_ExPrEsSiOn , "ExPrEsSiOn")
DECLARE_CONSTANT_QSTRING(cflx_cpsgr_precheck_expression_KsPaStNs , "KsPaStNs")

DECLARE_CONSTANT_QSTRING(cflx_plugins_settings_visibility , "settingsVisibility")
DECLARE_CONSTANT_QSTRING(cflx_plugins_point_settings , "pointSettings")
DECLARE_CONSTANT_QSTRING(cflx_plugins_linestring_settings , "linestringSettings")
DECLARE_CONSTANT_QSTRING(cflx_plugins_polygon_settings , "polygonSettings")

DECLARE_CONSTANT_QSTRING(cflx_plugins_preferred_mission_phase_types , "preferredMissionPhaseTypes")

DECLARE_CONSTANT_QSTRING(cflx_plugins_file_extension , "*.json")
DECLARE_CONSTANT_QSTRING(cflx_plugins_pathplanner_plugin_regex     , "aosk_pathplanner_\\S+\\.json$")
DECLARE_CONSTANT_QSTRING(cflx_plugins_pathmodifier_plugin_regex    , "aosk_pathmodifier_\\S+\\.json$")
DECLARE_CONSTANT_QSTRING(cflx_plugins_pathestimator_plugin_regex   , "aosk_pathestimator_\\S+\\.json$")
DECLARE_CONSTANT_QSTRING(cflx_plugins_pathanalyzer_plugin_regex    , "aosk_pathanalyzer_\\S+\\.json$")
DECLARE_CONSTANT_QSTRING(cflx_plugins_pathvalidator_plugin_regex   , "aosk_pathvalidator_\\S+\\.json$")
DECLARE_CONSTANT_QSTRING(cflx_plugins_payloadplugin_plugin_regex   , "aosk_payloadplugin_\\S+\\.json$")

DECLARE_CONSTANT_QSTRING(cflx_plugins_default_pathplanner_name , "aosk_pathplanner_optimalcoverage")

enum ConfluxPluginType {

    ConfluxPluginPathPlanner = 0,
    ConfluxPluginPathModifier = 1,
    ConfluxPluginPathAnalyzer = 2,
    ConfluxPluginPathValidator = 3

};

}

#endif // AOS_KERNEL_CONFLUX_PLUGINS_H
