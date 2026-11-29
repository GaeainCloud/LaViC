#include "scriptfunx_is_contain_smd_create_by_tmpl.h"
#include "ScriptDefines.h"
#include "InstFieldMedia.h"
#include "InstSensingMedia.h"
#include "InstagentCommon.h"
#include "GengineCommon.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_is_contain_smd_create_by_tmpl::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 5) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    const auto fldkey   = sfx_extract_qstring(0);
    const auto tmplmodsig   = sfx_extract_qstring(1);
    const auto wkmd    = sfx_extract_integer(2);
    generic_type& errorgt   = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_is_contain_smd_create_by_tmpl" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    ifldmd::InstFieldMedia * fldmd = agent->fieldmedia_or_null_by_fieldkey(fldkey);
    if (!fldmd) {
        double td = 16;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto smd = fldmd->sensingmedia_or_null_by_workingmode(tmplmodsig,static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
//    if(smd && smd->workingmode() == ifldmd::FMD_WKMD___SEARCH___)
//    {
//        return 1.0;
//    }
//    if (dbgcode == 2) {
//        std::cout << "scriptfunx_is_contain_smd_create_by_tmpl" <<" fldmd id "<< fldidx<<" fldkwd "<<fldkwd.toStdString()<<" no cotain "<<tmplmodsig.toStdString()<<" wkmd  "<< wkmd<<"\n";
//    }


    //检查指定工作模式的smd是否存在
    if(smd && smd->is_valid() && smd->workingmode() == static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd))
    {
        //存在 有效 工作模式一致
        return 1.0;
    }
    if (dbgcode == 2) {
        std::cout << "scriptfunx_is_contain_smd_create_by_tmpl" <<" fldkey "<<fldkey.toStdString()<<" no cotain "<<tmplmodsig.toStdString()<<" wkmd  "<< wkmd<<"\n";
    }
    return 0.0;
}
