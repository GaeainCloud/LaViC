#include "scriptfunx_get_agent_child.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_child::operator()(std::string& result, parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 5) return 0;
    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto type  = sfx_extract_qstring(1);
    const auto subagentid  = sfx_extract_qstring(1);
    generic_type& errorgt   = parameters[2];
    const auto dbgcode = sfx_extract_integer(3);

    Instagent * agent = nullptr;
    result = "";
    double td = -1;
    auto deal=[&]()->std::string{
        std::string ret="";
        if(agent)
        {
            if(type == "size")
            {
                td = agent->get_mounting_childs().size();
            }
            else if(type == "elements")
            {
                auto childs = agent->get_mounting_childs();
                QStringList childsstr;
                for(auto childitem:childs)
                {
                    childsstr.push_back(QString::number(childitem));
                }
                QString retstr = childsstr.join(":");
                ret = retstr.toStdString();
                td = 1;
            }
            else if(type == "element")
            {
                auto setval_d = sfx_extract_integer(2);
                auto childs = agent->get_mounting_childs();
                if(setval_d < childs.size())
                {
                    ret = childs.at(setval_d);
                    td = 1;
                }
            }
            else if(type == "contains")
            {
                auto pchild = agent->get_mounting_child(subagentid.toULongLong());
                if(pchild != nullptr)
                {
                    td = 1;
                }
            }
            else
            {
                td = -2;
            }
        }
        else
        {
            td = -1;
        }
        return ret;
    };

    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
        result = deal();
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
        result = deal();
    }

    if (dbgcode == 2) 
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_child" <<agentidstr.toStdString()<<" "<<type.toStdString() <<" "<<result<<"\n";
    }
    memcpy(errorgt.data, &td, sizeof(td));
    return td;
}
