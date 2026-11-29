#include "scriptfunx_get_agent_param.h"
#include "../ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "loghelper.h"
#include "../InstagentAxnScript.h"
#include "InstagentVariable.h"
#include "InstagentVariablePool.h"
#include "InstagentVariables.h"
#include "easy/profiler.h"

#define ERROR_CODE_AGENT_INVALID (1)
#define ERROR_CODE_VARPOOL_INVALID (2)
#define ERROR_CODE_VAR_TYPE_UNKNOWN (3)
#define ERROR_CODE_VAR_GET_ERROR (4)
#define ERROR_CODE_VAR_NAME_INVALID (5)
#define ERROR_CODE_VAR_BUF_TYPE_UNMATCH (6)
#define ERROR_CODE_VAR_BUF_LENGTH_UNMATCH (7)


#define CHECK_VAR_BUF_TYPE_MATCH(TYPE)  \
{\
    if(paramsgt.type != (TYPE)) \
    {\
        double td = ERROR_CODE_VAR_BUF_TYPE_UNMATCH;\
        memcpy(errorcode.data, &td, sizeof(td));\
        std::string typestr = #TYPE;\
        result = "ERROR_CODE_VAR_BUF_TYPE_UNMATCH: "+typestr;\
        return td;\
    }\
}

#define CHECK_VAR_BUF_LENGTH_MATCH(LENGTH)  \
{\
    if(v.size() != (LENGTH)) \
    {\
        double td = ERROR_CODE_VAR_BUF_LENGTH_UNMATCH;\
        memcpy(errorcode.data, &td, sizeof(td));\
        std::string typestr = #LENGTH;\
        result = "ERROR_CODE_VAR_BUF_LENGTH_UNMATCH: "+typestr;\
        return td;\
    }\
}

