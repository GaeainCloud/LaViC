#include "scriptfunx_get_agent_id.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"
#include "loghelper.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_id::operator()(std::string& result,parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 2) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    generic_type& gt   = parameters[0];
    const auto dbgcode = sfx_extract_integer(1);


    Instagent * agent =  sfx_get_agent;

    if (!agent) {
        double td = 1;
        memcpy(gt.data, &td, sizeof(td));
        return -1;
    }


    result = QString::number(agent->instagent_id()).toStdString();

    // update error code
    double td = 0;
    memcpy(gt.data, &td, sizeof(td));

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_id" <<" varvalue "<<result<<"\n";
    }
    return result.empty() ? 1 : 0;
}
