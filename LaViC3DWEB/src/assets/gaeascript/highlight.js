import {styleTags, tags as t} from "@lezer/highlight"


export const gaeaHighlight = styleTags({
  "for while do if else switch try catch finally return throw break continue default case": t.controlKeyword,
  "let var const and nand nor not or xor xnor mand mor acos acosh asin asinh atan atan2 atanh cos cosh cot csc sec sin sinc sinh tan tanh deg2rad rad2deg deg2grad grad2deg absolute_hgt relative_hgt latitude longitude get_agent_latitude get_agent_longitude get_agent_relative_hgt get_agent_runtime_d get_agent_runtime_t get_agent_speed get_agent_speed_last_nonzero speed set_speed set_agent_speed set_delay_trigger_agent_action set_delay_trigger_agent_speed action agent_attach agent_attach2 agent_detach agent_detach2 agent_speak commstack_send comm_send comm_upsert_contact dyn_feat dyn_progress dyn_shift end exit_navigation foo var_get_number var_set_number get_agent_var_d get_agent_var_number get_agent_var_string get_agent_var_strings_element get_agent_var_strings_length get_stopping_vicinity_dist get_target_mean_location get_target_modsig get_target_modsigs_size ib_register_aab is_missionable is_navigating is_target_known navigate plot_reset plot_show poi_get_space_occupy_agent poi_is_matching_keyword poi_remove_space_occupy_agent poi_set_space_occupy_agent poi_var_get_number poi_var_get_number_by_location poi_var_set_number protoc_get_param_bytes protoc_get_param_double protoc_get_param_int protoc_get_param_str protoc_set_param_bytes protoc_set_param_double protoc_set_param_int protoc_set_param_str schedule_is_resource_assigned schedule_recycle_resource schedule_take_resource set_agent_lifespan set_agent_var_d set_agent_var_number set_agent_var_string set_agent_var_strings_by_graphroute_neighbors_ids set_agent_var_strings_by_handling_agent_ids set_agent_var_strings_by_target_ids set_target_handling_agent_ids set_target_modsig smd_create_by smd_create_by_tmpl smd_create_with smd_ctrl smd_exists smd_operate_orient smd_operate_position smd_recycle smd_workingmode_set dbg_print dbl2str dbl2strex int2str str2dbl str2int str2longlong str2str str_contains str_endwith str_startwith bitwise_and bitwise_and_not bitwise_or bitwise_xor": t.definitionKeyword,
  "fbb_alon fbb_alat fbb_ahgt fbb_aref fbb_aid fbb_abdist fbb_usage fbb_modsig fbb_field fbb_poi_key fbb_bid fbb_blon fbb_blat fbb_bhgt fbb_bref fbb_event_type fbb_event_timestamp fbb_a_sensingid fbb_self_id fbb_self_iffcode fbb_a_iffcode fbb_b_iffcode fbb_sensorulidType fbb_entityulidType WAVE_PTY_USAGE_UNDEFINED WAVE_PTY_USAGE_ECHOSENSE WAVE_PTY_USAGE_INTFERNCE WAVE_PTY_USAGE_SUPRESSOR WAVE_PTY_USAGE_LASERBURN WAVE_PTY_USAGE_VIBRATION WAVE_PTY_USAGE_MCRWVBURN WAVE_PTY_USAGE_SHOCKWAVE WAVE_PTY_USAGE_DETECTION WAVE_PTY_USAGE_EXPLOSION WAVE_PTY_USAGE_SPACEOVRLP WAVE_PTY_USAGE___COMM___ WAVE_PTY_USAGE__INFRARED FMD_WKMD____SLEEP___ FMD_WKMD___SEARCH___ FMD_WKMD_COARSETRACK FMD_WKMD__FINETRACK_ FMD_WKMD___LOSTPRC__ FMD_WKMD_REFLECTION_ FMD_EVENT_TYPE_ADD_ FMD_EVENT_TYPE_REMOVE_ FMD_EVENT_TYPE_UPDATE_ AGENT_LIFESPAN_STATUS_VALID AGENT_LIFESPAN_STATUS_INVALID_STOP_STEP AGENT_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES": t.definitionKeyword,
  Label: t.labelName,
  "LineComment Hashbang": t.lineComment,
  BlockComment: t.blockComment,
  Number: t.number,
  String: t.string,
  ArithOp: t.arithmeticOperator,
  LogicOp: t.logicOperator,
  BitOp: t.bitwiseOperator,
  CompareOp: t.compareOperator,
  RegExp: t.regexp,
  Arrow: t.function(t.punctuation),
  ": Spread": t.punctuation,
    "( )": t.paren,
    "[ ]": t.squareBracket,
    "{ }": t.brace,
    "InterpolationStart InterpolationEnd": t.special(t.brace),
    ".": t.derefOperator,
    ", ;": t.separator,
    "@": t.meta,
})