#include "scriptfunx_smd_create_with.h"
#include "ScriptDefines.h"
#include "InstFieldMedia.h"
#include "InstagentCommon.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_smd_create_with::operator()(std::string& result,
                                                     parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 4) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    const auto fldkwd   = sfx_extract_qstring(0);
    const auto wkmd    = sfx_extract_integer(1);
    generic_type& errorgt   = parameters[2];
    const auto dbgcode = sfx_extract_integer(3);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_smd_create_with" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto fldmdok = false;
    auto fldidx = agent->fieldmedia_index_by_keyword(fldkwd, fldmdok);
    if (!fldmdok) {
        fldidx = iagnt::InstagentCommon::extract_key_number(fldkwd);
    }
    auto fldmd = agent->fieldmedia_or_null(fldidx);

    if (!fldmd) {
        double td = 16;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    ifldmd::SensingMediaIdType smdid = iagnt::InstagentCommon::generate_random_positive_uint64();
    bool ok = false;
    smdid = fldmd->create_sensingmedia(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd),
                                       "",
                                       smdid,
                                       0,
                                       ok);
    if (!ok) {
        double td = 18;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    result = QString::number(smdid).toStdString();

    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
