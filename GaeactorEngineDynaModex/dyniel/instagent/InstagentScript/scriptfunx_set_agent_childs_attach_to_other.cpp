#include "scriptfunx_set_agent_childs_attach_to_other.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"
#include "loghelper.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_childs_attach_to_other::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 5) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_number;
    const auto agentidastr  = sfx_extract_qstring(0);
    const auto agentidbstr  = sfx_extract_qstring(1);
    generic_type& gt = parameters[2];
    const auto dbgcode = sfx_extract_integer(3);

    if (agentidastr == agentidbstr)
    {
        double td = 2;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }
    Instagent * agenta = nullptr;

    if(agentidastr.isEmpty())
    {
        agenta = sfx_get_agent;
    }
    else
    {
        agenta = iagnt::InstagentPool::instance()->instagnt_or_null(agentidastr.toULongLong());
    }
    Instagent * agentb =  iagnt::InstagentPool::instance()->instagnt_or_null(agentidbstr.toULongLong());

    if (nullptr == agenta || nullptr == agentb)
    {
        double td = 1;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    auto childs = agenta->get_mounting_childs();
    for(auto child_item : childs)
    {
        //【后续的set_mounting_parent 函数调用中存在】移除旧的关系，建立新的关系
        iagnt::Instagent::attach(agentb->instagent_id(), child_item);
    }
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_agent_childs_attach_to_other" <<agentidastr.toStdString()<<" move childs to "<<agentidbstr.toStdString()<< std::endl;
    }
    // update error code
    double td = 0;
    memcpy(gt.data, &td, sizeof(td));
    return 0;

}
