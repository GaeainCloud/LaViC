#include "scriptfunx_get_formationinfo.h"
#include "ScriptDefines.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_get_formationinfo::operator()(std::string& result,parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 5) return 0;
    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto formationCode  = sfx_extract_qstring(0);
    auto elementname  = sfx_extract_qstring(1);
    generic_type& element_val_d  = parameters[2];
    generic_type& statuscode   = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);

    double status_code = 0;
    result = "";

    if((elementname == FORMATION_CODE) ||
        (elementname == FORMATION_NAME) ||
        (elementname == FORMATION_NAMEI18N) ||
        (elementname == FORMATION_PATTERN) ||
        (elementname == FORMATION_PATTERNPARAMS) ||
        (elementname == FORMATION_MAINROOT))
    {
        if(elementname == FORMATION_MAINROOT)
        {
            std::optional<uint64_t> mainroot_agent = iagnt::InstagentFormationsPool::instance().get_formation_mainroot_by_code(formationCode);
            if(mainroot_agent.has_value())
            {
                result = QString::number(mainroot_agent.value()).toStdString();
                status_code = 1;
            }
        }
        else
        {
            std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
            if(formationSig_opt.has_value())
            {
                QString formationSig = formationSig_opt.value();
                auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_formation_info(formationSig);
                if(_old_tagFormationInfo.has_value())
                {
                    if(elementname == FORMATION_CODE)
                    {
                        result = _old_tagFormationInfo.value().m_formationCode.toStdString();
                    }
                    else if(elementname == FORMATION_NAME)
                    {
                        result = _old_tagFormationInfo.value().m_formationName.toStdString();
                    }
                    else if(elementname == FORMATION_NAMEI18N)
                    {
                        result = _old_tagFormationInfo.value().m_formationNameI18n.toStdString();
                    }
                    else if(elementname == FORMATION_PATTERN)
                    {
                        memcpy(element_val_d.data, &_old_tagFormationInfo.value().m_formationPattern, sizeof(_old_tagFormationInfo.value().m_formationPattern));
                    }
                    else if(elementname == FORMATION_PATTERNPARAMS)
                    {
                        result = _old_tagFormationInfo.value().m_formationPatternParams.toStdString();
                    }
                    status_code = 1;
                }
            }
        }
    }
    else if((elementname == FORMATION_GET_SIZE))
    {
        auto formations_szie = iagnt::InstagentFormationsPool::instance().get_formations_info();
        memcpy(element_val_d.data, &formations_szie, sizeof(formations_szie));
        status_code = 1;
    }
    else if((elementname == FORMATION_ELEMENT_SIG))
    {
        auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_formations_info();
        int32_t index = sfx_extract_integer(2);
        auto target_formationsig = iagnt::InstagentFormationsPool::instance().get_formationsig_by_index(index);
        if(target_formationsig.has_value())
        {
            result = target_formationsig.value().toStdString();
            status_code = 1;
        }
    }
    else if((elementname == FORMATION_ELEMENT_CODE))
    {
        auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_formations_info();
        int32_t index = sfx_extract_integer(2);
        auto target_formationsig = iagnt::InstagentFormationsPool::instance().get_formationcode_by_index(index);
        if(target_formationsig.has_value())
        {
            result = target_formationsig.value().toStdString();
            status_code = 1;
        }
    }
    memcpy(statuscode.data, &status_code, sizeof(status_code));
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_formationinfo" << formationCode.toStdString()<<" "
                  << elementname.toStdString()<<" "
                  << status_code<<" "
                  << result<< "\n";
    }
    return status_code;
}
