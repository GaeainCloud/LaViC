#ifndef EXPRTK_SCRIPT_FUNCTION_POOL_H
#define EXPRTK_SCRIPT_FUNCTION_POOL_H
#include <QObject>

#include <QReadWriteLock>

#include "./InstagentScript/scriptfunx_absolute_hgt.h"
#include "./InstagentScript/scriptfunx_action.h"
#include "./InstagentScript/scriptfunx_end.h"
#include "./InstagentScript/scriptfunx_exit_navigation.h"
#include "./InstagentScript/scriptfunx_foo.h"
#include "./InstagentScript/scriptfunx_get_agent_var_d.h"
#include "./InstagentScript/scriptfunx_get_stopping_vicinity_dist.h"
#include "./InstagentScript/scriptfunx_get_target_modsig.h"
#include "./InstagentScript/scriptfunx_get_target_modsigs_size.h"
#include "./InstagentScript/scriptfunx_is_missionable.h"
#include "./InstagentScript/scriptfunx_is_navigating.h"
#include "./InstagentScript/scriptfunx_set_navigating.h"
#include "./InstagentScript/scriptfunx_is_target_known.h"
#include "./InstagentScript/scriptfunx_navigate.h"
#include "./InstagentScript/scriptfunx_relative_hgt.h"
#include "./InstagentScript/scriptfunx_set_agent_var_d.h"
#include "./InstagentScript/scriptfunx_set_speed.h"
#include "./InstagentScript/scriptfunx_set_target_modsig.h"
#include "./InstagentScript/scriptfunx_smd_create_with.h"
#include "./InstagentScript/scriptfunx_smd_create_by.h"
#include "./InstagentScript/scriptfunx_smd_exists.h"
#include "./InstagentScript/scriptfunx_smd_create_by.h"
#include "./InstagentScript/scriptfunx_smd_field_tmpl_exists.h"
#include "./InstagentScript/scriptfunx_smd_field_tmpl_create.h"
#include "./InstagentScript/scriptfunx_smd_operate_orient.h"
#include "./InstagentScript/scriptfunx_smd_operate_position.h"
#include "./InstagentScript/scriptfunx_smd_field_tmpl_operate_position.h"
#include "./InstagentScript/scriptfunx_smd_recycle.h"
#include "./InstagentScript/scriptfunx_smd_field_tmpl_recycle.h"
#include "./InstagentScript/scriptfunx_speed.h"
#include "./InstagentScript/scriptfunx_dbl2str.h"
#include "./InstagentScript/scriptfunx_dbl2strex.h"
#include "./InstagentScript/scriptfunx_int2str.h"
#include "./InstagentScript/scriptfunx_str2int.h"
#include "./InstagentScript/scriptfunx_str2longlong.h"
#include "./InstagentScript/scriptfunx_str2dbl.h"
#include "./InstagentScript/scriptfunx_latitude.h"
#include "./InstagentScript/scriptfunx_longitude.h"
#include "./InstagentScript/scriptfunx_plot_reset.h"
#include "./InstagentScript/scriptfunx_plot_show.h"

#include "./InstagentScript/scriptfunx_poi_is_matching_keyword.h"
#include "./InstagentScript/scriptfunx_poi_var_get_number.h"
#include "./InstagentScript/scriptfunx_poi_var_set_number.h"
#include "./InstagentScript/scriptfunx_comm_send.h"
#include "./InstagentScript/scriptfunx_commstack_send.h"
#include "./InstagentScript/scriptfunx_comm_upsert_contact.h"
#include "./InstagentScript/scriptfunx_schedule_is_resource_assigned.h"
#include "./InstagentScript/scriptfunx_schedule_take_resource.h"

