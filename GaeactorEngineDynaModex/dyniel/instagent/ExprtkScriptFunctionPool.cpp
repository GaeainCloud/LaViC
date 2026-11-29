#include "ExprtkScriptFunctionPool.h"


namespace iagnt {
ExprtkScriptFunctionPool::ExprtkScriptFunctionPool(Instagent *_agent, QObject *parent)
    :QObject(nullptr),
    m_agent(_agent)
{
    init_functions(m_agent);
}

ExprtkScriptFunctionPool::~ExprtkScriptFunctionPool()
{
}

#define UPDATE_FUNCTION_AGENT(FUNCNAME) \
    this->scriptfunx_##FUNCNAME##_.set_mimo_func_accessible_agent(agent);

void ExprtkScriptFunctionPool::init_functions(Instagent *agent)
{
    UPDATE_FUNCTION_AGENT(absolute_hgt);
    UPDATE_FUNCTION_AGENT(action);
    UPDATE_FUNCTION_AGENT(end);
    UPDATE_FUNCTION_AGENT(exit_navigation);
    UPDATE_FUNCTION_AGENT(foo);
    UPDATE_FUNCTION_AGENT(get_agent_var_d);
    UPDATE_FUNCTION_AGENT(get_stopping_vicinity_dist);
    UPDATE_FUNCTION_AGENT(get_target_modsig);
    UPDATE_FUNCTION_AGENT(get_target_modsigs_size);
    UPDATE_FUNCTION_AGENT(is_missionable);
    UPDATE_FUNCTION_AGENT(is_navigating);
    UPDATE_FUNCTION_AGENT(set_navigating);
    UPDATE_FUNCTION_AGENT(is_target_known);
    UPDATE_FUNCTION_AGENT(navigate);
    UPDATE_FUNCTION_AGENT(relative_hgt);
    UPDATE_FUNCTION_AGENT(set_agent_var_d);
    UPDATE_FUNCTION_AGENT(set_speed);
    UPDATE_FUNCTION_AGENT(set_target_modsig);
    UPDATE_FUNCTION_AGENT(smd_create_with);
    UPDATE_FUNCTION_AGENT(smd_create_by);
    UPDATE_FUNCTION_AGENT(smd_exists);
    UPDATE_FUNCTION_AGENT(smd_field_tmpl_exists);
    UPDATE_FUNCTION_AGENT(smd_field_tmpl_create);
    UPDATE_FUNCTION_AGENT(smd_operate_orient);
    UPDATE_FUNCTION_AGENT(smd_operate_position);
    UPDATE_FUNCTION_AGENT(smd_field_tmpl_operate_position);
    UPDATE_FUNCTION_AGENT(smd_recycle);
    UPDATE_FUNCTION_AGENT(smd_field_tmpl_recycle);
    UPDATE_FUNCTION_AGENT(speed);
    UPDATE_FUNCTION_AGENT(dbl2str);
    UPDATE_FUNCTION_AGENT(dbl2strex);
    UPDATE_FUNCTION_AGENT(int2str);
    UPDATE_FUNCTION_AGENT(str2int);
    UPDATE_FUNCTION_AGENT(str2longlong);
    UPDATE_FUNCTION_AGENT(str2dbl);
    UPDATE_FUNCTION_AGENT(latitude);
    UPDATE_FUNCTION_AGENT(longitude);
    UPDATE_FUNCTION_AGENT(plot_reset);
    UPDATE_FUNCTION_AGENT(plot_show);

    UPDATE_FUNCTION_AGENT(poi_is_matching_keyword);
    UPDATE_FUNCTION_AGENT(poi_var_get_number);
    UPDATE_FUNCTION_AGENT(poi_var_set_number);
    UPDATE_FUNCTION_AGENT(comm_send);
    UPDATE_FUNCTION_AGENT(comm_upsert_contact);
    UPDATE_FUNCTION_AGENT(commstack_send);

    UPDATE_FUNCTION_AGENT(schedule_is_resource_assigned);
    UPDATE_FUNCTION_AGENT(schedule_take_resource);

    UPDATE_FUNCTION_AGENT(dyn_feat);
    UPDATE_FUNCTION_AGENT(dyn_shift);
    UPDATE_FUNCTION_AGENT(dyn_shift_mode);
    UPDATE_FUNCTION_AGENT(set_agent_dyn_shift);
    UPDATE_FUNCTION_AGENT(set_agent_dyn_shift_mode);
    UPDATE_FUNCTION_AGENT(get_agent_dyn_shift_mode);
    UPDATE_FUNCTION_AGENT(detach_to_dyn_shift_mode_params);
    UPDATE_FUNCTION_AGENT(detach_to_dyn_shift_mode_stringparams);
    UPDATE_FUNCTION_AGENT(dyn_progress);
    UPDATE_FUNCTION_AGENT(get_agent_waypointsindex);
    UPDATE_FUNCTION_AGENT(set_agent_dyn_shift_waypointsindex);

    UPDATE_FUNCTION_AGENT(set_agent_speed);
    UPDATE_FUNCTION_AGENT(set_agent_moving);
    UPDATE_FUNCTION_AGENT(set_delay_trigger_agent_speed);
    UPDATE_FUNCTION_AGENT(set_target_agent_speed);
    UPDATE_FUNCTION_AGENT(set_delay_trigger_target_agent_speed);
    UPDATE_FUNCTION_AGENT(set_delay_trigger_agent_action);


    UPDATE_FUNCTION_AGENT(poi_get_space_occupy_agent);
    UPDATE_FUNCTION_AGENT(poi_set_space_occupy_agent);
    UPDATE_FUNCTION_AGENT(poi_remove_space_occupy_agent);

    UPDATE_FUNCTION_AGENT(bitwise_or);
    UPDATE_FUNCTION_AGENT(bitwise_and);
    UPDATE_FUNCTION_AGENT(bitwise_xor);
    UPDATE_FUNCTION_AGENT(bitwise_and_not);
    UPDATE_FUNCTION_AGENT(dbg_print);


    UPDATE_FUNCTION_AGENT(get_agent_id);
    UPDATE_FUNCTION_AGENT(get_agent_position);
    UPDATE_FUNCTION_AGENT(get_agent_attitude);
    UPDATE_FUNCTION_AGENT(get_agent_latitude);
    UPDATE_FUNCTION_AGENT(get_agent_longitude);
    UPDATE_FUNCTION_AGENT(get_agent_relative_hgt);
    UPDATE_FUNCTION_AGENT(get_agent_speed);
    UPDATE_FUNCTION_AGENT(get_agent_runtime_t);
    UPDATE_FUNCTION_AGENT(get_agent_runtime_d);

    UPDATE_FUNCTION_AGENT(get_agent_speed_last_nonzero);

    UPDATE_FUNCTION_AGENT(get_agent_var_number);
    UPDATE_FUNCTION_AGENT(get_agent_var_string);
    UPDATE_FUNCTION_AGENT(set_agent_var_number);
    UPDATE_FUNCTION_AGENT(set_agent_var_string);
    UPDATE_FUNCTION_AGENT(set_agent_var_location);

    UPDATE_FUNCTION_AGENT(set_agent_var_location_ex);
    UPDATE_FUNCTION_AGENT(set_agent_var_position);
    UPDATE_FUNCTION_AGENT(get_agent_var_location);
    UPDATE_FUNCTION_AGENT(get_agent_var_position);
    UPDATE_FUNCTION_AGENT(set_agent_lifespan);
    UPDATE_FUNCTION_AGENT(get_agent_lifespan);
    UPDATE_FUNCTION_AGENT(get_agent_dyn_lifespan);



    UPDATE_FUNCTION_AGENT(agent_attach);
    UPDATE_FUNCTION_AGENT(agent_detach);
    UPDATE_FUNCTION_AGENT(agent_attach2);
    UPDATE_FUNCTION_AGENT(agent_detach2);
    UPDATE_FUNCTION_AGENT(agent_detach_to_wp);
    UPDATE_FUNCTION_AGENT(agent_detach2_to_wp);
    UPDATE_FUNCTION_AGENT(agent_detach_to_location);
    UPDATE_FUNCTION_AGENT(agent_detach2_to_location);
    UPDATE_FUNCTION_AGENT(get_agent_parent);
    UPDATE_FUNCTION_AGENT(get_agent_child);
    UPDATE_FUNCTION_AGENT(set_agent_childs_attach_to_other);

    UPDATE_FUNCTION_AGENT(smd_workingmode_set);
    UPDATE_FUNCTION_AGENT(smd_create_by_tmpl);
    UPDATE_FUNCTION_AGENT(is_contain_smd_create_by_tmpl);
    UPDATE_FUNCTION_AGENT(smd_create_by_tmpl_set_mode);
    UPDATE_FUNCTION_AGENT(smd_create_by_tmpl_set_mode_ex);
    UPDATE_FUNCTION_AGENT(set_agent_smd_adjust);
    UPDATE_FUNCTION_AGENT(smd_ctrl);

    UPDATE_FUNCTION_AGENT(str_startwith);
    UPDATE_FUNCTION_AGENT(str_endwith);
    UPDATE_FUNCTION_AGENT(str_contains);


    UPDATE_FUNCTION_AGENT(set_agent_var_strings_by_handling_agent_ids);
    UPDATE_FUNCTION_AGENT(set_target_handling_agent_ids);
    UPDATE_FUNCTION_AGENT(set_agent_var_strings_by_target_ids);
    UPDATE_FUNCTION_AGENT(set_agent_var_strings_by_graphroute_neighbors_ids);
    UPDATE_FUNCTION_AGENT(get_target_mean_location);
    UPDATE_FUNCTION_AGENT(get_agent_var_strings_element);
    UPDATE_FUNCTION_AGENT(get_agent_var_strings_length);
    UPDATE_FUNCTION_AGENT(get_agent_var_strings);
    UPDATE_FUNCTION_AGENT(get_agent_var_waypoints_element);
    UPDATE_FUNCTION_AGENT(get_agent_var_waypoints_length);
    UPDATE_FUNCTION_AGENT(get_agent_var_waypoints);    
    UPDATE_FUNCTION_AGENT(get_agent_var_waypoints_stringreturn);
    UPDATE_FUNCTION_AGENT(set_agent_var_strings);
    UPDATE_FUNCTION_AGENT(set_agent_var_strings_element);
    UPDATE_FUNCTION_AGENT(set_agent_var_strings_element_insert);
    UPDATE_FUNCTION_AGENT(set_agent_var_strings_element_remove);
    UPDATE_FUNCTION_AGENT(set_agent_var_waypoints);
    UPDATE_FUNCTION_AGENT(set_agent_var_waypoints_element);
    UPDATE_FUNCTION_AGENT(set_agent_var_waypoints_element_insert);
    UPDATE_FUNCTION_AGENT(set_agent_var_waypoints_element_remove);


    UPDATE_FUNCTION_AGENT(protoc_set_param_str);
    UPDATE_FUNCTION_AGENT(protoc_set_param_int);
    UPDATE_FUNCTION_AGENT(protoc_set_param_double);
    UPDATE_FUNCTION_AGENT(protoc_set_param_bytes);
    UPDATE_FUNCTION_AGENT(protoc_get_param_str);
    UPDATE_FUNCTION_AGENT(protoc_get_param_int);
    UPDATE_FUNCTION_AGENT(protoc_get_param_double);
    UPDATE_FUNCTION_AGENT(protoc_get_param_bytes);

    UPDATE_FUNCTION_AGENT(dispatch_custom_msg_frame);

    UPDATE_FUNCTION_AGENT(is_formation_contains_agent);
    UPDATE_FUNCTION_AGENT(get_agent_formation_memberindex);
    UPDATE_FUNCTION_AGENT(get_agent_formation_memberinfo);
    UPDATE_FUNCTION_AGENT(get_formationinfo);
    UPDATE_FUNCTION_AGENT(set_agent_move_to_formation);
    UPDATE_FUNCTION_AGENT(set_agent_remove_from_formation);
    UPDATE_FUNCTION_AGENT(set_append_formation);
    UPDATE_FUNCTION_AGENT(set_remove_formation);
    UPDATE_FUNCTION_AGENT(set_update_agent_formation_memberindex);
    UPDATE_FUNCTION_AGENT(set_update_agent_formation_memberinfo);
    UPDATE_FUNCTION_AGENT(set_update_formationinfo);
}


}


