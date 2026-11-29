#include "scriptfunx_get_agent_var_location.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"
#include "loghelper.h"
#include "StateEvaluatorSpace.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_var_location::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 5) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_vector;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto varname = sfx_extract_qstring(1);
    generic_type& retlocation   = parameters[2];
    generic_type& gt   = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);


    bool bok = false;
    const auto location_buffer = sfx_extract_vector(2,bok);

    if(!bok || location_buffer.size() != LOCATION_ELEMENT_SIZE)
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

    auto varpool = agent->varpool();
    if (!varpool) {
        double td = 3;
        memcpy(gt.data, &td, sizeof(td));
        return -1;
    }

    // 设定参数
    LOCATION_TYPE_REF_EX location;
    memset(&location, 0, sizeof(location));
    int ref = 0;
    bok = varpool->get_var_data_location(varname, location.location_ref.lon, location.location_ref.lat, location.location_ref.hgt, ref, location.location_ref.sim_timestamp);
    location.location_ref.ref = ref;
    if (!bok)
    {
        double td = 4;
        memcpy(gt.data, &td, sizeof(td));
        return -3;
    }

    memcpy(retlocation.data, location.location.data, LOCATION_ELEMENT_SIZE * sizeof(double));
    // update error code
    double td = 0;
    memcpy(gt.data, &td, sizeof(td));
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_var_location" <<agent->instagent_id()<<" varname "<<varname.toStdString() <<" varvalue ["<<location.location_ref.lon<<","<<location.location_ref.lat<<","<<location.location_ref.hgt<<","<<location.location_ref.ref<<","<<location.location_ref.sim_timestamp<<"]\n";
    }
    return 0;
}