#include "./InstagentScript/scriptfunx_dyn_feat.h"
#include "./InstagentScript/scriptfunx_dyn_shift.h"
#include "./InstagentScript/scriptfunx_dyn_shift_mode.h"
#include "./InstagentScript/scriptfunx_detach_to_dyn_shift_mode_params.h"
#include "./InstagentScript/scriptfunx_detach_to_dyn_shift_mode_stringparams.h"
#include "./InstagentScript/scriptfunx_set_agent_dyn_shift.h"
#include "./InstagentScript/scriptfunx_set_agent_dyn_shift_mode.h"
#include "./InstagentScript/scriptfunx_get_agent_dyn_shift_mode.h"
#include "./InstagentScript/scriptfunx_get_agent_waypointsindex.h"
#include "./InstagentScript/scriptfunx_set_agent_dyn_shift_waypointsindex.h"


#include "./InstagentScript/scriptfunx_set_agent_speed.h"
#include "./InstagentScript/scriptfunx_set_agent_moving.h"
#include "./InstagentScript/scriptfunx_set_delay_trigger_agent_speed.h"

#include "./InstagentScript/scriptfunx_set_target_agent_speed.h"
#include "./InstagentScript/scriptfunx_set_delay_trigger_target_agent_speed.h"
#include "./InstagentScript/scriptfunx_set_delay_trigger_agent_action.h"


#include "./InstagentScript/scriptfunx_agent_attach.h"
#include "./InstagentScript/scriptfunx_agent_detach.h"
#include "./InstagentScript/scriptfunx_agent_attach2.h"
#include "./InstagentScript/scriptfunx_agent_detach2.h"
#include "./InstagentScript/scriptfunx_agent_detach_to_wp.h"
#include "./InstagentScript/scriptfunx_agent_detach2_to_wp.h"
#include "./InstagentScript/scriptfunx_agent_detach_to_location.h"
#include "./InstagentScript/scriptfunx_agent_detach2_to_location.h"
#include "./InstagentScript/scriptfunx_get_agent_parent.h"
#include "./InstagentScript/scriptfunx_get_agent_child.h"
#include "./InstagentScript/scriptfunx_set_agent_childs_attach_to_other.h"

#include "./InstagentScript/scriptfunx_poi_get_space_occupy_agent.h"
#include "./InstagentScript/scriptfunx_poi_set_space_occupy_agent.h"
#include "./InstagentScript/scriptfunx_poi_remove_space_occupy_agent.h"

#include "./InstagentScript/scriptfunx_bitwise_or.h"
#include "./InstagentScript/scriptfunx_bitwise_and.h"
#include "./InstagentScript/scriptfunx_bitwise_xor.h"
#include "./InstagentScript/scriptfunx_bitwise_and_not.h"

#include "./InstagentScript/scriptfunx_dbg_print.h"

#include "./InstagentScript/scriptfunx_get_agent_id.h"
#include "./InstagentScript/scriptfunx_get_agent_position.h"
#include "./InstagentScript/scriptfunx_get_agent_attitude.h"
#include "./InstagentScript/scriptfunx_get_agent_latitude.h"
#include "./InstagentScript/scriptfunx_get_agent_longitude.h"
#include "./InstagentScript/scriptfunx_get_agent_relative_hgt.h"
#include "./InstagentScript/scriptfunx_get_agent_speed.h"
#include "./InstagentScript/scriptfunx_get_agent_runtime_d.h"
#include "./InstagentScript/scriptfunx_get_agent_runtime_t.h"
#include "./InstagentScript/scriptfunx_get_agent_speed_last_nonzero.h"
#include "./InstagentScript/scriptfunx_get_agent_var_number.h"
#include "./InstagentScript/scriptfunx_get_agent_var_string.h"
#include "./InstagentScript/scriptfunx_set_agent_var_number.h"
#include "./InstagentScript/scriptfunx_set_agent_var_string.h"
#include "./InstagentScript/scriptfunx_set_agent_var_location.h"
#include "./InstagentScript/scriptfunx_set_agent_var_location_ex.h"
#include "./InstagentScript/scriptfunx_set_agent_var_position.h"
#include "./InstagentScript/scriptfunx_get_agent_var_location.h"
#include "./InstagentScript/scriptfunx_get_agent_var_position.h"
#include "./InstagentScript/scriptfunx_smd_workingmode_set.h"
#include "./InstagentScript/scriptfunx_smd_workingmode_set.h"
#include "./InstagentScript/scriptfunx_smd_create_by_tmpl.h"
#include "./InstagentScript/scriptfunx_is_contain_smd_create_by_tmpl.h"
#include "./InstagentScript/scriptfunx_smd_create_by_tmpl_set_mode.h"
#include "./InstagentScript/scriptfunx_smd_create_by_tmpl_set_mode_ex.h"
#include "./InstagentScript/scriptfunx_smd_ctrl.h"
#include "./InstagentScript/scriptfunx_set_agent_smd_adjust.h"