#define GET_VAL(ITEM_NAME)\
{\
    if(item_name == #ITEM_NAME)\
    {\
        if(itemsize + 1 < vbnufsize)\
        {\
            pBuffer[itemsize] = wp.waypoint_ref.ITEM_NAME;\
            itemsize += 1;\
        }\
    }\
}

double iagnt::scriptfunx_get_agent_param::operator()(std::string &result, parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 6) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_number;
    def_sfx_extract_vector;
    const auto agentidstr   = sfx_extract_qstring(0);
    const auto axnidstr = sfx_extract_qstring(1);
    const auto varname        = sfx_extract_qstring(2);
    generic_type& paramsgt        = parameters[3];
    generic_type& errorcode        = parameters[4];
    const auto dbgcode      = sfx_extract_integer(5);

    if(varname.isEmpty())
    {
        double td = ERROR_CODE_VAR_NAME_INVALID;
        memcpy(errorcode.data, &td, sizeof(td));
        result = "ERROR_CODE_VAR_NAME_INVALID";
        return td;
    }

    Instagent * agent = nullptr;
    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
    }

    if (dbgcode == -1)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_param" << std::endl;
    }

    if (!agent)
    {
        double td = ERROR_CODE_AGENT_INVALID;
        memcpy(errorcode.data, &td, sizeof(td));
        result = "ERROR_CODE_AGENT_INVALID";
        return td;
    }
    auto varpool = agent->varpool();
    if (!varpool)
    {
        double td = ERROR_CODE_VARPOOL_INVALID;
        memcpy(errorcode.data, &td, sizeof(td));
        result = "ERROR_CODE_VARPOOL_INVALID";
        return td;
    }

    AgentVardefType vartype = varpool->varType(varname);
    bool bok = false;
    switch(vartype)
    {
    case AGENT_VARDEF_NUMBER:
    {
        CHECK_VAR_BUF_TYPE_MATCH(generic_type::e_scalar)
        double retval = 0.0;
        if(axnidstr.isEmpty())
        {
            bok = varpool->get_var_data<double>(varname, retval);
        }
        else
        {
            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
            {
                bok = pInstagentAxnScript->get_var_data<double>(varname,retval);
            }
        }
        if(bok)
        {
            //将获取的数据填入返回值中
            memcpy(paramsgt.data, &retval, sizeof(retval));
        }
    }
    break;
    case AGENT_VARDEF_INTEGER:
    {
        CHECK_VAR_BUF_TYPE_MATCH(generic_type::e_scalar)
        int32_t ivalue = 0;

        if(axnidstr.isEmpty())
        {
            bok = varpool->get_var_data<int32_t>(varname, ivalue);
        }
        else
        {
            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
            {
                bok = pInstagentAxnScript->get_var_data<int32_t>(varname,ivalue);
            }
        }
        if(bok)
        {
            //将获取的数据填入返回值中
            double retval = 0.0;
            retval = ivalue;
            memcpy(paramsgt.data, &retval, sizeof(retval));
        }
    }
    break;
    case AGENT_VARDEF_STRING :
    {
        CHECK_VAR_BUF_TYPE_MATCH(generic_type::e_string)
        QString retval;
        if(axnidstr.isEmpty())
        {
            bok = varpool->get_var_data_string(varname, retval);
        }
        else
        {
            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
            {
                bok = pInstagentAxnScript->get_var_data_string(varname,retval);
            }
        }
        if(bok)
        {
            //将获取的数据填入返回值中
            result = retval.toStdString();
        }
    }
    break;
    case AGENT_VARDEF_BYTES:
    {
    }
    break;
    case AGENT_VARDEF_STRINGS:
    {
        if((varname.contains(":") && varname.contains("len")))
        {
            CHECK_VAR_BUF_TYPE_MATCH(generic_type::e_scalar)
            QString var_name = varname.split(":").at(0);
            int32_t string_size = 0;
            if(axnidstr.isEmpty())
            {
                string_size = varpool->get_var_data_stringlist_size(var_name);
                bok = true;
            }
            else
            {
                iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                {
                    string_size = pInstagentAxnScript->get_var_data_stringlist_size(var_name);
                    bok = true;
                }
            }
            if(bok)
            {
                double retval = 0.0;
                retval = string_size;
                memcpy(paramsgt.data, &retval, sizeof(retval));
            }
        }
        else
        {
            CHECK_VAR_BUF_TYPE_MATCH(generic_type::e_string)
            //获取数组所有项
            if(!varname.contains(":") || (varname.contains(":") && varname.contains("all")))
            {
                QString var_name = varname;
                if((varname.contains(":") && varname.contains("all")))
                {
                    QStringList varnamelist = varname.split(":");
                    var_name = varnamelist[0];
                }
                //将获取的数据填入返回值中
                QStringList strings;
                if(axnidstr.isEmpty())
                {
                    bok = varpool->get_var_data(var_name, strings);
                }
                else
                {
                    iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                    if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                    {
                        bok = pInstagentAxnScript->get_var_data(var_name,strings);
                    }
                }
                if(bok && !strings.isEmpty())
                {
                    result = strings.join(":").toStdString();
                }
            }
            else
            {
                //获取数组指定索引项 ： 分割     'var_name:1' / 'var_name:0:1:2'
                QStringList varnamelist = varname.split(":");
                QString var_name = varnamelist[0];
                int get_indexs_size = varnamelist.size() - 1;
                for(int i = 0; i < get_indexs_size; i++)
                {
                    int32_t index = varnamelist[ i + 1].toInt();
                    QString str;
                    if(axnidstr.isEmpty())
                    {
                        bok = varpool->get_var_data_stringlist_item(var_name, index, str);
                    }
                    else
                    {
                        iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                        if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                        {
                            bok = pInstagentAxnScript->get_var_data_stringlist_item(var_name, index, str);
                        }
                    }
                    if(bok)
                    {
                        result += str.toStdString();
                        if(i != get_indexs_size - 1)
                        {
                            result += ":";
                        }
                    }
                }
            }
        }
    }
    break;
    case AGENT_VARDEF_POSITION:
    {
        QString var_name = varname;
        auto get_position=[&agent,&bok,&varpool,&axnidstr,&var_name]()->POSITION_TYPE_REF_EX
        {
            POSITION_TYPE_REF_EX position;
            memset(&position, 0, sizeof(position));
            if(axnidstr.isEmpty())
            {
                bok = varpool->get_var_data_position(var_name, position.position_ref.x, position.position_ref.y, position.position_ref.z, position.position_ref.sim_timestamp);
            }
            else
            {
                iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                {
                    bok = pInstagentAxnScript->get_var_data_position(var_name, position.position_ref.x, position.position_ref.y, position.position_ref.z, position.position_ref.sim_timestamp);
                }
            }
            return position;
        };

        //获取position所有项
        if(!varname.contains(":") || (varname.contains(":") && varname.contains("all")))
        {
            CHECK_VAR_BUF_TYPE_MATCH(exprtk::type_store<double>::e_vector)
            if((varname.contains(":") && varname.contains("all")))
            {
                QStringList varnamelist = varname.split(":");
                var_name = varnamelist[0];
            }
            {
                auto ok = false;
                auto v = sfx_extract_vector(2, ok);
                //判断数组长度是否是position结构的长度
                CHECK_VAR_BUF_LENGTH_MATCH(POSITION_ELEMENT_SIZE)
                POSITION_TYPE_REF_EX position = get_position();
                if(bok)
                {
                    //将获取的数据填入返回值中
                    memcpy((char*)paramsgt.data, (char*)position.position.data, POSITION_ELEMENT_SIZE * sizeof(double));
                }
            }
        }
        else
        {
            //获取position 指定项 ： 分割     'var_name:x' / 'var_name:x:y:z'
            QStringList varnamelist = varname.split(":");
            var_name = varnamelist[0];
            int get_indexs_size = varnamelist.size() - 1;
            if(get_indexs_size == 1)
            {
                auto write_position_tobuf=[&paramsgt,&varnamelist,&bok,&get_position]()
                {
                    POSITION_TYPE_REF_EX position = get_position();
                    if(bok)
                    {
                        //将获取的数据填入返回值中
                        if(varnamelist[1] == "x")
                        {
                            memcpy(paramsgt.data, &position.position_ref.x, sizeof(double));
                        }
                        else if(varnamelist[1] == "y")
                        {
                            memcpy(paramsgt.data, &position.position_ref.y, sizeof(double));
                        }
                        else if(varnamelist[1] == "z")
                        {
                            memcpy(paramsgt.data, &position.position_ref.z, sizeof(double));
                        }
                        else if(varnamelist[1] == "sim_ts")
                        {
                            memcpy(paramsgt.data, &position.position_ref.sim_timestamp, sizeof(double));
                        }
                    }
                };

                if(paramsgt.type == generic_type::e_scalar)
                {
                    write_position_tobuf();
                }
                else if(paramsgt.type == exprtk::type_store<double>::e_vector)
                {
                    auto ok = false;
                    auto v = sfx_extract_vector(2, ok);
                    //判断数组长度是否是指定的获取长度
                    CHECK_VAR_BUF_LENGTH_MATCH(1)
                    write_position_tobuf();
                }
                else
                {
                    double td = ERROR_CODE_VAR_BUF_TYPE_UNMATCH;
                    memcpy(errorcode.data, &td, sizeof(td));
                    result = "ERROR_CODE_VAR_BUF_TYPE_UNMATCH: generic_type::e_scalar or exprtk::type_store<double>::e_vector[1]";\
                    return td;
                }
            }
            else
            {
                CHECK_VAR_BUF_TYPE_MATCH(exprtk::type_store<double>::e_vector)
                auto ok = false;
                auto v = sfx_extract_vector(2, ok);

                //判断数组长度是否是指定的获取长度
                CHECK_VAR_BUF_LENGTH_MATCH(get_indexs_size)
                POSITION_TYPE_REF_EX position = get_position();
                if(bok)
                {
                    double * pBuffer = reinterpret_cast<double*>(paramsgt.data);
                    //将获取的数据填入返回值中
                    for(int i = 0; i < get_indexs_size; i++)
                    {
                        if(varnamelist[i] == "x")
                        {
                            pBuffer[i] = position.position_ref.x;
                        }
                        else if(varnamelist[i] == "y")
                        {
                            pBuffer[i] = position.position_ref.y;
                        }
                        else if(varnamelist[i] == "z")
                        {
                            pBuffer[i] = position.position_ref.z;
                        }
                        else if(varnamelist[i] == "sim_ts")
                        {
                            pBuffer[i] = position.position_ref.sim_timestamp;
                        }
                    }
                }
            }
        }
    }
    break;
    case AGENT_VARDEF_LOCATION:
    {
        QString var_name = varname;
        auto get_location=[&agent,&bok,&varpool,&axnidstr,&var_name]()->LOCATION_TYPE_REF_EX
        {
            LOCATION_TYPE_REF_EX location;
            memset(&location, 0, sizeof(location));
            int ref = 0;
            if(axnidstr.isEmpty())
            {
                bok = varpool->get_var_data_location(var_name, location.location_ref.lon, location.location_ref.lat, location.location_ref.hgt, ref, location.location_ref.sim_timestamp);
            }
            else
            {
                iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                {
                    bok = pInstagentAxnScript->get_var_data_location(var_name, location.location_ref.lon, location.location_ref.lat, location.location_ref.hgt, ref, location.location_ref.sim_timestamp);
                }
            }
            return location;
        };

        //获取position所有项
        if(!varname.contains(":") || (varname.contains(":") && varname.contains("all")))
        {
            CHECK_VAR_BUF_TYPE_MATCH(exprtk::type_store<double>::e_vector)
            if((varname.contains(":") && varname.contains("all")))
            {
                QStringList varnamelist = varname.split(":");
                var_name = varnamelist[0];
            }
            auto ok = false;
            auto v = sfx_extract_vector(2, ok);
            //判断数组长度是否是position结构的长度
            CHECK_VAR_BUF_LENGTH_MATCH(LOCATION_ELEMENT_SIZE)
            LOCATION_TYPE_REF_EX location = get_location();
            if(bok)
            {
                //将获取的数据填入返回值中
                memcpy((char*)paramsgt.data, (char*)location.location.data, LOCATION_ELEMENT_SIZE * sizeof(double));
            }

        }
        else
        {
            //获取position 指定项 ： 分割     'var_name:x' / 'var_name:x:y:z'
            QStringList varnamelist = varname.split(":");
            var_name = varnamelist[0];
            int get_indexs_size = varnamelist.size() - 1;
            if(get_indexs_size == 1)
            {
                auto write_location_tobuf=[&paramsgt,&varnamelist,&bok,&get_location]()
                {
                    LOCATION_TYPE_REF_EX location = get_location();
                    if(bok)
                    {
                        //将获取的数据填入返回值中
                        if(varnamelist[1] == "lon")
                        {
                            memcpy(paramsgt.data, &location.location_ref.lon, sizeof(double));
                        }
                        else if(varnamelist[1] == "lat")
                        {
                            memcpy(paramsgt.data, &location.location_ref.lat, sizeof(double));
                        }
                        else if(varnamelist[1] == "hgt")
                        {
                            memcpy(paramsgt.data, &location.location_ref.hgt, sizeof(double));
                        }
                        else if(varnamelist[1] == "ref")
                        {
                            memcpy(paramsgt.data, &location.location_ref.ref, sizeof(double));
                        }
                        else if(varnamelist[1] == "sim_ts")
                        {
                            memcpy(paramsgt.data, &location.location_ref.sim_timestamp, sizeof(double));
                        }
                    }
                };
                if(paramsgt.type == generic_type::e_scalar)
                {
                    write_location_tobuf();
                }
                else if(paramsgt.type == exprtk::type_store<double>::e_vector)
                {
                    auto ok = false;
                    auto v = sfx_extract_vector(2, ok);
                    //判断数组长度是否是指定的获取长度
                    CHECK_VAR_BUF_LENGTH_MATCH(1)
                    write_location_tobuf();
                }
                else
                {
                    double td = ERROR_CODE_VAR_BUF_TYPE_UNMATCH;
                    memcpy(errorcode.data, &td, sizeof(td));
                    result = "ERROR_CODE_VAR_BUF_TYPE_UNMATCH: generic_type::e_scalar or exprtk::type_store<double>::e_vector[1]";\
                    return td;
                }
            }
            else
            {
                CHECK_VAR_BUF_TYPE_MATCH(exprtk::type_store<double>::e_vector)
                auto ok = false;
                auto v = sfx_extract_vector(2, ok);
                //判断数组长度是否是指定的获取长度
                CHECK_VAR_BUF_LENGTH_MATCH(get_indexs_size)
                LOCATION_TYPE_REF_EX location = get_location();
                if(bok)
                {
                    double * pBuffer = reinterpret_cast<double*>(paramsgt.data);
                    //将获取的数据填入返回值中
                    for(int i = 0; i < get_indexs_size; i++)
                    {
                        if(varnamelist[i] == "lon")
                        {
                            pBuffer[i] = location.location_ref.lon;
                        }
                        else if(varnamelist[i] == "lat")
                        {
                            pBuffer[i] = location.location_ref.lat;
                        }
                        else if(varnamelist[i] == "hgt")
                        {
                            pBuffer[i] = location.location_ref.hgt;
                        }
                        else if(varnamelist[1] == "ref")
                        {
                            pBuffer[i] = location.location_ref.ref;
                        }
                        else if(varnamelist[i] == "sim_ts")
                        {
                            pBuffer[i] = location.location_ref.sim_timestamp;
                        }
                    }
                }
            }
        }
    }
    break;
    case AGENT_VARDEF_WAYPOINTS:
    {
        if((varname.contains(":") && varname.contains("len")))
        {
            CHECK_VAR_BUF_TYPE_MATCH(generic_type::e_scalar)
            QString var_name = varname.split(":").at(0);
            int32_t wps_size = 0;
            if(axnidstr.isEmpty())
            {
                wps_size = varpool->get_var_data_waypoints_size(var_name);
                bok = true;
            }
            else
            {
                iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                {
                    wps_size = pInstagentAxnScript->get_var_data_waypoints_size(var_name);
                    bok = true;
                }
            }
            if(bok)
            {
                double retval = 0.0;
                retval = wps_size;
                memcpy(paramsgt.data, &retval, sizeof(retval));
            }
        }
        else
        {
            //获取数组所有项
            if((!varname.contains(":") && !varname.contains("-")) || (varname.contains(":") && varname.contains("all")))
            {
                CHECK_VAR_BUF_TYPE_MATCH(exprtk::type_store<double>::e_vector)
                QString var_name = varname;
                if((varname.contains(":") && varname.contains("all")))
                {
                    QStringList varnamelist = varname.split(":");
                    var_name = varnamelist[0];
                }
                {
                    //提取数组
                    auto ok = false;
                    auto v = sfx_extract_vector(2, ok);
                    //判断数组长度是否是waypoint结构的整数倍
                    int vbnufsize = v.size();
                    if(vbnufsize != 0 && v.size() % WAYPOINT_ELEMENT_SIZE == 0)
                    {
                        //提取waypoints结构的组数
                        int count = vbnufsize / WAYPOINT_ELEMENT_SIZE;
                        QList<WAYPOINT_TYPE_REF_EX> wps;
                        if(axnidstr.isEmpty())
                        {
                            int32_t wps_size = varpool->get_var_data_waypoints_size(var_name);
                            if(count == wps_size)
                            {
                                bok = agent->varpool()->get_var_data(varname,wps);
                            }
                        }
                        else
                        {
                            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                            {
                                int32_t wps_size = pInstagentAxnScript->get_var_data_waypoints_size(var_name);
                                if(count == wps_size)
                                {
                                    bok = pInstagentAxnScript->get_var_data(varname,wps);
                                }
                            }
                        }
                        if(bok)
                        {
                            //将获取的数据填入返回值中
                            double * pBuffer = reinterpret_cast<double*>(paramsgt.data);
                            int itemsize = 0;
                            for(int i = 0; i < count; i++)
                            {
                                const WAYPOINT_TYPE_REF_EX& var = wps.at(i);
                                if(itemsize + WAYPOINT_ELEMENT_SIZE < vbnufsize)
                                {
                                    memcpy((char*)(pBuffer+itemsize), (char*)var.waypoint.data, WAYPOINT_ELEMENT_SIZE * sizeof(double));
                                    itemsize += WAYPOINT_ELEMENT_SIZE;
                                }
                            }
                        }
                    }
                    else
                    {
                        double td = ERROR_CODE_VAR_BUF_LENGTH_UNMATCH;
                        memcpy(errorcode.data, &td, sizeof(td));
                        result = "ERROR_CODE_VAR_BUF_LENGTH_UNMATCH: WAYPOINT_ELEMENT_SIZE(11)";
                        return td;
                    }
                }
            }
            else
            {
                if(varname.contains(":"))
                {
                    if(varname.contains("pattern"))
                    {
                        CHECK_VAR_BUF_TYPE_MATCH(exprtk::type_store<double>::e_vector)
                        auto ok = false;
                        auto v = sfx_extract_vector(2, ok);
                        int vbnufsize = v.size();
                        if(vbnufsize != 0)
                        {
                            QStringList varnamelist = varname.split(":");
                            if(varnamelist.size() == 2)
                            {
                                QString var_name = varnamelist[0];
                                QString var_pattern = varnamelist[1];
                                double * pBuffer = reinterpret_cast<double*>(paramsgt.data);
                                int itemsize = 0;

                                if(!var_pattern.isEmpty() && var_pattern.contains("pattern"))
                                {
                                    QStringList subwpsindex = var_pattern.split("-");
                                    if(subwpsindex.size() > 1 && subwpsindex.at(0) == "pattern")
                                    {
                                        QList<WAYPOINT_TYPE_REF_EX> wps;
                                        if(axnidstr.isEmpty())
                                        {
                                            bok = agent->varpool()->get_var_data(varname,wps);
                                        }
                                        else
                                        {
                                            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                                            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                                            {
                                                bok = pInstagentAxnScript->get_var_data(varname,wps);
                                            }
                                        }
                                        if(bok)
                                        {

                                            for(int i = 0; i < wps.size(); i++)
                                            {
                                                const WAYPOINT_TYPE_REF_EX& wp = wps.at(i);

                                                for(int j = 1; j < subwpsindex.size();j++)
                                                {
                                                    QString item_name = subwpsindex[j];
                                                    GET_VAL(lon);
                                                    GET_VAL(lat);
                                                    GET_VAL(hgt);
                                                    GET_VAL(ref);
                                                    GET_VAL(t);
                                                    GET_VAL(useExt);
                                                    GET_VAL(speed);
                                                    GET_VAL(roll);
                                                    GET_VAL(pitch);
                                                    GET_VAL(yaw);
                                                    GET_VAL(yawEx);
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    //获取数组指定索引项 ： 分割     'var_name:1' / 'var_name:0:1:2'
                    else if(!varname.contains("-"))
                    {
                        CHECK_VAR_BUF_TYPE_MATCH(exprtk::type_store<double>::e_vector)
                        QStringList varnamelist = varname.split(":");
                        QString var_name = varnamelist[0];
                        int get_indexs_size = varnamelist.size() - 1;

                        //提取数组
                        auto ok = false;
                        auto v = sfx_extract_vector(2, ok);
                        int vbnufsize = v.size();
                        if(vbnufsize != 0 && v.size() % WAYPOINT_ELEMENT_SIZE == 0)
                        {
                            //提取waypoints结构的组数
                            int count =vbnufsize / WAYPOINT_ELEMENT_SIZE;

                            if(get_indexs_size == count)
                            {
                                double * pBuffer = reinterpret_cast<double*>(paramsgt.data);
                                int itemsize = 0;
                                for(int i = 0; i < get_indexs_size; i++)
                                {
                                    int32_t index = varnamelist[ i + 1].toInt();
                                    WAYPOINT_TYPE_REF_EX wp;
                                    if(axnidstr.isEmpty())
                                    {
                                        bok = varpool->get_var_data_waypoints_item(var_name, index, wp);
                                    }
                                    else
                                    {
                                        iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                                        if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                                        {
                                            bok = pInstagentAxnScript->get_var_data_waypoints_item(var_name, index, wp);
                                        }
                                    }
                                    if(bok)
                                    {
                                        //将获取的数据填入返回值中
                                        if(itemsize + WAYPOINT_ELEMENT_SIZE < vbnufsize)
                                        {
                                            memcpy((char*)(pBuffer + itemsize), (char*)wp.waypoint.data, WAYPOINT_ELEMENT_SIZE * sizeof(double));
                                            itemsize += WAYPOINT_ELEMENT_SIZE;
                                        }
                                    }
                                }
                            }
                            else
                            {
                                double td = ERROR_CODE_VAR_BUF_LENGTH_UNMATCH;
                                memcpy(errorcode.data, &td, sizeof(td));
                                result = "ERROR_CODE_VAR_BUF_LENGTH_UNMATCH: WAYPOINT_ELEMENT_SIZE(11)";
                                return td;
                            }
                        }
                    }
                    else if(varname.contains("-"))
                    {
                        //获取数组指定索引项 ： 分割     'var_name:1-lon' / 'var_name:0-lon-lat-hgt:1-hgt:2-useExt:3'

                        CHECK_VAR_BUF_TYPE_MATCH(exprtk::type_store<double>::e_vector)
                        auto ok = false;
                        auto v = sfx_extract_vector(2, ok);
                        int vbnufsize = v.size();
                        if(vbnufsize != 0)
                        {
                            QStringList varnamelist = varname.split(":");
                            QString var_name = varnamelist[0];
                            int get_indexs_size = varnamelist.size() - 1;
                            double * pBuffer = reinterpret_cast<double*>(paramsgt.data);
                            int itemsize = 0;
                            for(int i = 0; i < get_indexs_size; i++)
                            {
                                QString wpsindex = varnamelist[i + 1];
                                if(!wpsindex.isEmpty())
                                {
                                    QStringList subwpsindex = wpsindex.split("-");
                                    int32_t index = subwpsindex.at(0).toInt();
                                    WAYPOINT_TYPE_REF_EX wp;
                                    if(axnidstr.isEmpty())
                                    {
                                        bok = varpool->get_var_data_waypoints_item(var_name, index, wp);
                                    }
                                    else
                                    {
                                        iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                                        if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                                        {
                                            bok = pInstagentAxnScript->get_var_data_waypoints_item(var_name, index, wp);
                                        }
                                    }
                                    if(bok)
                                    {
                                        if(subwpsindex.size() == 1)
                                        {
                                            //将获取的数据填入返回值中
                                            if(itemsize + WAYPOINT_ELEMENT_SIZE < vbnufsize)
                                            {
                                                memcpy((char*)(pBuffer + itemsize), (char*)wp.waypoint.data, WAYPOINT_ELEMENT_SIZE * sizeof(double));
                                                itemsize += WAYPOINT_ELEMENT_SIZE;
                                            }
                                        }
                                        else
                                        {
                                            for(int j = 1; j < subwpsindex.size();j++)
                                            {
                                                QString item_name = subwpsindex[j];
                                                GET_VAL(lon);
                                                GET_VAL(lat);
                                                GET_VAL(hgt);
                                                GET_VAL(ref);
                                                GET_VAL(t);
                                                GET_VAL(useExt);
                                                GET_VAL(speed);
                                                GET_VAL(roll);
                                                GET_VAL(pitch);
                                                GET_VAL(yaw);
                                                GET_VAL(yawEx);
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    break;
    default:
    {
        double td = ERROR_CODE_VAR_TYPE_UNKNOWN;
        memcpy(errorcode.data, &td, sizeof(td));
        result = "ERROR_CODE_VAR_TYPE_UNKNOWN";
        return td;
    }
    break;
    }
    if (!bok)
    {
        double td = ERROR_CODE_VAR_GET_ERROR;
        memcpy(errorcode.data, &td, sizeof(td));
        result = "ERROR_CODE_VAR_GET_ERROR";
        return td;
    }
    else
    {
        if(paramsgt.type != generic_type::e_string)
        {
            result = "SUCCEED";
        }
    }
    return 0;
}
