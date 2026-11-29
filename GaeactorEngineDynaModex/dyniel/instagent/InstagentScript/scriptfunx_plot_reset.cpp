#include "scriptfunx_plot_reset.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "DynamicsBase.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_plot_reset::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 6) return 0;


    def_sfx_extract_integer;
    const auto dbgcode = sfx_extract_integer(0);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_plot_reset" << std::endl;
    }

    if (!agent) {
        return 0;
    }
    //    std::cout.precision(17);
    //    std::cout.precision(dbl::max_digits10);
    //    std::cout<<"navigate :"<<dt<<" "<<tgtlon<<" "<<tgtlat<<" "<<tgthgt<<" ref "<<tgtref<<std::endl;
    auto dynamics = agent->current_dynamics_or_null();
    dynamics->plot_reset();
    return int(0);
}