#include "./InstagentScript/scriptfunx_str_startwith.h"
#include "./InstagentScript/scriptfunx_str_endwith.h"
#include "./InstagentScript/scriptfunx_str_contains.h"
#include "./InstagentScript/scriptfunx_set_agent_var_strings_by_handling_agent_ids.h"
#include "./InstagentScript/scriptfunx_set_target_handling_agent_ids.h"
#include "./InstagentScript/scriptfunx_set_agent_var_strings_by_target_ids.h"
#include "./InstagentScript/scriptfunx_set_agent_var_strings_by_graphroute_neighbors_ids.h"
#include "./InstagentScript/scriptfunx_get_target_mean_location.h"
#include "./InstagentScript/scriptfunx_get_agent_var_strings_element.h"
#include "./InstagentScript/scriptfunx_get_agent_var_strings_length.h"
#include "./InstagentScript/scriptfunx_get_agent_var_strings.h"
#include "./InstagentScript/scriptfunx_get_agent_var_waypoints_element.h"
#include "./InstagentScript/scriptfunx_get_agent_var_waypoints_length.h"
#include "./InstagentScript/scriptfunx_get_agent_var_waypoints.h"
#include "./InstagentScript/scriptfunx_get_agent_var_waypoints_stringreturn.h"



#include "./InstagentScript/scriptfunx_set_agent_var_strings.h"
#include "./InstagentScript/scriptfunx_set_agent_var_strings_element.h"
#include "./InstagentScript/scriptfunx_set_agent_var_strings_element_insert.h"
#include "./InstagentScript/scriptfunx_set_agent_var_strings_element_remove.h"

#include "./InstagentScript/scriptfunx_set_agent_var_waypoints.h"
#include "./InstagentScript/scriptfunx_set_agent_var_waypoints_element.h"
#include "./InstagentScript/scriptfunx_set_agent_var_waypoints_element_insert.h"
#include "./InstagentScript/scriptfunx_set_agent_var_waypoints_element_remove.h"


#include "./InstagentScript/scriptfunx_dyn_progress.h"
#include "./InstagentScript/scriptfunx_set_agent_lifespan.h"
#include "./InstagentScript/scriptfunx_get_agent_lifespan.h"
#include "./InstagentScript/scriptfunx_get_agent_dyn_lifespan.h"

#include "./InstagentScript/scriptfunx_protoc_set_param_str.h"
#include "./InstagentScript/scriptfunx_protoc_set_param_int.h"
#include "./InstagentScript/scriptfunx_protoc_set_param_double.h"
#include "./InstagentScript/scriptfunx_protoc_set_param_bytes.h"

#include "./InstagentScript/scriptfunx_protoc_get_param_str.h"
#include "./InstagentScript/scriptfunx_protoc_get_param_int.h"
#include "./InstagentScript/scriptfunx_protoc_get_param_double.h"
#include "./InstagentScript/scriptfunx_protoc_get_param_bytes.h"

#include "./InstagentScript/scriptfunx_dispatch_custom_msg_frame.h"






