#include "ScriptContext.h"

namespace iagnt {

ScriptContext::ScriptContext()
    :mimo_func_accessible_agent(nullptr)
{

}

Instagent *ScriptContext::get_mimo_func_accessible_agent() const
{
    return mimo_func_accessible_agent;
}

void ScriptContext::set_mimo_func_accessible_agent(Instagent* pInstagent)
{
    mimo_func_accessible_agent = pInstagent;
}


}


