#include "ScriptEngineMIMORef.h"
#include <QMap>
#include <QJsonArray>
#include "GengineCommon.h"
#include "ScriptContext.h"
#include "Instagent.h"
#include "../ExprtkScriptFunctionPool.h"
#include "easy/profiler.h"
#include "InstFieldMediaGlobals.h"

namespace iagnt {

ScriptEngineMIMORef::ScriptEngineMIMORef()
    :m_pExprtkScriptFunctionPool(nullptr)
{
    expression_mutex = new QReadWriteLock(QReadWriteLock::Recursive);
    //reset();
}

ScriptEngineMIMORef::~ScriptEngineMIMORef() {
	reset();

}

QJsonObject ScriptEngineMIMORef::dump_evaluator_variables()
{
    QJsonObject rdoubles;
    {
        QHash<QString, NUMERICAL_TYPE*>::iterator itor = var_pool_hash.begin();
        while(itor != var_pool_hash.end())
        {
            NUMERICAL_TYPE * ptr = itor.value();
            if(ptr)
            {
                rdoubles.insert(itor.key(), QJsonValue(*ptr));
            }
            itor++;
        }
    }

    QJsonObject rstrings;
    {
        QHash<QString,STRING_TYPE*>::iterator itor_str = str_pool_hash.begin();
        while(itor_str != str_pool_hash.end())
        {
            STRING_TYPE * ptr = itor_str.value();
            if(ptr)
            {
                rstrings.insert(itor_str.key(), QJsonValue(QString::fromStdString(*ptr)));
            }
            itor_str++;
        }
    }

    QJsonObject rvecs;
    for (auto var : this->vec_pool_) {
        auto v = this->vec_pool_[var.first];
        QJsonArray jv;
        for (auto d : *v) {
            jv.append(d);
        }
        rvecs.insert(QString::fromStdString(var.first), jv);
    }
    QJsonObject rjo;
    rjo["numbers"] = rdoubles;
    rjo["strings"] = rstrings;
    rjo["vectors"] = rvecs;
    return rjo;

}

#define ADD_FUNCTION(FUNCNAME) \
    if(m_pExprtkScriptFunctionPool) \
    { \
        symbol_table_.add_function(#FUNCNAME, m_pExprtkScriptFunctionPool->scriptfunx_##FUNCNAME##_); \
    }


void ScriptEngineMIMORef::add_default_functions_variables()
{
    ADD_FUNCTION(absolute_hgt);
    ADD_FUNCTION(action);
    ADD_FUNCTION(end);
    ADD_FUNCTION(exit_navigation);
    ADD_FUNCTION(foo);
    ADD_FUNCTION(get_agent_var_d);
    ADD_FUNCTION(get_stopping_vicinity_dist);
    ADD_FUNCTION(get_target_modsig);
    ADD_FUNCTION(get_target_modsigs_size);
    ADD_FUNCTION(is_missionable);
    ADD_FUNCTION(is_navigating);
    ADD_FUNCTION(set_navigating);
    ADD_FUNCTION(is_target_known);
    ADD_FUNCTION(navigate);
    ADD_FUNCTION(relative_hgt);
    ADD_FUNCTION(set_agent_var_d);
    ADD_FUNCTION(set_speed);
    ADD_FUNCTION(set_target_modsig);
    ADD_FUNCTION(smd_create_with);
    ADD_FUNCTION(smd_create_by);
    ADD_FUNCTION(smd_exists);
    ADD_FUNCTION(smd_field_tmpl_exists);
    ADD_FUNCTION(smd_field_tmpl_create);
    ADD_FUNCTION(smd_operate_orient);
    ADD_FUNCTION(smd_operate_position);
    ADD_FUNCTION(smd_field_tmpl_operate_position);
    ADD_FUNCTION(smd_recycle);
    ADD_FUNCTION(smd_field_tmpl_recycle);
    ADD_FUNCTION(speed);
    ADD_FUNCTION(dbl2str);
    ADD_FUNCTION(dbl2strex);
    ADD_FUNCTION(int2str);
    ADD_FUNCTION(str2int);
    ADD_FUNCTION(str2longlong);
    ADD_FUNCTION(str2dbl);
    ADD_FUNCTION(latitude);
    ADD_FUNCTION(longitude);
    ADD_FUNCTION(plot_reset);
    ADD_FUNCTION(plot_show);

    ADD_FUNCTION(poi_is_matching_keyword);
    ADD_FUNCTION(poi_var_get_number);
    ADD_FUNCTION(poi_var_set_number);
    ADD_FUNCTION(comm_send);
    ADD_FUNCTION(comm_upsert_contact);
    ADD_FUNCTION(commstack_send);


    ADD_FUNCTION(schedule_is_resource_assigned);
    ADD_FUNCTION(schedule_take_resource);

    ADD_FUNCTION(dyn_feat);
    ADD_FUNCTION(dyn_shift);
    ADD_FUNCTION(dyn_shift_mode);
    ADD_FUNCTION(set_agent_dyn_shift);
    ADD_FUNCTION(set_agent_dyn_shift_mode);
    ADD_FUNCTION(get_agent_dyn_shift_mode);
    ADD_FUNCTION(detach_to_dyn_shift_mode_params);
    ADD_FUNCTION(detach_to_dyn_shift_mode_stringparams);
    ADD_FUNCTION(dyn_progress);
    ADD_FUNCTION(get_agent_waypointsindex);
    ADD_FUNCTION(set_agent_dyn_shift_waypointsindex);

    ADD_FUNCTION(set_agent_speed);
    ADD_FUNCTION(set_agent_moving);
    ADD_FUNCTION(set_delay_trigger_agent_speed);
    ADD_FUNCTION(set_target_agent_speed);
    ADD_FUNCTION(set_delay_trigger_target_agent_speed);
    ADD_FUNCTION(set_delay_trigger_agent_action);


    ADD_FUNCTION(poi_get_space_occupy_agent);
    ADD_FUNCTION(poi_set_space_occupy_agent);
    ADD_FUNCTION(poi_remove_space_occupy_agent);

    ADD_FUNCTION(bitwise_or);
    ADD_FUNCTION(bitwise_and);
    ADD_FUNCTION(bitwise_xor);
    ADD_FUNCTION(bitwise_and_not);
    ADD_FUNCTION(dbg_print);


    ADD_FUNCTION(get_agent_id);
    ADD_FUNCTION(get_agent_position);
    ADD_FUNCTION(get_agent_attitude);
    ADD_FUNCTION(get_agent_latitude);
    ADD_FUNCTION(get_agent_longitude);
    ADD_FUNCTION(get_agent_relative_hgt);
    ADD_FUNCTION(get_agent_speed);
    ADD_FUNCTION(get_agent_runtime_t);
    ADD_FUNCTION(get_agent_runtime_d);
    ADD_FUNCTION(get_agent_speed_last_nonzero);

    ADD_FUNCTION(get_agent_var_number);
    ADD_FUNCTION(get_agent_var_string);
    ADD_FUNCTION(set_agent_var_number);
    ADD_FUNCTION(set_agent_var_string);
    ADD_FUNCTION(set_agent_var_location);
    ADD_FUNCTION(set_agent_var_location_ex);
    ADD_FUNCTION(set_agent_var_position);
    ADD_FUNCTION(get_agent_var_location);
    ADD_FUNCTION(get_agent_var_position);
    ADD_FUNCTION(set_agent_lifespan);

    ADD_FUNCTION(get_agent_lifespan);
    ADD_FUNCTION(get_agent_dyn_lifespan);


    ADD_FUNCTION(agent_attach);
    ADD_FUNCTION(agent_detach);
    ADD_FUNCTION(agent_attach2);
    ADD_FUNCTION(agent_detach2);
    ADD_FUNCTION(agent_detach_to_wp);
    ADD_FUNCTION(agent_detach2_to_wp);
    ADD_FUNCTION(agent_detach_to_location);
    ADD_FUNCTION(agent_detach2_to_location);
    ADD_FUNCTION(get_agent_parent);
    ADD_FUNCTION(get_agent_child);
    ADD_FUNCTION(set_agent_childs_attach_to_other);


    ADD_FUNCTION(smd_workingmode_set);
    ADD_FUNCTION(smd_create_by_tmpl);
    ADD_FUNCTION(is_contain_smd_create_by_tmpl);
    ADD_FUNCTION(smd_create_by_tmpl_set_mode);
    ADD_FUNCTION(smd_create_by_tmpl_set_mode_ex);
    ADD_FUNCTION(set_agent_smd_adjust);
    ADD_FUNCTION(smd_ctrl);

    ADD_FUNCTION(str_startwith);
    ADD_FUNCTION(str_endwith);
    ADD_FUNCTION(str_contains);

    ADD_FUNCTION(set_agent_var_strings_by_handling_agent_ids);
    ADD_FUNCTION(set_target_handling_agent_ids);
    ADD_FUNCTION(set_agent_var_strings_by_target_ids);
    ADD_FUNCTION(set_agent_var_strings_by_graphroute_neighbors_ids);
    ADD_FUNCTION(get_target_mean_location);
    ADD_FUNCTION(get_agent_var_strings_element);
    ADD_FUNCTION(get_agent_var_strings_length);
    ADD_FUNCTION(get_agent_var_strings);
    ADD_FUNCTION(get_agent_var_waypoints_element);
    ADD_FUNCTION(get_agent_var_waypoints_length);
    ADD_FUNCTION(get_agent_var_waypoints);
    ADD_FUNCTION(get_agent_var_waypoints_stringreturn);
    ADD_FUNCTION(set_agent_var_strings);
    ADD_FUNCTION(set_agent_var_strings_element);
    ADD_FUNCTION(set_agent_var_strings_element_insert);
    ADD_FUNCTION(set_agent_var_strings_element_remove);
    ADD_FUNCTION(set_agent_var_waypoints);
    ADD_FUNCTION(set_agent_var_waypoints_element);
    ADD_FUNCTION(set_agent_var_waypoints_element_insert);
    ADD_FUNCTION(set_agent_var_waypoints_element_remove);



    ADD_FUNCTION(protoc_set_param_str);
    ADD_FUNCTION(protoc_set_param_int);
    ADD_FUNCTION(protoc_set_param_double);
    ADD_FUNCTION(protoc_set_param_bytes);
    ADD_FUNCTION(protoc_get_param_str);
    ADD_FUNCTION(protoc_get_param_int);
    ADD_FUNCTION(protoc_get_param_double);
    ADD_FUNCTION(protoc_get_param_bytes);


    ADD_FUNCTION(dispatch_custom_msg_frame);


    ADD_FUNCTION(is_formation_contains_agent);
    ADD_FUNCTION(get_agent_formation_memberindex);
    ADD_FUNCTION(get_agent_formation_memberinfo);
    ADD_FUNCTION(get_formationinfo);
    ADD_FUNCTION(set_agent_move_to_formation);
    ADD_FUNCTION(set_agent_remove_from_formation);
    ADD_FUNCTION(set_append_formation);
    ADD_FUNCTION(set_remove_formation);
    ADD_FUNCTION(set_update_agent_formation_memberindex);
    ADD_FUNCTION(set_update_agent_formation_memberinfo);
    ADD_FUNCTION(set_update_formationinfo);


    symbol_table_.add_constant("WAVE_PTY_USAGE_UNDEFINED", ifldmd::WAVE_PTY_USAGE_UNDEFINED);
    symbol_table_.add_constant("WAVE_PTY_USAGE_ECHOSENSE", ifldmd::WAVE_PTY_USAGE_ECHOSENSE);
    symbol_table_.add_constant("WAVE_PTY_USAGE_INTFERNCE", ifldmd::WAVE_PTY_USAGE_INTFERNCE);
    symbol_table_.add_constant("WAVE_PTY_USAGE_SUPRESSOR", ifldmd::WAVE_PTY_USAGE_SUPRESSOR);
    symbol_table_.add_constant("WAVE_PTY_USAGE_LASERBURN", ifldmd::WAVE_PTY_USAGE_LASERBURN);
    symbol_table_.add_constant("WAVE_PTY_USAGE_VIBRATION", ifldmd::WAVE_PTY_USAGE_VIBRATION);
    symbol_table_.add_constant("WAVE_PTY_USAGE_MCRWVBURN", ifldmd::WAVE_PTY_USAGE_MCRWVBURN);
    symbol_table_.add_constant("WAVE_PTY_USAGE_SHOCKWAVE", ifldmd::WAVE_PTY_USAGE_SHOCKWAVE);
    symbol_table_.add_constant("WAVE_PTY_USAGE_DETECTION", ifldmd::WAVE_PTY_USAGE_DETECTION);
    symbol_table_.add_constant("WAVE_PTY_USAGE_EXPLOSION", ifldmd::WAVE_PTY_USAGE_EXPLOSION);
    symbol_table_.add_constant("WAVE_PTY_USAGE_SPACEOVRLP", ifldmd::WAVE_PTY_USAGE_SPACEOVLP);
    symbol_table_.add_constant("WAVE_PTY_USAGE___COMM___", ifldmd::WAVE_PTY_USAGE___COMM___);
    symbol_table_.add_constant("WAVE_PTY_USAGE__INFRARED", ifldmd::WAVE_PTY_USAGE__INFRARED);


    symbol_table_.add_constant("FMD_WKMD____SLEEP___", ifldmd::FMD_WKMD____SLEEP___);
    symbol_table_.add_constant("FMD_WKMD___SEARCH___", ifldmd::FMD_WKMD___SEARCH___);
    symbol_table_.add_constant("FMD_WKMD_COARSETRACK", ifldmd::FMD_WKMD_COARSETRACK);
    symbol_table_.add_constant("FMD_WKMD__FINETRACK_", ifldmd::FMD_WKMD__FINETRACK_);
    symbol_table_.add_constant("FMD_WKMD___LOSTPRC__", ifldmd::FMD_WKMD___LOSTPRC__);
    symbol_table_.add_constant("FMD_WKMD_REFLECTION_", ifldmd::FMD_WKMD_REFLECTION_);


    symbol_table_.add_constant("FMD_EVENT_TYPE_ADD_", E_EVENT_MODE_ADD);
    symbol_table_.add_constant("FMD_EVENT_TYPE_REMOVE_", E_EVENT_MODE_REMOVE);
    symbol_table_.add_constant("FMD_EVENT_TYPE_UPDATE_", E_EVENT_MODE_UPDATE);


    symbol_table_.add_constant("AGENT_LIFESPAN_STATUS_VALID", Instagent::E_LIFESPAN_STATUS_VALID);
    symbol_table_.add_constant("AGENT_LIFESPAN_STATUS_INVALID_STOP_STEP", Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP);
    symbol_table_.add_constant("AGENT_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES", Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES);
    symbol_table_.add_constant("AGENT_LIFESPAN_STATUS_INVALID", Instagent::E_LIFESPAN_STATUS_INVALID);
    symbol_table_.add_constant("AGENT_LIFESPAN_STATUS_CLEAR_RES", Instagent::E_LIFESPAN_STATUS_CLEAR_RES);

    symbol_table_.add_constant("AGENT_DYN_LIFESPAN_STATUS_WORKING", iagnt::AgentLifeSpanWorking);
    symbol_table_.add_constant("AGENT_DYN_LIFESPAN_STATUS_EXITED", iagnt::AgentLifeSpanExited);
    symbol_table_.add_constant("AGENT_DYN_LIFESPAN_STATUS_INVALID", iagnt::AgentLifeSpanInValid);

    symbol_table_.add_constant("DYN_SHIFT_MODE_SHIFT_WPK_DIRECT", E_DYN_SHIFT_DEAL_MODE_SHIFT_WPK_DIRECT);
    symbol_table_.add_constant("DYN_SHIFT_MODE_SHIFT_WPK_WITH_PREPARE_MODE", E_DYN_SHIFT_DEAL_MODE_SHIFT_WPK_WITH_PREPARE_MODE);
    symbol_table_.add_constant("DYN_SHIFT_MODE_SHIFT_TAGENT_WPS", E_DYN_SHIFT_DEAL_MODE_SHIFT_TAGENT_WPS);
    symbol_table_.add_constant("DYN_SHIFT_MODE_SHIFT_TARGET_WPS", E_DYN_SHIFT_DEAL_MODE_SHIFT_TARGET_WPS);
    symbol_table_.add_constant("DYN_SHIFT_MODE_SHIFT_TARGET_WPS_WITH_PREPARE_MODE", E_DYN_SHIFT_DEAL_MODE_SHIFT_TARGET_WPS_WITH_PREPARE_MODE);
    symbol_table_.add_constant("DYN_SHIFT_DEAL_MODE_SHIFT_TARGET_WPS_WITH_CUR_POS", E_DYN_SHIFT_DEAL_MODE_SHIFT_TARGET_WPS_WITH_CUR_POS);
    symbol_table_.add_constant("DYN_SHIFT_DEAL_MODE_SHIFT_TARGET_WPS_WITH_CUR_POS_WITH_PREPARE_MODE", E_DYN_SHIFT_DEAL_MODE_SHIFT_TARGET_WPS_WITH_CUR_POS_WITH_PREPARE_MODE);




    symbol_table_.add_constant("GET_PARENT_MODE_CUR", E_AGENT_GET_PARENT_MODE_CUR);
    symbol_table_.add_constant("GET_PARENT_MODE_PREV", E_AGENT_GET_PARENT_MODE_PREV);

    symbol_table_.add_constant("GET_POSITION_MODE_CUR", E_AGENT_GET_POSITION_MODE_CUR);
    symbol_table_.add_constant("GET_POSITION_MODE_PREV", E_AGENT_GET_POSITION_MODE_PREV);

    symbol_table_.add_constant("GET_ATTITUDE_MODE_CUR", E_AGENT_GET_ATTITUDE_MODE_CUR);
    symbol_table_.add_constant("GET_ATTITUDE_MODE_PREV", E_AGENT_GET_ATTITUDE_MODE_PREV);


    symbol_table_.add_constant("DETACH_TO_DYN_SHIFT_MODE_PARAMS_ORDER", E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_ORDER);
    symbol_table_.add_constant("DETACH_TO_DYN_SHIFT_MODE_PARAMS_IMMEDIATELY", E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_IMMEDIATELY);


    symbol_table_.add_constant("SCRIPT_BOOL_FALSE", E_SCRIPT_BOOL_TYPE_FALSE);
    symbol_table_.add_constant("SCRIPT_BOOL_TRUE", E_SCRIPT_BOOL_TYPE_TRUE);




    symbol_table_.add_constants();

    auto add_const_string_variables=[&](const std::string &stringvar_name, const std::string &s)
    {
        m_const_string.insert(std::make_pair(stringvar_name, s));
        symbol_table_.add_stringvar(stringvar_name, m_const_string.at(stringvar_name), true);
    };

    add_const_string_variables("AGENT_SMD_ADHUST_PCH", AGENT_SMD_ADHUST_PCH);
    add_const_string_variables("AGENT_SMD_ADHUST_AZM", AGENT_SMD_ADHUST_AZM);
    add_const_string_variables("AGENT_SMD_ADHUST_DPCH", AGENT_SMD_ADHUST_DPCH);
    add_const_string_variables("AGENT_SMD_ADHUST_DAZM", AGENT_SMD_ADHUST_DAZM);
    add_const_string_variables("AGENT_SMD_ADHUST_RADIUS", AGENT_SMD_ADHUST_RADIUS);


    add_const_string_variables("AGENT_MOVING_RESUME", AGENT_MOVING_RESUME);
    add_const_string_variables("AGENT_MOVING_PAUSE", AGENT_MOVING_PAUSE);

    add_const_string_variables("COMM_SEND_WAYPOINTS", COMM_SEND_WAYPOINTS);
    add_const_string_variables("COMM_SEND_VARIABLES", COMM_SEND_VARIABLES);
    add_const_string_variables("COMM_SEND_DYNAMICS", COMM_SEND_DYNAMICS);
    add_const_string_variables("COMM_SEND_ACTIONS", COMM_SEND_ACTIONS);

    add_const_string_variables("FORMATION_SIG", FORMATION_SIG);
    add_const_string_variables("FORMATION_CODE", FORMATION_CODE);
    add_const_string_variables("FORMATION_NAME", FORMATION_NAME);
    add_const_string_variables("FORMATION_NAMEI18N", FORMATION_NAMEI18N);
    add_const_string_variables("FORMATION_PATTERN", FORMATION_PATTERN);
    add_const_string_variables("FORMATION_PATTERNPARAMS", FORMATION_PATTERNPARAMS);

    add_const_string_variables("FORMATION_MAINROOT", FORMATION_MAINROOT);
    add_const_string_variables("FORMATION_ISMAINROOT", FORMATION_ISMAINROOT);
    add_const_string_variables("FORMATION_MEMBERINFO_AGENTOFFSETX", FORMATION_MEMBERINFO_AGENTOFFSETX);
    add_const_string_variables("FORMATION_MEMBERINFO_AGENTOFFSETY", FORMATION_MEMBERINFO_AGENTOFFSETY);
    add_const_string_variables("FORMATION_MEMBERINFO_AGENTOFFSETZ", FORMATION_MEMBERINFO_AGENTOFFSETZ);
    add_const_string_variables("FORMATION_MEMBERINFO_MEMBERINDEX", FORMATION_MEMBERINFO_MEMBERINDEX);
    add_const_string_variables("FORMATION_MEMBERINFO_MEMBERLEVELPATH", FORMATION_MEMBERINFO_MEMBERLEVELPATH);


    add_const_string_variables("FORMATION_GET_SIZE", FORMATION_GET_SIZE);
    add_const_string_variables("FORMATION_ELEMENT_SIG", FORMATION_ELEMENT_SIG);
    add_const_string_variables("FORMATION_ELEMENT_CODE", FORMATION_ELEMENT_CODE);

    add_const_string_variables("SCRIPT_ID", QString::number(m_scriptid).toStdString());
    add_const_string_variables("SCRIPT_KEYWORD", m_script_keyword.toStdString());
}



void ScriptEngineMIMORef::reset() {
    QWriteLocker locker(expression_mutex);
    expression_.release();
    symbol_table_.clear();
}

bool ScriptEngineMIMORef::has_variable(const STRING_TYPE &var_name)
{

    bool ret = false;
    QHash<QString, NUMERICAL_TYPE*>::const_iterator const_itor  = var_pool_hash.constFind(QString::fromStdString(var_name));
    if(const_itor != var_pool_hash.constEnd())
    {
        ret = true;
    }
    return ret;
}

bool ScriptEngineMIMORef::has_variable_qstring(const QString &var_name)
{
    bool ret = false;
    QHash<QString, NUMERICAL_TYPE*>::const_iterator const_itor  = var_pool_hash.constFind(var_name);
    if(const_itor != var_pool_hash.constEnd())
    {
        ret = true;
    }
    return ret;
}

bool ScriptEngineMIMORef::has_variable_and_get_variable_qstring(const QString &var_name, double &retval)
{
    bool ret = false;
    retval = EPSILON_12;

    QHash<QString, NUMERICAL_TYPE*>::const_iterator const_itor  = var_pool_hash.constFind(var_name);
    if(const_itor != var_pool_hash.constEnd())
    {
        NUMERICAL_TYPE * ptr = const_itor.value();
        if(ptr)
        {
            ret = true;
            retval = *ptr;
        }
    }
    return ret;
}


bool ScriptEngineMIMORef::has_vector(const std::string &var_name)
{
    return this->vec_pool_.find(var_name) != vec_pool_.end();
}

bool ScriptEngineMIMORef::has_string(const STRING_TYPE &var_name)
{
    return str_pool_hash.constFind(QString(var_name.c_str())) != str_pool_hash.constEnd();
}

bool ScriptEngineMIMORef::has_string_qstring(const QString &var_name)
{
    return str_pool_hash.constFind(var_name) != str_pool_hash.constEnd();
}

bool ScriptEngineMIMORef::has_string_and_get_string_qstring(const QString &var_name, QString &retval)
{
    bool ret = false;
    retval = "";

    QHash<QString,STRING_TYPE*>::iterator itor_str  = str_pool_hash.find(var_name);
    if(itor_str != str_pool_hash.end())
    {
        STRING_TYPE * ptr = itor_str.value();
        if(ptr)
        {
            ret = true;
            retval = QString::fromStdString(*ptr);
        }
    }
    return ret;
}

bool ScriptEngineMIMORef::has_string_and_get_string(const QString &var_name, std::string &retval)
{
    bool ret = false;
    retval = "";

    QHash<QString,STRING_TYPE*>::iterator itor_str  = str_pool_hash.find(var_name);
    if(itor_str != str_pool_hash.end())
    {
        STRING_TYPE * ptr = itor_str.value();
        if(ptr)
        {
            ret = true;
            retval = *ptr;
        }
    }
    return ret;
}


void ScriptEngineMIMORef::add_variable_qstring(const QString &var_name, double *&x)
{
    add_variable_ptr(var_name, x);
}

void ScriptEngineMIMORef::add_variable_qstring(const QString &var_name, std::string*&s)
{
    add_variable_ptr(var_name, s);
}

void ScriptEngineMIMORef::add_function_ptr(ExprtkScriptFunctionPool *ptr)
{
    if(ptr)
    {
        //std::cout<<"add function"<<function_name.toStdString()<<std::endl;
        m_pExprtkScriptFunctionPool = ptr;

        // attention here
        //symbol_table_.add_function(function_name.toStdString(), *ptr);
    }
}

void ScriptEngineMIMORef::add_vector(const STRING_TYPE &vecname, std::vector<NUMERICAL_TYPE>*& v)
{
    if(nullptr == v)
    {
        return;
    }
    if (v->size() == 0) {
        *v = std::vector<double>(2);
    }
    vec_pool_[vecname] = v;
    symbol_table_.add_vector(vecname, *v);
}

void ScriptEngineMIMORef::add_positionvariable_qstring(const QString &var_name, POSITION_TYPE*& ptr)
{
    POSITION_TYPE * dptr = reinterpret_cast<POSITION_TYPE*>(ptr);
    if(dptr)
    {
        position_pool_hash[var_name] = ptr;
        symbol_table_.add_vector(var_name.toStdString(), ptr->data);
    }
}

void ScriptEngineMIMORef::add_locationvariable_qstring(const QString &var_name, LOCATION_TYPE*& ptr)
{
    LOCATION_TYPE * dptr = reinterpret_cast<LOCATION_TYPE*>(ptr);
    if(dptr)
    {
        location_pool_hash[var_name] = ptr;
        symbol_table_.add_vector(var_name.toStdString(), ptr->data);
    }
}

void ScriptEngineMIMORef::add_waypointvariable_qstring(const QString &var_name, WAYPOINT_TYPE *&ptr)
{
    WAYPOINT_TYPE * dptr = reinterpret_cast<WAYPOINT_TYPE*>(ptr);
    if(dptr)
    {
        waypoints_pool_hash[var_name] = ptr;
        symbol_table_.add_vector(var_name.toStdString(), ptr->data);
    }
}

double ScriptEngineMIMORef::get_variable(const std::string &var_name)
{
    return get_variable_qstring_ptr<NUMERICAL_TYPE>(QString::fromStdString(var_name));
}

double ScriptEngineMIMORef::get_variable_qstring(const QString &var_name)
{
    return get_variable_qstring_ptr<NUMERICAL_TYPE>(var_name);
}

std::string ScriptEngineMIMORef::get_variable_str(const std::string &var_name)
{
#ifdef WIN32
    return get_variable_qstring_ptr<STRING_TYPE>(QString::fromStdString(var_name));
#else
    return get_variable_qstring_ptr(QString::fromStdString(var_name));
#endif
}

QString ScriptEngineMIMORef::get_variable_str_qstring(const QString &var_name)
{
#ifdef WIN32
    return QString::fromStdString(get_variable_qstring_ptr<STRING_TYPE>(var_name));
#else
    return QString::fromStdString(get_variable_qstring_ptr(var_name));
#endif

}


std::vector<NUMERICAL_TYPE> *ScriptEngineMIMORef::get_variable_vec(const STRING_TYPE &vec_name)
{
    std::unordered_map<std::string, std::vector<NUMERICAL_TYPE>*>::iterator itor_str  = vec_pool_.find(vec_name);
    if(itor_str != vec_pool_.end())
    {
        std::vector<NUMERICAL_TYPE> * ptr = itor_str->second;
        if(ptr)
        {
            return ptr;
        }
    }
    return nullptr;
}


POSITION_TYPE ScriptEngineMIMORef::get_positionvariable_qstring(const QString &var_name)
{
    POSITION_TYPE ret;
    memset(&ret,0,sizeof(ret));
    QHash<QString, POSITION_TYPE*>::iterator itor_str  = position_pool_hash.find(var_name);
    if(itor_str != position_pool_hash.end())
    {
        POSITION_TYPE * ptr = itor_str.value();
        if(ptr)
        {
            ret = *ptr;
        }
    }
    return ret;
}



LOCATION_TYPE ScriptEngineMIMORef::get_locationvariable_qstring(const QString &var_name)
{
    LOCATION_TYPE ret;
    memset(&ret,0,sizeof(ret));

    QHash<QString, LOCATION_TYPE*>::iterator itor_str  = location_pool_hash.find(var_name);
    if(itor_str != location_pool_hash.end())
    {
        LOCATION_TYPE * ptr = itor_str.value();
        if(ptr)
        {
            ret = *ptr;
        }
    }
    return ret;
}



WAYPOINT_TYPE ScriptEngineMIMORef::get_waypointvariable_qstring(const QString &var_name)
{
    WAYPOINT_TYPE ret;
    memset(&ret,0,sizeof(ret));
    QHash<QString, WAYPOINT_TYPE*>::iterator itor_str  = waypoints_pool_hash.find(var_name);
    if(itor_str != waypoints_pool_hash.end())
    {
        WAYPOINT_TYPE * ptr = itor_str.value();
        if(ptr)
        {
            ret = *ptr;
        }
    }
    return ret;
}

void ScriptEngineMIMORef::remove_variable_qstring(const QString &var_name, double*& x)
{
    auto itor = var_pool_hash.find(var_name);
    if(itor != var_pool_hash.end())
    {
        symbol_table_.remove_variable(var_name.toStdString());
    }
}

void ScriptEngineMIMORef::remove_variable_qstring(const QString &var_name, std::string*& s)
{
    auto itor = str_pool_hash.find(var_name);
    if(itor != str_pool_hash.end())
    {
        symbol_table_.remove_stringvar(var_name.toStdString());
    }
}

void ScriptEngineMIMORef::remove_positionvariable_qstring(const QString &var_name, POSITION_TYPE*& x)
{
    auto itor = position_pool_hash.find(var_name);
    if(itor != position_pool_hash.end())
    {
        symbol_table_.remove_vector(var_name.toStdString());
    }
}

void ScriptEngineMIMORef::remove_locationvariable_qstring(const QString &var_name, LOCATION_TYPE*& x)
{
    auto itor = location_pool_hash.find(var_name);
    if(itor != location_pool_hash.end())
    {
        symbol_table_.remove_vector(var_name.toStdString());
    }
}

void ScriptEngineMIMORef::remove_waypointvariable_qstring(const QString &var_name, WAYPOINT_TYPE*& x)
{
    auto itor = waypoints_pool_hash.find(var_name);
    if(itor != waypoints_pool_hash.end())
    {
        symbol_table_.remove_vector(var_name.toStdString());
    }
}

void ScriptEngineMIMORef::set_expression(const QString &expr) {
    this->expression_string_ = expr.toStdString();
}

bool ScriptEngineMIMORef::engage(QStringList &error)
{
    //////////////////////////////////////////////////////////////////////////////////////////////////////
    add_default_functions_variables();
    //////////////////////////////////////////////////////////////////////////////////////////////////////
    QWriteLocker locker(expression_mutex);
    expression_.register_symbol_table(symbol_table_);
//    std::cout<<" expression_string_ "<<expression_string_<<"\n";
    bool parse_result = parser_.compile(expression_string_, expression_);
    if (!parse_result)
    {
        QStringList error_;
        error_.push_back(QString("Expression: \n-------------------------\n%1\n-------------------------").arg(QString::fromStdString(expression_string_)));
        error_.push_back(QString("errors count: %1 ").arg(parser_.error_count()));
        std::stringstream ss0;
        for (std::size_t i = 0; i < parser_.error_count(); ++i)
        {
            error_t error = parser_.get_error(i);
            error_.push_back("-----------------------");
            error_.push_back(QString("error_index: %1 ").arg(i));
            error_.push_back(QString("token_type: %1 [%2]").arg(error.token.type).arg(QString::fromStdString(exprtk::lexer::token::to_str(error.token.type))));
            error_.push_back(QString("token_value: %1 ").arg(QString::fromStdString(error.token.value)));
            error_.push_back(QString("token_position: %1 ").arg(error.token.position));
            error_.push_back(QString("mode: [%1] ").arg(QString::fromStdString(exprtk::parser_error::to_str(error.mode))));
            error_.push_back(QString("diagnostic: [%1] ").arg(QString::fromStdString(error.diagnostic)));
//            error_.push_back(QString("src_location: [%1] ").arg(QString::fromStdString(error.src_location)));
//            error_.push_back(QString("error_line: [%1] ").arg(QString::fromStdString(error.error_line)));
//            error_.push_back(QString("line_no: [%1] ").arg(error.line_no));
//            error_.push_back(QString("column_no: [%1] ").arg(error.column_no));
        }

        std::cout << error_.join("\n").toStdString() << std::endl;
        error.append(error_);
        return false;
    }
    return true;
}

void ScriptEngineMIMORef::evaluate()
{
    EASY_FUNCTION(profiler::colors::DarkBrown)

    QReadLocker locker(expression_mutex);
    expression_.value();
}

void ScriptEngineMIMORef::set_script_id(const uint64_t &_scriptid)
{
    m_scriptid = _scriptid;
}

void ScriptEngineMIMORef::set_script_keyword(const QString& _script_keyword)
{
    m_script_keyword = _script_keyword;
}

}