#include "./InstagentScript/scriptfunx_is_formation_contains_agent.h"
#include "./InstagentScript/scriptfunx_get_agent_formation_memberindex.h"
#include "./InstagentScript/scriptfunx_get_agent_formation_memberinfo.h"
#include "./InstagentScript/scriptfunx_get_formationinfo.h"
#include "./InstagentScript/scriptfunx_set_agent_move_to_formation.h"
#include "./InstagentScript/scriptfunx_set_agent_remove_from_formation.h"
#include "./InstagentScript/scriptfunx_set_append_formation.h"
#include "./InstagentScript/scriptfunx_set_remove_formation.h"
#include "./InstagentScript/scriptfunx_set_update_agent_formation_memberindex.h"
#include "./InstagentScript/scriptfunx_set_update_agent_formation_memberinfo.h"
#include "./InstagentScript/scriptfunx_set_update_formationinfo.h"





#define CREATION_FUNCTION_VAR(FUNCNAME) \
    scriptfunx_##FUNCNAME scriptfunx_##FUNCNAME##_;

namespace iagnt {
class Instagent;
class INSTAGENT_EXPORT ExprtkScriptFunctionPool : public QObject
{
    Q_OBJECT
public:

    ExprtkScriptFunctionPool(iagnt::Instagent* _agent,QObject *parent=nullptr);
    ~ExprtkScriptFunctionPool();

    void init_functions(iagnt::Instagent* agent);
public:

    CREATION_FUNCTION_VAR(absolute_hgt);
    CREATION_FUNCTION_VAR(action);
    CREATION_FUNCTION_VAR(end);
    CREATION_FUNCTION_VAR(exit_navigation);
    CREATION_FUNCTION_VAR(foo);
    CREATION_FUNCTION_VAR(get_agent_var_d);
    CREATION_FUNCTION_VAR(get_stopping_vicinity_dist);
    CREATION_FUNCTION_VAR(get_target_modsig);
    CREATION_FUNCTION_VAR(get_target_modsigs_size);
    CREATION_FUNCTION_VAR(is_missionable);
    CREATION_FUNCTION_VAR(is_navigating);
    CREATION_FUNCTION_VAR(set_navigating);
    CREATION_FUNCTION_VAR(is_target_known);
    CREATION_FUNCTION_VAR(navigate);
    CREATION_FUNCTION_VAR(relative_hgt);
    CREATION_FUNCTION_VAR(set_agent_var_d);
    CREATION_FUNCTION_VAR(set_speed);
    CREATION_FUNCTION_VAR(set_target_modsig);
    CREATION_FUNCTION_VAR(smd_create_with);
    CREATION_FUNCTION_VAR(smd_create_by);
    CREATION_FUNCTION_VAR(smd_exists);
    CREATION_FUNCTION_VAR(smd_field_tmpl_exists);
    CREATION_FUNCTION_VAR(smd_field_tmpl_create);
    CREATION_FUNCTION_VAR(smd_operate_orient);
    CREATION_FUNCTION_VAR(smd_operate_position);
    CREATION_FUNCTION_VAR(smd_field_tmpl_operate_position);
    CREATION_FUNCTION_VAR(smd_recycle);
    CREATION_FUNCTION_VAR(smd_field_tmpl_recycle);
    CREATION_FUNCTION_VAR(speed);
    CREATION_FUNCTION_VAR(dbl2str);
    CREATION_FUNCTION_VAR(dbl2strex);
    CREATION_FUNCTION_VAR(int2str);
    CREATION_FUNCTION_VAR(str2int);
    CREATION_FUNCTION_VAR(str2longlong);
    CREATION_FUNCTION_VAR(str2dbl);
    CREATION_FUNCTION_VAR(latitude);
    CREATION_FUNCTION_VAR(longitude);
    CREATION_FUNCTION_VAR(plot_reset);
    CREATION_FUNCTION_VAR(plot_show);

    CREATION_FUNCTION_VAR(poi_is_matching_keyword);
    CREATION_FUNCTION_VAR(poi_var_get_number);
    CREATION_FUNCTION_VAR(poi_var_set_number);
    CREATION_FUNCTION_VAR(comm_send);
    CREATION_FUNCTION_VAR(comm_upsert_contact);
    CREATION_FUNCTION_VAR(commstack_send);

    CREATION_FUNCTION_VAR(schedule_is_resource_assigned);
    CREATION_FUNCTION_VAR(schedule_take_resource);

