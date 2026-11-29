#include "scriptfunx_smd_field_tmpl_exists.h"
#include "ScriptDefines.h"
#include "InstFieldMedia.h"
#include "InstagentCommon.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_smd_field_tmpl_exists::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 6) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;

    const auto agentidstr   = sfx_extract_qstring(0);
    const auto fldkey   = sfx_extract_qstring(1);
    const auto tmplmodsig   = sfx_extract_qstring(2);
    const auto modsig    = sfx_extract_qstring(3);
    generic_type& errorgt   = parameters[4];
    const auto dbgcode = sfx_extract_integer(5);

    auto agent = sfx_get_agent;

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto smdid = modsig.toULongLong();

    auto smd = agent->sensingmedia_or_null_by_fieldkey_tmplsig_modsig(fldkey,tmplmodsig, smdid);
    if (nullptr == smd)
    {
        smd = agent->sensingmedia_or_null_by_fieldkey_tmplsig_associationmodsig(fldkey,tmplmodsig,agentidstr.toULongLong(),  smdid);
    }
    auto result = smd != nullptr ? 1 : 0;
    if (dbgcode == 2) {
            std::cout << "scriptfunx_smd_field_tmpl_exists" <<" smdid id "<< smdid<<" result "<<result<< std::endl;
    }
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return result;

}
