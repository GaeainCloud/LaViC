#include "scriptfunx_smd_ctrl.h"
#include "ScriptDefines.h"
#include "InstFieldMedia.h"
#include "InstSensingMedia.h"
#include "InstagentCommon.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_smd_ctrl::operator()(std::string& result,
                                                   parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 5) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    const auto fldkey   = sfx_extract_qstring(0);
    const auto modsig   = sfx_extract_qstring(1);
    const auto pause    = sfx_extract_integer(2);
    generic_type& errorgt   = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_smd_ctrl" << std::endl;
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

    auto tolonglongok = false;
    auto modsigll = modsig.toULongLong(&tolonglongok);
    if (!tolonglongok) {
        double td = 17;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto smd = agent->sensingmedia_or_null(modsigll);

    if(smd)
    {
        smd->smd_ctrl( pause == 0 ? false:true);
        if (dbgcode == 2) {
            std::cout << "scriptfunx_smd_ctrl update exist " <<" fldkey "<< fldkey.toStdString()<<" modsigll id "<< modsigll<<" result "<<pause<< std::endl;
        }
    }
    else
    {
        if (dbgcode == 2) {
            std::cout << "scriptfunx_smd_ctrl update exist " <<" fldkey "<< fldkey.toStdString()<<" modsigll id "<< modsigll<<" result "<<pause<< std::endl;
        }
        double td = 18;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    //    static int iechocount = 0;
    //    std::cout<<"create echosence +++++++++ "<<modsigll<<" "<<++iechocount<<std::endl;

    result = modsig.toStdString();

    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