    CREATION_FUNCTION_VAR(dyn_feat);
    CREATION_FUNCTION_VAR(dyn_shift);
    CREATION_FUNCTION_VAR(dyn_shift_mode);
    CREATION_FUNCTION_VAR(set_agent_dyn_shift);
    CREATION_FUNCTION_VAR(set_agent_dyn_shift_mode);
    CREATION_FUNCTION_VAR(get_agent_dyn_shift_mode);
    CREATION_FUNCTION_VAR(detach_to_dyn_shift_mode_params);
    CREATION_FUNCTION_VAR(detach_to_dyn_shift_mode_stringparams);
    CREATION_FUNCTION_VAR(dyn_progress);
    CREATION_FUNCTION_VAR(get_agent_waypointsindex);
    CREATION_FUNCTION_VAR(set_agent_dyn_shift_waypointsindex);

    CREATION_FUNCTION_VAR(set_agent_speed);
    CREATION_FUNCTION_VAR(set_agent_moving);
    CREATION_FUNCTION_VAR(set_delay_trigger_agent_speed);
    CREATION_FUNCTION_VAR(set_target_agent_speed);
    CREATION_FUNCTION_VAR(set_delay_trigger_target_agent_speed);
    CREATION_FUNCTION_VAR(set_delay_trigger_agent_action);


    CREATION_FUNCTION_VAR(poi_get_space_occupy_agent);
    CREATION_FUNCTION_VAR(poi_set_space_occupy_agent);
    CREATION_FUNCTION_VAR(poi_remove_space_occupy_agent);

    CREATION_FUNCTION_VAR(bitwise_or);
    CREATION_FUNCTION_VAR(bitwise_and);
    CREATION_FUNCTION_VAR(bitwise_xor);
    CREATION_FUNCTION_VAR(bitwise_and_not);
    CREATION_FUNCTION_VAR(dbg_print);

    CREATION_FUNCTION_VAR(get_agent_id);
    CREATION_FUNCTION_VAR(get_agent_position);
    CREATION_FUNCTION_VAR(get_agent_attitude);
    CREATION_FUNCTION_VAR(get_agent_latitude);
    CREATION_FUNCTION_VAR(get_agent_longitude);
    CREATION_FUNCTION_VAR(get_agent_relative_hgt);
    CREATION_FUNCTION_VAR(get_agent_speed);
    CREATION_FUNCTION_VAR(get_agent_runtime_t);
    CREATION_FUNCTION_VAR(get_agent_runtime_d);
    CREATION_FUNCTION_VAR(get_agent_speed_last_nonzero);

    CREATION_FUNCTION_VAR(get_agent_var_number);
    CREATION_FUNCTION_VAR(get_agent_var_string);
    CREATION_FUNCTION_VAR(set_agent_var_number);
    CREATION_FUNCTION_VAR(set_agent_var_location);
    CREATION_FUNCTION_VAR(set_agent_var_location_ex);
    CREATION_FUNCTION_VAR(set_agent_var_position);
    CREATION_FUNCTION_VAR(get_agent_var_location);
    CREATION_FUNCTION_VAR(get_agent_var_position);
    CREATION_FUNCTION_VAR(set_agent_var_string);
    CREATION_FUNCTION_VAR(set_agent_lifespan);
    CREATION_FUNCTION_VAR(get_agent_lifespan);
    CREATION_FUNCTION_VAR(get_agent_dyn_lifespan);

    CREATION_FUNCTION_VAR(agent_attach);
    CREATION_FUNCTION_VAR(agent_detach);
    CREATION_FUNCTION_VAR(agent_attach2);
    CREATION_FUNCTION_VAR(agent_detach2);
    CREATION_FUNCTION_VAR(agent_detach_to_wp);
    CREATION_FUNCTION_VAR(agent_detach2_to_wp);
    CREATION_FUNCTION_VAR(agent_detach_to_location);
    CREATION_FUNCTION_VAR(agent_detach2_to_location);
    CREATION_FUNCTION_VAR(get_agent_parent);
    CREATION_FUNCTION_VAR(get_agent_child);
    CREATION_FUNCTION_VAR(set_agent_childs_attach_to_other);



