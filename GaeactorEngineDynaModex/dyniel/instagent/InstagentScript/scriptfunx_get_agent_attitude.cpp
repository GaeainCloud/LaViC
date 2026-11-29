#include "scriptfunx_get_agent_attitude.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"
#include "loghelper.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_attitude::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 5) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_vector;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto mode = sfx_extract_integer(1);
    generic_type& retlocation   = parameters[2];
    generic_type& gt   = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);


    bool bok = false;
    const auto location_buffer = sfx_extract_vector(2,bok);

    if(!bok || location_buffer.size() != 3)
    {
        double td = -1;
        memcpy(gt.data, &td, sizeof(td));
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

    if (!agent) {
        double td = 1;
        memcpy(gt.data, &td, sizeof(td));
        return -1;
    }

    // 设定参数
    std::vector<double> location;
    location.resize(3);

    if(mode == E_AGENT_GET_ATTITUDE_MODE_CUR)
    {
        agent->attitude(location[0], location[1], location[2]);
    }
    else if(mode == E_AGENT_GET_ATTITUDE_MODE_PREV)
    {
        agent->prev_attitude(location[0], location[1], location[2]);
    }


    memcpy(retlocation.data, location.data(), 3 * sizeof(double));
    // update error code
    double td = 0;
    memcpy(gt.data, &td, sizeof(td));
    if (dbgcode == 2)
    {
        std::cout.precision(17);
        std::cout << "Debugging Context: scriptfunx_get_agent_attitude" <<agent->instagent_id() <<" "<<mode<<" varvalue ["<<location[0]<<","<<location[1]<<","<<location[2]<<"]\n";
    }
    return 0;
}
