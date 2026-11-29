#include "scriptfunx_set_navigating.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "DynamicsBase.h"

#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_navigating::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;
    typedef typename generic_type::vector_view vector_t;

    if (parameters.size() < 3) return 0;


    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    def_sfx_extract_vector;
    const auto agentidstr   = sfx_extract_qstring(0);
    generic_type& param_values   = parameters[1];

    const auto dbgcode = sfx_extract_integer(2);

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
        std::cout << "get script agent  is failed " << std::endl;
        return 0;
    }
    bool bret =  false;
    if (param_values.size == 5)
    {
        auto ok = false;
        auto rtlocation = sfx_extract_vector(1, ok);
        if(ok)
        {
            bret = agent->navigate(rtlocation[0],
                                        rtlocation[1],
                                        rtlocation[2],
                                        rtlocation[3],
                                        rtlocation[4]);

        }
        if (dbgcode == 2)
        {
            std::cout << "scriptfunx_set_navigating agent navigate to "<<agentidstr.toStdString()<<" location:"<< rtlocation[0]<<" "<< rtlocation[1]<<" "<< rtlocation[2]<<" "<< rtlocation[3]<<" "<< rtlocation[4]<<" "<<bret<<" \n";
        }
    }

    return 0;
}
