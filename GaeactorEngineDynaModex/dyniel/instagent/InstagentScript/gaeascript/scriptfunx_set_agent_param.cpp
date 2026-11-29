#include "scriptfunx_set_agent_param.h"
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

#define SET_VAL(ITEM_NAME)\
{\
    if(item_name == #ITEM_NAME)\
    {\
        if(itemsize + 1 < vbnufsize)\
        {\
            wp.waypoint_ref.ITEM_NAME = pBuffer[itemsize];\
            itemsize += 1;\
        }\
    }\
}

double iagnt::scriptfunx_set_agent_param::operator()(std::string &result, parameter_list_t parameters)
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
        const auto varvalue = sfx_extract_number(2);
        if(axnidstr.isEmpty())
        {
            bok = varpool->set_var_data<double>(varname, varvalue);
        }
        else
        {
            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
            {
                bok = pInstagentAxnScript->set_var_data<double>(varname,varvalue);
            }
        }
    }
    break;
    case AGENT_VARDEF_INTEGER:
    {
        CHECK_VAR_BUF_TYPE_MATCH(generic_type::e_scalar)
        const auto varvalue = sfx_extract_number(2);

        if(axnidstr.isEmpty())
        {
            bok = varpool->set_var_data<int32_t>(varname, varvalue);
        }
        else
        {
            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
            {
                bok = pInstagentAxnScript->set_var_data<int32_t>(varname,varvalue);
            }
        }
    }
    break;
    case AGENT_VARDEF_STRING :
    {
        CHECK_VAR_BUF_TYPE_MATCH(generic_type::e_string)
        const auto varvalue = sfx_extract_qstring(2);
        if(axnidstr.isEmpty())
        {
            bok = varpool->set_var_data<QString>(varname, varvalue);
        }
        else
        {
            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
            {
                bok = pInstagentAxnScript->set_var_data<QString>(varname,varvalue);
            }
        }
    }
    break;
    case AGENT_VARDEF_BYTES:
    {
    }
    break;
    case AGENT_VARDEF_STRINGS:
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

            const auto varvalue = sfx_extract_qstring(2);
            if(varvalue.isEmpty())
            {
                //将获取的数据填入返回值中
                QStringList strings = varvalue.split(":");
                if(axnidstr.isEmpty())
                {
                    bok = varpool->set_var_data(var_name, strings);
                }
                else
                {
                    iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                    if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                    {
                        bok = pInstagentAxnScript->set_var_data(var_name,strings);
                    }
                }
            }
        }
        else
        {
            //获取数组指定索引项 ： 分割     'var_name:1' / 'var_name:0:1:2'
            QStringList varnamelist = varname.split(":");
            QString var_name = varnamelist[0];
            int get_indexs_size = varnamelist.size() - 1;

            const auto varvalue = sfx_extract_qstring(2);
            QStringList strings = varvalue.split(":");
            if(strings.size() == get_indexs_size)
            {
                int32_t string_size = 0;
                if(axnidstr.isEmpty())
                {
                    string_size = varpool->get_var_data_stringlist_size(var_name);
                }
                else
                {
                    iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                    if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                    {
                        string_size = pInstagentAxnScript->get_var_data_stringlist_size(var_name);
                    }
                }
                for(int i = 0; i < get_indexs_size; i++)
                {
                    int32_t index = varnamelist[i + 1].toInt();
                    QString str = strings.at(i);
                    if(index < string_size)
                    {
                        if(axnidstr.isEmpty())
                        {
                            bok = varpool->set_var_data_stringlist_item(var_name, index, str);
                        }
                        else
                        {
                            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                            {
                                bok = pInstagentAxnScript->set_var_data_stringlist_item(var_name, index, str);
                            }
                        }
                    }
                    else
                    {
                        if(axnidstr.isEmpty())
                        {
                            bok = varpool->set_var_data_stringlist_item_insert(var_name, index, str);
                            string_size = varpool->get_var_data_stringlist_size(var_name);
                        }
                        else
                        {
                            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                            {
                                bok = pInstagentAxnScript->set_var_data_stringlist_item_insert(var_name, index, str);
                                string_size = pInstagentAxnScript->get_var_data_stringlist_size(var_name);
                            }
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
        auto set_position=[&agent,&bok,&varpool,&axnidstr,&var_name](const POSITION_TYPE_REF_EX &position)
        {
            if(axnidstr.isEmpty())
            {
                bok = varpool->set_var_data_position(var_name, position.position_ref.x, position.position_ref.y, position.position_ref.z, position.position_ref.sim_timestamp);
            }
            else
            {
                iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                {
                    bok = pInstagentAxnScript->set_var_data_position(var_name, position.position_ref.x, position.position_ref.y, position.position_ref.z, position.position_ref.sim_timestamp);
                }
            }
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
            CHECK_VAR_BUF_LENGTH_MATCH(POSITION_ELEMENT_SIZE)
            POSITION_TYPE_REF_EX position;
            //将获取的数据填入返回值中
            memcpy((char*)position.position.data,(char*)paramsgt.data, POSITION_ELEMENT_SIZE * sizeof(double));
            set_position(position);
        }
        else
        {
            //获取position 指定项 ： 分割     'var_name:x' / 'var_name:x:y:z'
            QStringList varnamelist = varname.split(":");
            QString var_name = varnamelist[0];
            int get_indexs_size = varnamelist.size() - 1;
            if(get_indexs_size == 1)
            {
                auto write_position_tobuf=[&paramsgt,&varnamelist,&bok,&get_position,&set_position]()
                {
                    POSITION_TYPE_REF_EX position = get_position();
                    if(bok)
                    {
                        double * pBuffer = reinterpret_cast<double*>(paramsgt.data);
                        //将获取的数据填入返回值中
                        if(varnamelist[1] == "x")
                        {
                            position.position_ref.x = pBuffer[0];
                        }
                        else if(varnamelist[1] == "y")
                        {
                            position.position_ref.y = pBuffer[0];
                        }
                        else if(varnamelist[1] == "z")
                        {
                            position.position_ref.z = pBuffer[0];
                        }
                        else if(varnamelist[1] == "sim_ts")
                        {
                            position.position_ref.sim_timestamp = pBuffer[0];
                        }                        
                        set_position(position);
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
                            position.position_ref.x = pBuffer[i];
                        }
                        else if(varnamelist[i] == "y")
                        {
                            position.position_ref.y = pBuffer[i];
                        }
                        else if(varnamelist[i] == "z")
                        {
                            position.position_ref.z = pBuffer[i];
                        }
                        else if(varnamelist[i] == "sim_ts")
                        {
                            position.position_ref.sim_timestamp = pBuffer[i];
                        }                        
                        set_position(position);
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

        auto set_location=[&agent,&bok,&varpool,&axnidstr,&var_name](const LOCATION_TYPE_REF_EX& location)
        {
            if(axnidstr.isEmpty())
            {
                bok = varpool->set_var_data_location(var_name, location.location_ref.lon, location.location_ref.lat, location.location_ref.hgt, location.location_ref.ref, location.location_ref.sim_timestamp);
            }
            else
            {
                iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                {
                    bok = pInstagentAxnScript->set_var_data_location(var_name, location.location_ref.lon, location.location_ref.lat, location.location_ref.hgt, location.location_ref.ref, location.location_ref.sim_timestamp);
                }
            }
        };

        //获取position所有项
        if(!varname.contains(":") || (varname.contains(":") && varname.contains("all")))
        {
            CHECK_VAR_BUF_TYPE_MATCH(exprtk::type_store<double>::e_vector)
            auto ok = false;
            auto v = sfx_extract_vector(2, ok);
            //判断数组长度是否是position结构的长度
            CHECK_VAR_BUF_LENGTH_MATCH(LOCATION_ELEMENT_SIZE)
            LOCATION_TYPE_REF_EX location = get_location();
            //将获取的数据填入返回值中
            memcpy((char*)location.location.data, (char*)paramsgt.data, LOCATION_ELEMENT_SIZE * sizeof(double));
            set_location(location);
        }
        else
        {
            //获取position 指定项 ： 分割     'var_name:x' / 'var_name:x:y:z'
            QStringList varnamelist = varname.split(":");
            var_name = varnamelist[0];
            int get_indexs_size = varnamelist.size() - 1;
            if(get_indexs_size == 1)
            {
                auto write_location_tobuf=[&paramsgt,&varnamelist,&bok,&get_location,&set_location]()
                {
                    LOCATION_TYPE_REF_EX location = get_location();
                    if(bok)
                    {
                        double * pBuffer = reinterpret_cast<double*>(paramsgt.data);
                        //将获取的数据填入返回值中
                        if(varnamelist[1] == "lon")
                        {
                            location.location_ref.lon = pBuffer[0];
                        }
                        else if(varnamelist[1] == "lat")
                        {
                            location.location_ref.lat = pBuffer[0];
                        }
                        else if(varnamelist[1] == "hgt")
                        {
                            location.location_ref.hgt = pBuffer[0];
                        }
                        else if(varnamelist[1] == "ref")
                        {
                            location.location_ref.ref = pBuffer[0];
                        }
                        else if(varnamelist[1] == "sim_ts")
                        {
                            location.location_ref.sim_timestamp = pBuffer[0];
                        }
                        set_location(location);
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
                            location.location_ref.lon = pBuffer[i];
                        }
                        else if(varnamelist[i] == "lat")
                        {
                            location.location_ref.lat = pBuffer[i];
                        }
                        else if(varnamelist[i] == "hgt")
                        {
                            location.location_ref.hgt = pBuffer[i];
                        }
                        else if(varnamelist[1] == "ref")
                        {
                            location.location_ref.ref = pBuffer[i];
                        }
                        else if(varnamelist[i] == "sim_ts")
                        {
                            location.location_ref.sim_timestamp = pBuffer[i];
                        }
                    }
                    set_location(location);
                }
            }
        }
    }
    break;
    case AGENT_VARDEF_WAYPOINTS:
    {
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
                        wps.reserve(count);
                        //将获取的数据填入返回值中
                        double * pBuffer = reinterpret_cast<double*>(paramsgt.data);
                        int itemsize = 0;
                        for(int i = 0; i < count; i++)
                        {
                            WAYPOINT_TYPE_REF_EX& wp = wps[i];
                            if(itemsize + WAYPOINT_ELEMENT_SIZE < vbnufsize)
                            {
                                memcpy((char*)wp.waypoint.data, (char*)(pBuffer+itemsize), WAYPOINT_ELEMENT_SIZE * sizeof(double));
                                itemsize += WAYPOINT_ELEMENT_SIZE;
                            }
                        }

                        if(axnidstr.isEmpty())
                        {
                            bok = agent->varpool()->set_var_data(varname,wps);
                        }
                        else
                        {
                            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                            {
                                bok = pInstagentAxnScript->set_var_data(varname,wps);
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
                                    if(subwpsindex.size() > 1 && subwpsindex.at(0) =="pattern")
                                    {
                                        //获取旧有数据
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
                                                WAYPOINT_TYPE_REF_EX& wp = wps[i];
                                                //更行旧有数据指定项
                                                for(int j = 1; j < subwpsindex.size();j++)
                                                {
                                                    QString item_name = subwpsindex[j];
                                                    SET_VAL(lon);
                                                    SET_VAL(lat);
                                                    SET_VAL(hgt);
                                                    SET_VAL(ref);
                                                    SET_VAL(t);
                                                    SET_VAL(useExt);
                                                    SET_VAL(speed);
                                                    SET_VAL(roll);
                                                    SET_VAL(pitch);
                                                    SET_VAL(yaw);
                                                    SET_VAL(yawEx);
                                                }
                                            }

                                            //将更新后的数据进行更行
                                            if(axnidstr.isEmpty())
                                            {
                                                bok = agent->varpool()->set_var_data(varname,wps);
                                            }
                                            else
                                            {
                                                iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                                                if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                                                {
                                                    bok = pInstagentAxnScript->set_var_data(varname,wps);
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
                            int count = vbnufsize / WAYPOINT_ELEMENT_SIZE;

                            if(get_indexs_size == count)
                            {
                                int32_t ivalue = 0;
                                if(axnidstr.isEmpty())
                                {
                                    ivalue = varpool->get_var_data_waypoints_size(var_name);
                                }
                                else
                                {
                                    iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                                    if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                                    {
                                        ivalue = pInstagentAxnScript->get_var_data_waypoints_size(var_name);
                                    }
                                }

                                double * pBuffer = reinterpret_cast<double*>(paramsgt.data);
                                int itemsize = 0;
                                for(int i = 0; i < get_indexs_size; i++)
                                {
                                    int32_t index = varnamelist[ i + 1].toInt();
                                    WAYPOINT_TYPE_REF_EX wp;
                                    if(itemsize + WAYPOINT_ELEMENT_SIZE < vbnufsize)
                                    {
                                        memcpy((char*)wp.waypoint.data,(char*)(pBuffer + itemsize),  WAYPOINT_ELEMENT_SIZE * sizeof(double));
                                        itemsize += WAYPOINT_ELEMENT_SIZE;
                                    }

                                    if(index < ivalue)
                                    {
                                        if(axnidstr.isEmpty())
                                        {
                                            bok = varpool->set_var_data_waypoints_item(var_name, index, wp);
                                        }
                                        else
                                        {
                                            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                                            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                                            {
                                                bok = pInstagentAxnScript->set_var_data_waypoints_item(var_name, index, wp);
                                            }
                                        }
                                    }
                                    else
                                    {
                                        if(axnidstr.isEmpty())
                                        {
                                            bok = varpool->set_var_data_waypoints_item(var_name, index, wp);
                                            ivalue = varpool->get_var_data_waypoints_size(var_name);
                                        }
                                        else
                                        {
                                            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                                            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                                            {
                                                bok = pInstagentAxnScript->set_var_data_waypoints_item(var_name, index, wp);
                                                ivalue = pInstagentAxnScript->get_var_data_waypoints_size(var_name);
                                            }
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
                        //获取数组指定索引项 ： 分割     'var_name:1-lon' / 'var_name:0-lon-lat-hgt:1-hgt:2-useExt:'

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
                                QString wpsindex = varnamelist[ i + 1];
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
                                                memcpy((char*)wp.waypoint.data, (char*)(pBuffer + itemsize), WAYPOINT_ELEMENT_SIZE * sizeof(double));
                                                itemsize += WAYPOINT_ELEMENT_SIZE;
                                            }
                                        }
                                        else
                                        {
                                            for(int j = 1; j < subwpsindex.size();j++)
                                            {
                                                QString item_name = subwpsindex[j];
                                                SET_VAL(lon);
                                                SET_VAL(lat);
                                                SET_VAL(hgt);
                                                SET_VAL(ref);
                                                SET_VAL(t);
                                                SET_VAL(useExt);
                                                SET_VAL(speed);
                                                SET_VAL(roll);
                                                SET_VAL(pitch);
                                                SET_VAL(yaw);
                                                SET_VAL(yawEx);
                                            }
                                        }
                                        if(axnidstr.isEmpty())
                                        {
                                            bok = varpool->set_var_data_waypoints_item(var_name, index, wp);
                                        }
                                        else
                                        {
                                            iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
                                            if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
                                            {
                                                bok = pInstagentAxnScript->set_var_data_waypoints_item(var_name, index, wp);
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
