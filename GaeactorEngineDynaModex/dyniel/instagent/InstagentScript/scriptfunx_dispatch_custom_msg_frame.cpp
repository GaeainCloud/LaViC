#include "scriptfunx_dispatch_custom_msg_frame.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "proto/protoc/CustomTransInfo.pb.h"


#include "easy/profiler.h"

#define GET_DOUBLE_VARIABLE(VARIABLE_NAME)  \
{\
    if(param_name == keys.key_##VARIABLE_NAME)\
    {\
        double d_default = 0.0;\
        agent->get_evaluator_double_val(keys.key_##VARIABLE_NAME, d_default);\
        auto element = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, param_name.toStdString(), QString::number(d_default).toStdString());\
        vals.push_back(std::move(element));\
        continue;\
    }\
}

#define GET_STRING_VARIABLE(VARIABLE_NAME)  \
{\
    if(param_name == keys.key_##VARIABLE_NAME)\
    {\
        std::string str_default ="";\
        agent->get_evaluator_string_val(keys.key_##VARIABLE_NAME, str_default);\
        auto element = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, param_name.toStdString(), str_default);\
        vals.push_back(std::move(element));\
        continue;\
    }\
}


double iagnt::scriptfunx_dispatch_custom_msg_frame::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 7) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    def_sfx_extract_vector;
    def_sfx_extract_number;

    const auto agentidstr  = sfx_extract_qstring(0);
    const auto messagecode = sfx_extract_integer(1);
    const auto params      = sfx_extract_qstring(2);
    const auto dvalues     = parameters[3];
    const auto mode        = sfx_extract_integer(4);
    generic_type& errorgt  = parameters[5];
    const auto dbgcode = sfx_extract_integer(6);


    Instagent * agent = nullptr;
    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
    }

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_dispatch_custom_msg_frame" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto varpool = agent->varpool();
    if (!varpool) {
        double td = 3;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto append_val_from_varpool=[&varpool,&errorgt](std::vector<std::tuple<UINT32, std::string, std::string>>& vals, const QString& var_name)-> int
    {

        AgentVardefType varType = varpool->varType(var_name);
        switch (varType)
        {
        case iagnt::AGENT_VARDEF_NUMBER:
        {
            double retval;
            // 设定参数
            bool bok = varpool->get_var_data<double>(var_name, retval);

            if (!bok) {
                double td = 4;
                memcpy(errorgt.data, &td, sizeof(td));
                return 0;
            }

            auto element = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, var_name.toStdString(), QString::number(retval).toStdString());
            vals.push_back(std::move(element));
        }
        break;
        case iagnt::AGENT_VARDEF_INTEGER:
        {
            int32_t retval;
            // 设定参数
            bool bok = varpool->get_var_data<int32_t>(var_name, retval);

            if (!bok) {
                double td = 4;
                memcpy(errorgt.data, &td, sizeof(td));
                return 0;
            }

            auto element = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_INTEGER, var_name.toStdString(), QString::number(retval).toStdString());
            vals.push_back(std::move(element));
        }
        break;

        case iagnt::AGENT_VARDEF_STRING:
        {
            QString retval;
            // 设定参数
            bool bok = varpool->get_var_data_string(var_name,retval);
            if (!bok) {
                double td = 4;
                memcpy(errorgt.data, &td, sizeof(td));
                return 0;
            }
            auto element = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, var_name.toStdString(), retval.toStdString());
            vals.push_back(std::move(element));
        }
        break;

        case iagnt::AGENT_VARDEF_BYTES:
        {

        }
        break;

        case iagnt::AGENT_VARDEF_STRINGS:
        {
            QStringList retval;
            // 设定参数
            bool bok = varpool->get_var_data_stringlist(var_name,retval);
            if (!bok) {
                double td = 4;
                memcpy(errorgt.data, &td, sizeof(td));
                return 0;
            }
            for (int i = 0; i < retval.size(); i++)
            {
                auto element = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, var_name.toStdString()+"_"+QString::number(i).toStdString(), retval.at(i).toStdString());
                vals.push_back(std::move(element));
            }
        }
        break;

        case iagnt::AGENT_VARDEF_POSITION:
        {
            double x;
            double y;
            double z;
            double pso_sim_timestamp;
            bool bok = varpool->get_var_data_position(var_name,x,y,z,pso_sim_timestamp);
            if (!bok) {
                double td = 4;
                memcpy(errorgt.data, &td, sizeof(td));
                return 0;
            }
            auto element_x = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, var_name.toStdString()+"_x", QString::number(x).toStdString());
            vals.push_back(std::move(element_x));

            auto element_y = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, var_name.toStdString()+"_y", QString::number(y).toStdString());
            vals.push_back(std::move(element_y));


            auto element_z = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, var_name.toStdString()+"_z", QString::number(z).toStdString());
            vals.push_back(std::move(element_z));


            auto element_pos_sim_timestamp = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, var_name.toStdString()+"_sim_t", QString::number(pso_sim_timestamp).toStdString());
            vals.push_back(std::move(element_pos_sim_timestamp));

        }
        break;

        case iagnt::AGENT_VARDEF_LOCATION:
        {
            double lon;
            double lat;
            double hgt;
            int ref;
            double loc_sim_timestamp;
            bool bok = varpool->get_var_data_location(var_name, lon, lat, hgt, ref, loc_sim_timestamp);
            if (!bok) {
                double td = 4;
                memcpy(errorgt.data, &td, sizeof(td));
                return 0;
            }
            auto element_lon = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, var_name.toStdString()+"_lon", QString::number(lon).toStdString());
            vals.push_back(std::move(element_lon));

            auto element_lat = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, var_name.toStdString()+"_lat", QString::number(lat).toStdString());
            vals.push_back(std::move(element_lat));


            auto element_hgt = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, var_name.toStdString()+"_hgt", QString::number(hgt).toStdString());
            vals.push_back(std::move(element_hgt));

            auto element_ref = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_INTEGER, var_name.toStdString()+"_ref", QString::number(ref).toStdString());
            vals.push_back(std::move(element_ref));


            auto element_loc_sim_timestamp = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, var_name.toStdString()+"_sim_t", QString::number(loc_sim_timestamp).toStdString());
            vals.push_back(std::move(element_loc_sim_timestamp));
        }
        break;

        case iagnt::AGENT_VARDEF_WAYPOINTS :
        {

        }
        break;
        default:
            break;
        }
        return 1;
    };

    std::vector<std::tuple<UINT32, std::string, std::string> > vals;

    if(mode == 1)
    {
        auto param_names = params.split(":");
        if(param_names.size() > 1)
        {
//            auto ok = false;
//            auto param_values = sfx_extract_vector(3, ok);
//            if (param_names.size() != param_values.size()) {
//                double td = 7003;
//                memcpy(errorgt.data, &td, sizeof(td));
//                return td;
//            }

            for (auto iupdate = 0, nupdates = param_names.size(); iupdate < nupdates; ++iupdate)
            {
                const auto& param_name = param_names[iupdate];
                if(param_name.startsWith("fbb_"))
                {
                    EvaluatorKeys keys;
                    {
                        GET_DOUBLE_VARIABLE(fbb_alat);
                        GET_DOUBLE_VARIABLE(fbb_ahgt);
                        GET_DOUBLE_VARIABLE(fbb_abdist);
                        GET_DOUBLE_VARIABLE(fbb_asimtime);

                        GET_DOUBLE_VARIABLE(fbb_blon);
                        GET_DOUBLE_VARIABLE(fbb_blat);
                        GET_DOUBLE_VARIABLE(fbb_bhgt);
                        GET_DOUBLE_VARIABLE(fbb_bsimtime);

                        GET_DOUBLE_VARIABLE(fbb_event_type);
                        GET_DOUBLE_VARIABLE(fbb_event_timestamp);

                        GET_DOUBLE_VARIABLE(fbb_sensorulidType);
                        GET_DOUBLE_VARIABLE(fbb_entityulidType);
                    }

                    {
                        GET_STRING_VARIABLE(fbb_bref);
                        GET_STRING_VARIABLE(fbb_a_sensingid);

                        GET_STRING_VARIABLE(fbb_aref);
                        GET_STRING_VARIABLE(fbb_aid);
                        GET_STRING_VARIABLE(fbb_usage);
                        GET_STRING_VARIABLE(fbb_modsig);
                        GET_STRING_VARIABLE(fbb_field);

                        GET_STRING_VARIABLE(fbb_poi_key);
                        GET_STRING_VARIABLE(fbb_bid);

                        GET_STRING_VARIABLE(fbb_self_id);
                        GET_STRING_VARIABLE(fbb_self_iffcode);
                        GET_STRING_VARIABLE(fbb_a_iffcode);
                        GET_STRING_VARIABLE(fbb_b_iffcode);
                    }
                }
                else
                {
                    if(!append_val_from_varpool(vals, param_name))
                    {
                        return 0;
                    }
                }
            }
        }
        else
        {
            const auto& param_name = params;
            if(!append_val_from_varpool(vals, param_name))
            {
                return 0;
            }
        }
    }
    else
    {
        auto param_names = params.split(":");
        if(param_names.size() > 1)
        {
            if(dvalues.type == generic_type::e_vector)
            {
                auto ok = false;
                auto param_values = sfx_extract_vector(3, ok);
                if (param_names.size() != param_values.size()) {
                    double td = 7003;
                    memcpy(errorgt.data, &td, sizeof(td));
                    return td;
                }
                for (auto iupdate = 0, nupdates = param_names.size(); iupdate < nupdates; ++iupdate)
                {
                    const auto& param_name = param_names[iupdate];
                    if(param_name.startsWith("fbb_"))
                    {
                        EvaluatorKeys keys;
                        {
                            GET_DOUBLE_VARIABLE(fbb_alat);
                            GET_DOUBLE_VARIABLE(fbb_ahgt);
                            GET_DOUBLE_VARIABLE(fbb_abdist);
                            GET_DOUBLE_VARIABLE(fbb_asimtime);

                            GET_DOUBLE_VARIABLE(fbb_blon);
                            GET_DOUBLE_VARIABLE(fbb_blat);
                            GET_DOUBLE_VARIABLE(fbb_bhgt);
                            GET_DOUBLE_VARIABLE(fbb_bsimtime);

                            GET_DOUBLE_VARIABLE(fbb_event_type);
                            GET_DOUBLE_VARIABLE(fbb_event_timestamp);

                            GET_DOUBLE_VARIABLE(fbb_sensorulidType);
                            GET_DOUBLE_VARIABLE(fbb_entityulidType);
                        }

                        {
                            GET_STRING_VARIABLE(fbb_bref);
                            GET_STRING_VARIABLE(fbb_a_sensingid);

                            GET_STRING_VARIABLE(fbb_aref);
                            GET_STRING_VARIABLE(fbb_aid);
                            GET_STRING_VARIABLE(fbb_usage);
                            GET_STRING_VARIABLE(fbb_modsig);
                            GET_STRING_VARIABLE(fbb_field);

                            GET_STRING_VARIABLE(fbb_poi_key);
                            GET_STRING_VARIABLE(fbb_bid);

                            GET_STRING_VARIABLE(fbb_self_id);
                            GET_STRING_VARIABLE(fbb_self_iffcode);
                            GET_STRING_VARIABLE(fbb_a_iffcode);
                            GET_STRING_VARIABLE(fbb_b_iffcode);
                        }
                    }
                    else
                    {
                        double val_ = param_values[iupdate];
                        auto element = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, param_name.toStdString(), QString::number(val_).toStdString());
                        vals.push_back(std::move(element));
                    }
                }
            }
        }
        else
        {
            if(dvalues.type == generic_type::e_scalar)
            {
                const auto& param_name = params;
                double val_ = sfx_extract_number(3);
                auto element = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, param_name.toStdString(), QString::number(val_).toStdString());
                vals.push_back(std::move(element));
            }
        }
    }
    agent->set_dispatch_custom_msgframe(messagecode, agent->agentId(), std::move(vals));

    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