    CREATION_FUNCTION_VAR(smd_workingmode_set);
    CREATION_FUNCTION_VAR(smd_create_by_tmpl);
    CREATION_FUNCTION_VAR(is_contain_smd_create_by_tmpl);
    CREATION_FUNCTION_VAR(smd_create_by_tmpl_set_mode);
    CREATION_FUNCTION_VAR(smd_create_by_tmpl_set_mode_ex);
    CREATION_FUNCTION_VAR(set_agent_smd_adjust);
    CREATION_FUNCTION_VAR(smd_ctrl);
    CREATION_FUNCTION_VAR(str_startwith);
    CREATION_FUNCTION_VAR(str_endwith);
    CREATION_FUNCTION_VAR(str_contains);

    CREATION_FUNCTION_VAR(set_agent_var_strings_by_handling_agent_ids);
    CREATION_FUNCTION_VAR(set_target_handling_agent_ids);
    CREATION_FUNCTION_VAR(set_agent_var_strings_by_target_ids);
    CREATION_FUNCTION_VAR(set_agent_var_strings_by_graphroute_neighbors_ids);
    CREATION_FUNCTION_VAR(get_target_mean_location);
    CREATION_FUNCTION_VAR(get_agent_var_strings_element);
    CREATION_FUNCTION_VAR(get_agent_var_strings_length);

    CREATION_FUNCTION_VAR(get_agent_var_strings);
    CREATION_FUNCTION_VAR(get_agent_var_waypoints_element);
    CREATION_FUNCTION_VAR(get_agent_var_waypoints_length);
    CREATION_FUNCTION_VAR(get_agent_var_waypoints);
    CREATION_FUNCTION_VAR(get_agent_var_waypoints_stringreturn);
    CREATION_FUNCTION_VAR(set_agent_var_strings);
    CREATION_FUNCTION_VAR(set_agent_var_strings_element);
    CREATION_FUNCTION_VAR(set_agent_var_strings_element_insert);
    CREATION_FUNCTION_VAR(set_agent_var_strings_element_remove);
    CREATION_FUNCTION_VAR(set_agent_var_waypoints);
    CREATION_FUNCTION_VAR(set_agent_var_waypoints_element);
    CREATION_FUNCTION_VAR(set_agent_var_waypoints_element_insert);
    CREATION_FUNCTION_VAR(set_agent_var_waypoints_element_remove);

    CREATION_FUNCTION_VAR(protoc_set_param_str);
    CREATION_FUNCTION_VAR(protoc_set_param_int);
    CREATION_FUNCTION_VAR(protoc_set_param_double);
    CREATION_FUNCTION_VAR(protoc_set_param_bytes);
    CREATION_FUNCTION_VAR(protoc_get_param_str);
    CREATION_FUNCTION_VAR(protoc_get_param_int);
    CREATION_FUNCTION_VAR(protoc_get_param_double);
    CREATION_FUNCTION_VAR(protoc_get_param_bytes);

    CREATION_FUNCTION_VAR(dispatch_custom_msg_frame);

    CREATION_FUNCTION_VAR(is_formation_contains_agent);
    CREATION_FUNCTION_VAR(get_agent_formation_memberindex);
    CREATION_FUNCTION_VAR(get_agent_formation_memberinfo);
    CREATION_FUNCTION_VAR(get_formationinfo);
    CREATION_FUNCTION_VAR(set_agent_move_to_formation);
    CREATION_FUNCTION_VAR(set_agent_remove_from_formation);
    CREATION_FUNCTION_VAR(set_append_formation);
    CREATION_FUNCTION_VAR(set_remove_formation);
    CREATION_FUNCTION_VAR(set_update_agent_formation_memberindex);
    CREATION_FUNCTION_VAR(set_update_agent_formation_memberinfo);
    CREATION_FUNCTION_VAR(set_update_formationinfo);


private:
    iagnt::Instagent *m_agent;
};
}
#endif // STATEEVALUATORSPACE_H
