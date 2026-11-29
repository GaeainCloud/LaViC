QT += network core
TARGET = instagent
TEMPLATE = lib
CONFIG += c++17 console
CONFIG += force_debug_info
CONFIG -= app_bundle

DEFINES += DEMSERVICESTANDALONE_LIBRARY
DEFINES += INSTAGENT_EXPORT_LIBRARY

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0
DEFINES += BUILD_WITH_EASY_PROFILER
win32 {
    QMAKE_LFLAGS += /INCREMENTAL:NO
}

include($$_PRO_FILE_PWD_/../../projects/dynamic-lib-install.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-genginecore.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-clapack.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../projects/phos-plugin-common.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-demservice-standalone.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeactor-utils-location.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-ecal_5.12.4.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-onetbb_2021.13.0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-commcluster.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-easyprofiler.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-hiredis103.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-loggingservice.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-CXXGraph-3.0.0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-geos-3.11.2.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-gaingraph.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-freqdist.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-propagator.pri)

include($$_PRO_FILE_PWD_/../../projects/sdk-afsim-2.9.0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-eigen-3.4.0.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-chaiscript.pri)


INCLUDEPATH += \
    $$_PRO_FILE_PWD_/MissionManagers


SOURCES += \
        AFSim/mover/AFSMoverBase.cpp \
        AFSim/mover/AFSRouteMover.cpp \
        AFSim/mover/AFSWaypointMover.cpp \
        AFSim/platform/AFSPlatform.cpp \
        BehaviorTree/BehaviorTree.cpp \
        BehaviorTree/BehaviorTreeNode.cpp \
        BehaviorTree/BehaviorTreeNodeAction.cpp \
        BehaviorTree/BehaviorTreeNodeCombined.cpp \
        BehaviorTree/BehaviorTreeNodeConditional.cpp \
        BehaviorTree/BehaviorTreeNodeSelective.cpp \
        BehaviorTree/BehaviorTreeNodeSequential.cpp \
        CommStackReceiver.cpp \
        ControlFence.cpp \
        DataFusioner/DataFusionerBase.cpp \
        DataFusioner/TargetDataFusionerBase.cpp \
        DemCalculator.cpp \
        Dynamics.cpp \
        DynamicsBase.cpp \
        DynamicsExtra/common/math/aabox2d.cpp \
        DynamicsExtra/common/math/box2d.cpp \
        DynamicsExtra/common/math/line_segment2d.cpp \
        DynamicsExtra/common/math/math_utils.cpp \
        DynamicsExtra/common/math/polygon2d.cpp \
        DynamicsExtra/common/math/vec2d.cpp \
        DynamicsExtra/common/open_space_plan_tools/grid_search.cpp \
        DynamicsExtra/common/open_space_plan_tools/hybrid_a_star.cpp \
        DynamicsExtra/common/open_space_plan_tools/node3d.cpp \
        DynamicsExtra/common/open_space_plan_tools/reeds_shepp.cpp \
        DynamicsFactory.cpp \
        DynamicsSettings.cpp \
        ExprtkScriptFunctionPool.cpp \
        I18nLabel.cpp \
        InstFieldMedia.cpp \
        InstSensingMedia.cpp \
        InstSensingMediaPhysics.cpp \
        InstSensingMediaSettingsBase.cpp \
        InstSensingMediaTmpl.cpp \
        Instagent.cpp \
        InstagentCommon.cpp \
        InstagentScript/InstagentAxnScript.cpp \
        InstagentChildrenManager.cpp \
        InstagentFeatures.cpp \
        InstagentScript/InstagentOODAScript.cpp \
        InstagentPool.cpp \
        InstagentScript/InstagentScriptBase.cpp \
        InstagentScript/ScenarioLifecycleCtrlsScript.cpp \
        InstagentScript/ScriptContext.cpp \
        InstagentScript/ScriptEngineInterf.cpp \
        InstagentScript/ScriptEngineMIMORef.cpp \
        InstagentScript/gaeascript/scriptfunx_get_agent_param.cpp \
        InstagentScript/gaeascript/scriptfunx_set_agent_param.cpp \
        InstagentScript/scriptfunx_absolute_hgt.cpp \
        InstagentScript/scriptfunx_action.cpp \
        InstagentScript/scriptfunx_agent_attach.cpp \
        InstagentScript/scriptfunx_agent_attach2.cpp \
        InstagentScript/scriptfunx_agent_detach.cpp \
        InstagentScript/scriptfunx_agent_detach2.cpp \
        InstagentScript/scriptfunx_agent_detach2_to_location.cpp \
        InstagentScript/scriptfunx_agent_detach2_to_wp.cpp \
        InstagentScript/scriptfunx_agent_detach_to_location.cpp \
        InstagentScript/scriptfunx_agent_detach_to_wp.cpp \
        InstagentScript/scriptfunx_agent_speak.cpp \
        InstagentScript/scriptfunx_agent_tsmark.cpp \
        InstagentScript/scriptfunx_bitwise_and.cpp \
        InstagentScript/scriptfunx_bitwise_and_not.cpp \
        InstagentScript/scriptfunx_bitwise_or.cpp \
        InstagentScript/scriptfunx_bitwise_xor.cpp \
        InstagentScript/scriptfunx_comm_send.cpp \
        InstagentScript/scriptfunx_comm_upsert_contact.cpp \
        InstagentScript/scriptfunx_commstack_send.cpp \
        InstagentScript/scriptfunx_dbg_print.cpp \
        InstagentScript/scriptfunx_dbl2str.cpp \
        InstagentScript/scriptfunx_dbl2strex.cpp \
        InstagentScript/scriptfunx_detach_to_dyn_shift_mode_params.cpp \
        InstagentScript/scriptfunx_detach_to_dyn_shift_mode_stringparams.cpp \
        InstagentScript/scriptfunx_dispatch_custom_msg_frame.cpp \
        InstagentScript/scriptfunx_dyn_feat.cpp \
        InstagentScript/scriptfunx_dyn_progress.cpp \
        InstagentScript/scriptfunx_dyn_shift.cpp \
        InstagentScript/scriptfunx_dyn_shift_mode.cpp \
        InstagentScript/scriptfunx_end.cpp \
        InstagentScript/scriptfunx_exit_navigation.cpp \
        #InstagentScript/scriptfunx_flux_transfer.cpp \
        InstagentScript/scriptfunx_foo.cpp \
        InstagentScript/scriptfunx_get_agent_attitude.cpp \
        InstagentScript/scriptfunx_get_agent_child.cpp \
        InstagentScript/scriptfunx_get_agent_dyn_lifespan.cpp \
        InstagentScript/scriptfunx_get_agent_dyn_shift_mode.cpp \
        InstagentScript/scriptfunx_get_agent_formation_memberindex.cpp \
        InstagentScript/scriptfunx_get_agent_formation_memberinfo.cpp \
        InstagentScript/scriptfunx_get_agent_id.cpp \
        InstagentScript/scriptfunx_get_agent_latitude.cpp \
        InstagentScript/scriptfunx_get_agent_lifespan.cpp \
        InstagentScript/scriptfunx_get_agent_longitude.cpp \
        InstagentScript/scriptfunx_get_agent_parent.cpp \
        InstagentScript/scriptfunx_get_agent_position.cpp \
        InstagentScript/scriptfunx_get_agent_relative_hgt.cpp \
        InstagentScript/scriptfunx_get_agent_runtime_d.cpp \
        InstagentScript/scriptfunx_get_agent_runtime_t.cpp \
        InstagentScript/scriptfunx_get_agent_speed.cpp \
        InstagentScript/scriptfunx_get_agent_speed_last_nonzero.cpp \
        InstagentScript/scriptfunx_get_agent_var_d.cpp \
        InstagentScript/scriptfunx_get_agent_var_location.cpp \
        InstagentScript/scriptfunx_get_agent_var_number.cpp \
        InstagentScript/scriptfunx_get_agent_var_position.cpp \
        InstagentScript/scriptfunx_get_agent_var_string.cpp \
        InstagentScript/scriptfunx_get_agent_var_strings.cpp \
        InstagentScript/scriptfunx_get_agent_var_strings_element.cpp \
        InstagentScript/scriptfunx_get_agent_var_strings_length.cpp \
        InstagentScript/scriptfunx_get_agent_var_waypoints.cpp \
        InstagentScript/scriptfunx_get_agent_var_waypoints_element.cpp \
        InstagentScript/scriptfunx_get_agent_var_waypoints_length.cpp \
        InstagentScript/scriptfunx_get_agent_var_waypoints_stringreturn.cpp \
        InstagentScript/scriptfunx_get_agent_waypointsindex.cpp \
        InstagentScript/scriptfunx_get_formationinfo.cpp \
        InstagentScript/scriptfunx_get_stopping_vicinity_dist.cpp \
        InstagentScript/scriptfunx_get_target_mean_location.cpp \
        InstagentScript/scriptfunx_get_target_modsig.cpp \
        InstagentScript/scriptfunx_get_target_modsigs_size.cpp \
        InstagentScript/scriptfunx_ib_register_aab.cpp \
        InstagentScript/scriptfunx_int2str.cpp \
        InstagentScript/scriptfunx_is_contain_smd_create_by_tmpl.cpp \
        InstagentScript/scriptfunx_is_formation_contains_agent.cpp \
        InstagentScript/scriptfunx_is_missionable.cpp \
        InstagentScript/scriptfunx_is_navigating.cpp \
        InstagentScript/scriptfunx_is_target_known.cpp \
        InstagentScript/scriptfunx_latitude.cpp \
        InstagentScript/scriptfunx_longitude.cpp \
        InstagentScript/scriptfunx_navigate.cpp \
        InstagentScript/scriptfunx_plot_reset.cpp \
        InstagentScript/scriptfunx_plot_show.cpp \
        InstagentScript/scriptfunx_poi_get_space_occupy_agent.cpp \
        InstagentScript/scriptfunx_poi_is_matching_keyword.cpp \
        InstagentScript/scriptfunx_poi_remove_space_occupy_agent.cpp \
        InstagentScript/scriptfunx_poi_set_space_occupy_agent.cpp \
        InstagentScript/scriptfunx_poi_var_get_number.cpp \
        InstagentScript/scriptfunx_poi_var_get_number_by_location.cpp \
        InstagentScript/scriptfunx_poi_var_set_number.cpp \
        InstagentScript/scriptfunx_protoc_get_param_bytes.cpp \
        InstagentScript/scriptfunx_protoc_get_param_double.cpp \
        InstagentScript/scriptfunx_protoc_get_param_int.cpp \
        InstagentScript/scriptfunx_protoc_get_param_str.cpp \
        InstagentScript/scriptfunx_protoc_set_param_bytes.cpp \
        InstagentScript/scriptfunx_protoc_set_param_double.cpp \
        InstagentScript/scriptfunx_protoc_set_param_int.cpp \
        InstagentScript/scriptfunx_protoc_set_param_str.cpp \
        InstagentScript/scriptfunx_relative_hgt.cpp \
        InstagentScript/scriptfunx_schedule_is_resource_assigned.cpp \
        InstagentScript/scriptfunx_schedule_recycle_resource.cpp \
        InstagentScript/scriptfunx_schedule_take_resource.cpp \
        InstagentScript/scriptfunx_set_agent_childs_attach_to_other.cpp \
        InstagentScript/scriptfunx_set_agent_dyn_shift.cpp \
        InstagentScript/scriptfunx_set_agent_dyn_shift_mode.cpp \
        InstagentScript/scriptfunx_set_agent_dyn_shift_waypointsindex.cpp \
        InstagentScript/scriptfunx_set_agent_lifespan.cpp \
        InstagentScript/scriptfunx_set_agent_move_to_formation.cpp \
        InstagentScript/scriptfunx_set_agent_moving.cpp \
        InstagentScript/scriptfunx_set_agent_remove_from_formation.cpp \
        InstagentScript/scriptfunx_set_agent_smd_adjust.cpp \
        InstagentScript/scriptfunx_set_agent_speed.cpp \
        InstagentScript/scriptfunx_set_agent_var_d.cpp \
        InstagentScript/scriptfunx_set_agent_var_location.cpp \
        InstagentScript/scriptfunx_set_agent_var_location_ex.cpp \
        InstagentScript/scriptfunx_set_agent_var_number.cpp \
        InstagentScript/scriptfunx_set_agent_var_position.cpp \
        InstagentScript/scriptfunx_set_agent_var_string.cpp \
        InstagentScript/scriptfunx_set_agent_var_strings.cpp \
        InstagentScript/scriptfunx_set_agent_var_strings_by_graphroute_neighbors_ids.cpp \
        InstagentScript/scriptfunx_set_agent_var_strings_by_handling_agent_ids.cpp \
        InstagentScript/scriptfunx_set_agent_var_strings_by_target_ids.cpp \
        InstagentScript/scriptfunx_set_agent_var_strings_element_insert.cpp \
        InstagentScript/scriptfunx_set_agent_var_strings_element.cpp \
        InstagentScript/scriptfunx_set_agent_var_strings_element_remove.cpp \
        InstagentScript/scriptfunx_set_agent_var_waypoints.cpp \
        InstagentScript/scriptfunx_set_agent_var_waypoints_element.cpp \
        InstagentScript/scriptfunx_set_agent_var_waypoints_element_insert.cpp \
        InstagentScript/scriptfunx_set_agent_var_waypoints_element_remove.cpp \
        InstagentScript/scriptfunx_set_append_formation.cpp \
        InstagentScript/scriptfunx_set_delay_trigger_agent_action.cpp \
        InstagentScript/scriptfunx_set_delay_trigger_agent_speed.cpp \
        InstagentScript/scriptfunx_set_delay_trigger_target_agent_speed.cpp \
        InstagentScript/scriptfunx_set_navigating.cpp \
        InstagentScript/scriptfunx_set_remove_formation.cpp \
        InstagentScript/scriptfunx_set_speed.cpp \
        InstagentScript/scriptfunx_set_target_agent_speed.cpp \
        InstagentScript/scriptfunx_set_target_handling_agent_ids.cpp \
        InstagentScript/scriptfunx_set_target_modsig.cpp \
        InstagentScript/scriptfunx_set_update_agent_formation_memberindex.cpp \
        InstagentScript/scriptfunx_set_update_agent_formation_memberinfo.cpp \
        InstagentScript/scriptfunx_set_update_formationinfo.cpp \
        InstagentScript/scriptfunx_smd_create_by.cpp \
        InstagentScript/scriptfunx_smd_create_by_tmpl.cpp \
        InstagentScript/scriptfunx_smd_create_by_tmpl_set_mode.cpp \
        InstagentScript/scriptfunx_smd_create_by_tmpl_set_mode_ex.cpp \
        InstagentScript/scriptfunx_smd_create_with.cpp \
        InstagentScript/scriptfunx_smd_ctrl.cpp \
        InstagentScript/scriptfunx_smd_exists.cpp \
        InstagentScript/scriptfunx_smd_field_tmpl_create.cpp \
        InstagentScript/scriptfunx_smd_field_tmpl_exists.cpp \
        InstagentScript/scriptfunx_smd_field_tmpl_operate_position.cpp \
        InstagentScript/scriptfunx_smd_field_tmpl_recycle.cpp \
        InstagentScript/scriptfunx_smd_operate_orient.cpp \
        InstagentScript/scriptfunx_smd_operate_position.cpp \
        InstagentScript/scriptfunx_smd_recycle.cpp \
        InstagentScript/scriptfunx_smd_workingmode_set.cpp \
        InstagentScript/scriptfunx_speed.cpp \
        InstagentScript/scriptfunx_str2dbl.cpp \
        InstagentScript/scriptfunx_str2int.cpp \
        InstagentScript/scriptfunx_str2longlong.cpp \
        InstagentScript/scriptfunx_str_contains.cpp \
        InstagentScript/scriptfunx_str_endwith.cpp \
        InstagentScript/scriptfunx_str_startwith.cpp \
        InstagentScript/scriptfunx_var_get_number.cpp \
        InstagentScript/scriptfunx_var_set_number.cpp \
        InstagentStopCondition.cpp \
        InstagentUtilities.cpp \
        InstagentVariable.cpp \
        InstagentVariablePool.cpp \
        InstagentVariablePoolwrtPOI.cpp \
        InstagentVariables.cpp \
        InstagentWaypoint.cpp \
        InstagentWaypointEx.cpp \
        InstagentWaypointPack.cpp \
        InstagentsRelation.cpp \
        IntelligenceBoard/IntelligenceBoard.cpp \
        IntelligenceBoard/IntelligenceData.cpp \
        IntelligenceBoard/IntelligenceItem.cpp \
        MissionManagers/LinearMissionManager.cpp \
        MissionManagers/LinearTaskPackage.cpp \
        MissionManagers/LinearTransitionManager.cpp \
        MissionManagerBase.cpp \
        MissionManagers/VehicleModel.cpp \
        MissionManagers/VehiclePursuitMissionManager.cpp \
        MissionManagers/VehiclePursuitTaskPackage.cpp \
        MissionManagers/VehicleStanleyPursuitMissionManager.cpp \
        MissionManagers/VehicleStanleyPursuitTaskPackage.cpp \
        ModulationPack.cpp \
        PathPlanner.cpp \
        PathPlannerBase.cpp \
        PathPlannerFactory.cpp \
        PointOfInterest.cpp \
        ResourceScheduler.cpp \
        ResourceSchedulerBase.cpp \
        ResourceSchedulerFactory.cpp \
        RouteGraph.cpp \
        SimulinkMissionManager.cpp \
        SphericalAngle.cpp \
        MissionManagers/SplineMissionManager.cpp \
        MissionManagers/SplineTaskPackage.cpp \
        MissionManagers/SplineTransitionManager.cpp \
        StateEvaluatorSpace.cpp \
        StateEvaluatorSpaceManager.cpp \
        TaskPackageBase.cpp \
        TimeSpaceMark.cpp \
        TransitionManagerBase.cpp \
        VariableDecorator.cpp \
        VariableDecoratorBase.cpp \
        VariableDecoratorFactory.cpp \
        script/AgentHandle.cpp \
        script/AgentHandle_dto.cpp \
        script/AgentHandle_script_func.cpp \
        script/AgentSpaceManager.cpp \
        script/DataBaseEvaluateManager.cpp \
        script/StateSpace.cpp \
        env/EnvServiceClient.cpp

win32 {

DEFINES  -= UNICODE
DEFINES  += UMBCS

QMAKE_CXXFLAGS += /bigobj

}

unix {

LIBS += -lGL \
        -lfastrtps \
        -lfastcdr

}


HEADERS += \
    AFSim/mover/AFSMoverBase.h \
    AFSim/mover/AFSRouteMover.h \
    AFSim/mover/AFSWaypointMover.h \
    AFSim/platform/AFSPlatform.h \
    BehaviorTree/BehaviorTree.h \
    BehaviorTree/BehaviorTreeNode.h \
    BehaviorTree/BehaviorTreeNodeAction.h \
    BehaviorTree/BehaviorTreeNodeCombined.h \
    BehaviorTree/BehaviorTreeNodeConditional.h \
    BehaviorTree/BehaviorTreeNodeSelective.h \
    BehaviorTree/BehaviorTreeNodeSequential.h \
    BehaviorTree/tree.h \
    CommStackReceiver.h \
    ControlFence.h \
    DataFusioner/DataFusionerBase.h \
    DataFusioner/TargetDataFusionerBase.h \
    DemCalculator.h \
    Dynamics.h \
    DynamicsBase.h \
    DynamicsExtra/common/common_util/check_macros.h \
    DynamicsExtra/common/common_util/log.h \
    DynamicsExtra/common/common_util/param.h \
    DynamicsExtra/common/math/aabox2d.h \
    DynamicsExtra/common/math/box2d.h \
    DynamicsExtra/common/math/line_segment2d.h \
    DynamicsExtra/common/math/math_utils.h \
    DynamicsExtra/common/math/polygon2d.h \
    DynamicsExtra/common/math/vec2d.h \
    DynamicsExtra/common/open_space_plan_tools/grid_search.h \
    DynamicsExtra/common/open_space_plan_tools/hybrid_a_star.h \
    DynamicsExtra/common/open_space_plan_tools/node3d.h \
    DynamicsExtra/common/open_space_plan_tools/reeds_shepp.h \
    DynamicsFactory.h \
    DynamicsGlobals.h \
    DynamicsInterface.h \
    DynamicsPlugins.h \
    DynamicsSettings.h \
    ExprtkScriptFunctionPool.h \
    I18nLabel.h \
    InstFieldMedia.h \
    InstFieldMediaGlobals.h \
    InstSensingMedia.h \
    InstSensingMediaPhysics.h \
    InstSensingMediaSettingsBase.h \
    InstSensingMediaTmpl.h \
    Instagent.h \
    InstagentCommon.h \
    InstagentScript/InstagentAxnScript.h \
    InstagentChildrenManager.h \
    InstagentFeatures.h \
    InstagentGlobals.h \
    InstagentScript/InstagentOODAScript.h \
    InstagentPool.h \
    InstagentScript/InstagentScriptBase.h \
    InstagentScript/ScenarioLifecycleCtrlsScript.h \
    InstagentScript/ScriptContext.h \
    InstagentScript/ScriptDefines.h \
    InstagentScript/ScriptEngineInterf.h \
    InstagentScript/ScriptEngineMIMORef.h \
    InstagentScript/ScriptFunxErrorEnums.h \
    InstagentScript/gaeascript/scriptfunx_get_agent_param.h \
    InstagentScript/gaeascript/scriptfunx_set_agent_param.h \
    InstagentScript/scriptfunx_absolute_hgt.h \
    InstagentScript/scriptfunx_action.h \
    InstagentScript/scriptfunx_agent_attach.h \
    InstagentScript/scriptfunx_agent_attach2.h \
    InstagentScript/scriptfunx_agent_detach.h \
    InstagentScript/scriptfunx_agent_detach2.h \
    InstagentScript/scriptfunx_agent_detach2_to_location.h \
    InstagentScript/scriptfunx_agent_detach2_to_wp.h \
    InstagentScript/scriptfunx_agent_detach_to_location.h \
    InstagentScript/scriptfunx_agent_detach_to_wp.h \
    InstagentScript/scriptfunx_agent_speak.h \
    InstagentScript/scriptfunx_agent_tsmark.h \
    InstagentScript/scriptfunx_bitwise_and.h \
    InstagentScript/scriptfunx_bitwise_and_not.h \
    InstagentScript/scriptfunx_bitwise_or.h \
    InstagentScript/scriptfunx_bitwise_xor.h \
    InstagentScript/scriptfunx_comm_send.h \
    InstagentScript/scriptfunx_comm_upsert_contact.h \
    InstagentScript/scriptfunx_commstack_send.h \
    InstagentScript/scriptfunx_dbg_print.h \
    InstagentScript/scriptfunx_dbl2str.h \
    InstagentScript/scriptfunx_dbl2strex.h \
    InstagentScript/scriptfunx_detach_to_dyn_shift_mode_params.h \
    InstagentScript/scriptfunx_detach_to_dyn_shift_mode_stringparams.h \
    InstagentScript/scriptfunx_dispatch_custom_msg_frame.h \
    InstagentScript/scriptfunx_dyn_feat.h \
    InstagentScript/scriptfunx_dyn_progress.h \
    InstagentScript/scriptfunx_dyn_shift.h \
    InstagentScript/scriptfunx_dyn_shift_mode.h \
    InstagentScript/scriptfunx_end.h \
    InstagentScript/scriptfunx_exit_navigation.h \
    # InstagentScript/scriptfunx_flux_transfer.h \
    InstagentScript/scriptfunx_foo.h \
    InstagentScript/scriptfunx_get_agent_attitude.h \
    InstagentScript/scriptfunx_get_agent_child.h \
    InstagentScript/scriptfunx_get_agent_dyn_lifespan.h \
    InstagentScript/scriptfunx_get_agent_dyn_shift_mode.h \
    InstagentScript/scriptfunx_get_agent_formation_memberindex.h \
    InstagentScript/scriptfunx_get_agent_formation_memberinfo.h \
    InstagentScript/scriptfunx_get_agent_id.h \
    InstagentScript/scriptfunx_get_agent_latitude.h \
    InstagentScript/scriptfunx_get_agent_lifespan.h \
    InstagentScript/scriptfunx_get_agent_longitude.h \
    InstagentScript/scriptfunx_get_agent_parent.h \
    InstagentScript/scriptfunx_get_agent_position.h \
    InstagentScript/scriptfunx_get_agent_relative_hgt.h \
    InstagentScript/scriptfunx_get_agent_runtime_d.h \
    InstagentScript/scriptfunx_get_agent_runtime_t.h \
    InstagentScript/scriptfunx_get_agent_speed.h \
    InstagentScript/scriptfunx_get_agent_speed_last_nonzero.h \
    InstagentScript/scriptfunx_get_agent_var_d.h \
    InstagentScript/scriptfunx_get_agent_var_location.h \
    InstagentScript/scriptfunx_get_agent_var_number.h \
    InstagentScript/scriptfunx_get_agent_var_position.h \
    InstagentScript/scriptfunx_get_agent_var_string.h \
    InstagentScript/scriptfunx_get_agent_var_strings.h \
    InstagentScript/scriptfunx_get_agent_var_strings_element.h \
    InstagentScript/scriptfunx_get_agent_var_strings_length.h \
    InstagentScript/scriptfunx_get_agent_var_waypoints.h \
    InstagentScript/scriptfunx_get_agent_var_waypoints_element.h \
    InstagentScript/scriptfunx_get_agent_var_waypoints_length.h \
    InstagentScript/scriptfunx_get_agent_var_waypoints_stringreturn.h \
    InstagentScript/scriptfunx_get_agent_waypointsindex.h \
    InstagentScript/scriptfunx_get_formationinfo.h \
    InstagentScript/scriptfunx_get_stopping_vicinity_dist.h \
    InstagentScript/scriptfunx_get_target_mean_location.h \
    InstagentScript/scriptfunx_get_target_modsig.h \
    InstagentScript/scriptfunx_get_target_modsigs_size.h \
    InstagentScript/scriptfunx_ib_register_aab.h \
    InstagentScript/scriptfunx_int2str.h \
    InstagentScript/scriptfunx_is_contain_smd_create_by_tmpl.h \
    InstagentScript/scriptfunx_is_formation_contains_agent.h \
    InstagentScript/scriptfunx_is_missionable.h \
    InstagentScript/scriptfunx_is_navigating.h \
    InstagentScript/scriptfunx_is_target_known.h \
    InstagentScript/scriptfunx_latitude.h \
    InstagentScript/scriptfunx_longitude.h \
    InstagentScript/scriptfunx_navigate.h \
    InstagentScript/scriptfunx_plot_reset.h \
    InstagentScript/scriptfunx_plot_show.h \
    InstagentScript/scriptfunx_poi_get_space_occupy_agent.h \
    InstagentScript/scriptfunx_poi_is_matching_keyword.h \
    InstagentScript/scriptfunx_poi_remove_space_occupy_agent.h \
    InstagentScript/scriptfunx_poi_set_space_occupy_agent.h \
    InstagentScript/scriptfunx_poi_var_get_number.h \
    InstagentScript/scriptfunx_poi_var_get_number_by_location.h \
    InstagentScript/scriptfunx_poi_var_set_number.h \
    InstagentScript/scriptfunx_protoc_get_param_bytes.h \
    InstagentScript/scriptfunx_protoc_get_param_double.h \
    InstagentScript/scriptfunx_protoc_get_param_int.h \
    InstagentScript/scriptfunx_protoc_get_param_str.h \
    InstagentScript/scriptfunx_protoc_set_param_bytes.h \
    InstagentScript/scriptfunx_protoc_set_param_double.h \
    InstagentScript/scriptfunx_protoc_set_param_int.h \
    InstagentScript/scriptfunx_protoc_set_param_str.h \
    InstagentScript/scriptfunx_relative_hgt.h \
    InstagentScript/scriptfunx_schedule_is_resource_assigned.h \
    InstagentScript/scriptfunx_schedule_recycle_resource.h \
    InstagentScript/scriptfunx_schedule_take_resource.h \
    InstagentScript/scriptfunx_set_agent_childs_attach_to_other.h \
    InstagentScript/scriptfunx_set_agent_dyn_shift.h \
    InstagentScript/scriptfunx_set_agent_dyn_shift_mode.h \
    InstagentScript/scriptfunx_set_agent_dyn_shift_waypointsindex.h \
    InstagentScript/scriptfunx_set_agent_lifespan.h \
    InstagentScript/scriptfunx_set_agent_move_to_formation.h \
    InstagentScript/scriptfunx_set_agent_moving.h \
    InstagentScript/scriptfunx_set_agent_remove_from_formation.h \
    InstagentScript/scriptfunx_set_agent_smd_adjust.h \
    InstagentScript/scriptfunx_set_agent_speed.h \
    InstagentScript/scriptfunx_set_agent_var_d.h \
    InstagentScript/scriptfunx_set_agent_var_location.h \
    InstagentScript/scriptfunx_set_agent_var_location_ex.h \
    InstagentScript/scriptfunx_set_agent_var_number.h \
    InstagentScript/scriptfunx_set_agent_var_position.h \
    InstagentScript/scriptfunx_set_agent_var_string.h \
    InstagentScript/scriptfunx_set_agent_var_strings.h \
    InstagentScript/scriptfunx_set_agent_var_strings_by_graphroute_neighbors_ids.h \
    InstagentScript/scriptfunx_set_agent_var_strings_by_handling_agent_ids.h \
    InstagentScript/scriptfunx_set_agent_var_strings_by_target_ids.h \
    InstagentScript/scriptfunx_set_agent_var_strings_element_insert.h \
    InstagentScript/scriptfunx_set_agent_var_strings_element.h \
    InstagentScript/scriptfunx_set_agent_var_strings_element_remove.h \
    InstagentScript/scriptfunx_set_agent_var_waypoints.h \
    InstagentScript/scriptfunx_set_agent_var_waypoints_element.h \
    InstagentScript/scriptfunx_set_agent_var_waypoints_element_insert.h \
    InstagentScript/scriptfunx_set_agent_var_waypoints_element_remove.h \
    InstagentScript/scriptfunx_set_append_formation.h \
    InstagentScript/scriptfunx_set_delay_trigger_agent_action.h \
    InstagentScript/scriptfunx_set_delay_trigger_agent_speed.h \
    InstagentScript/scriptfunx_set_delay_trigger_target_agent_speed.h \
    InstagentScript/scriptfunx_set_navigating.h \
    InstagentScript/scriptfunx_set_remove_formation.h \
    InstagentScript/scriptfunx_set_speed.h \
    InstagentScript/scriptfunx_set_target_agent_speed.h \
    InstagentScript/scriptfunx_set_target_handling_agent_ids.h \
    InstagentScript/scriptfunx_set_target_modsig.h \
    InstagentScript/scriptfunx_set_update_agent_formation_memberindex.h \
    InstagentScript/scriptfunx_set_update_agent_formation_memberinfo.h \
    InstagentScript/scriptfunx_set_update_formationinfo.h \
    InstagentScript/scriptfunx_smd_create_by.h \
    InstagentScript/scriptfunx_smd_create_by_tmpl.h \
    InstagentScript/scriptfunx_smd_create_by_tmpl_set_mode.h \
    InstagentScript/scriptfunx_smd_create_by_tmpl_set_mode_ex.h \
    InstagentScript/scriptfunx_smd_create_with.h \
    InstagentScript/scriptfunx_smd_ctrl.h \
    InstagentScript/scriptfunx_smd_exists.h \
    InstagentScript/scriptfunx_smd_field_tmpl_create.h \
    InstagentScript/scriptfunx_smd_field_tmpl_exists.h \
    InstagentScript/scriptfunx_smd_field_tmpl_operate_position.h \
    InstagentScript/scriptfunx_smd_field_tmpl_recycle.h \
    InstagentScript/scriptfunx_smd_operate_orient.h \
    InstagentScript/scriptfunx_smd_operate_position.h \
    InstagentScript/scriptfunx_smd_recycle.h \
    InstagentScript/scriptfunx_smd_workingmode_set.h \
    InstagentScript/scriptfunx_speed.h \
    InstagentScript/scriptfunx_str2dbl.h \
    InstagentScript/scriptfunx_str2int.h \
    InstagentScript/scriptfunx_str2longlong.h \
    InstagentScript/scriptfunx_str_contains.h \
    InstagentScript/scriptfunx_str_endwith.h \
    InstagentScript/scriptfunx_str_startwith.h \
    InstagentScript/scriptfunx_var_get_number.h \
    InstagentScript/scriptfunx_var_set_number.h \
    InstagentStopCondition.h \
    InstagentUtilities.h \
    InstagentVariable.h \
    InstagentVariableGlobals.h \
    InstagentVariablePool.h \
    InstagentVariablePoolwrtPOI.h \
    InstagentVariables.h \
    InstagentWaypoint.h \
    InstagentWaypointEx.h \
    InstFieldMediaGlobals.h \
    InstagentWaypointPack.h \
    InstagentsRelation.h \
    IntelligenceBoard/IntelligenceBoard.h \
    IntelligenceBoard/IntelligenceData.h \
    IntelligenceBoard/IntelligenceItem.h \
    MissionManagers/LinearMissionManager.h \
    MissionManagers/LinearTaskPackage.h \
    MissionManagers/LinearTransitionManager.h \
    MissionManagerBase.h \
    MissionManagers/VehicleModel.h \
    MissionManagers/VehiclePursuitMissionManager.h \
    MissionManagers/VehiclePursuitTaskPackage.h \
    MissionManagers/VehicleStanleyPursuitMissionManager.h \
    MissionManagers/VehicleStanleyPursuitTaskPackage.h \
    ModulationPack.h \
    PathPlanner.h \
    PathPlannerBase.h \
    PathPlannerFactory.h \
    PathPlannerInterface.h \
    PathPlannerPlugins.h \
    PointOfInterest.h \
    ResourceScheduler.h \
    ResourceSchedulerBase.h \
    ResourceSchedulerFactory.h \
    ResourceSchedulerInterface.h \
    ResourcesSchedulerPlugins.h \
    RouteGraph.h \
    SimulinkMissionManager.h \
    SphericalAngle.h \
    MissionManagers/SplineMissionManager.h \
    MissionManagers/SplineTaskPackage.h \
    MissionManagers/SplineTransitionManager.h \
    StateEvaluatorSpace.h \
    StateEvaluatorSpaceManager.h \
    TaskPackageBase.h \
    TimeSpaceMark.h \
    TransitionManagerBase.h \
    VariableDecorator.h \
    VariableDecoratorBase.h \
    VariableDecoratorFactory.h \
    VariableDecoratorInterface.h \
    VariableDecoratorPlugins.h \
    instagent_export_globals.h \
    script/AgentHandle.h \
    script/AgentSpaceManager.h \
    script/DataBaseEvaluateManager.h \
    script/ScriptHelper.h \
    script/StateSpace.h \
    env/EnvServiceClient.h


copyDynamicLibrary(instagent)
