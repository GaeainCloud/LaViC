#include "scriptfunx_set_update_formationinfo.h"
#include "ScriptDefines.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_update_formationinfo::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 4) return 0;
    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_number;
    const auto formationCode  = sfx_extract_qstring(0);
    auto elementname  = sfx_extract_qstring(1);
    auto elementvalue  = parameters[2];
    const auto dbgcode = sfx_extract_integer(3);

    double setval_d = 0.0;
    QString setval_s = "";

    auto dstillparam =[&](const int & itype)
    {
        if(elementvalue.type == generic_type::e_string && itype == 1)
        {
            setval_s  = sfx_extract_qstring(2);
        }
        else if(elementvalue.type == generic_type::e_scalar && itype == 2)
        {
            setval_d = sfx_extract_number(2);
        }
        else
        {
            std::cout << "Debugging Context: scriptfunx_set_update_formationinfo" << formationCode.toStdString()<<" "
                      << elementname.toStdString()<<" param type error\n";
        }
    };

    bool bupdate = false;
    if(/*"formationsig" == elementname ||
        (elementname == "formationcode") ||*/
        (elementname == "formationname") ||
        (elementname == "formationnamei8n") ||
        (elementname == "formationpattern") ||
        (elementname == "formationpatternparams"))
    {
        std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
        if(formationSig_opt.has_value())
        {
            QString formationSig = formationSig_opt.value();

            auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_formation_info(formationSig);

            if(_old_tagFormationInfo.has_value())
            {
                iagnt::InstagentFormationsPool::tagFormationsItemInfo  _tagFormationInfo = _old_tagFormationInfo.value();
                _tagFormationInfo.m_formationSig = formationCode;
                /*if(elementname == "formationcode")
                {
                    setval_s  = sfx_extract_qstring(2);
                    _tagFormationInfo.m_formationCode = setval_s;
                }
                else */if(elementname == "formationname")
                {
                    dstillparam(1);
                    _tagFormationInfo.m_formationName =  setval_s;
                }
                else if(elementname == "formationnamei8n")
                {
                    dstillparam(1);
                    _tagFormationInfo.m_formationNameI18n =  setval_s;
                }
                else if(elementname == "formationpattern")
                {
                    dstillparam(2);
                    _tagFormationInfo.m_formationPattern =  setval_d;
                }
                else if(elementname == "formationpatternparams")
                {
                    dstillparam(1);
                    _tagFormationInfo.m_formationPatternParams = setval_s;
                }

                bupdate = iagnt::InstagentFormationsPool::instance().update_formation_info(formationSig, std::move(_tagFormationInfo));
            }
        }
    }
    else if(elementname == "mainroot")
    {
        dstillparam(1);
        iagnt::InstagentFormationsPool::instance().update_formation_mainroot_by_code(formationCode, setval_s.toULongLong());
    }

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_update_formationinfo" << formationCode.toStdString()<<" "
                  << elementname.toStdString()<<" "
                  <<bupdate<<" "
                  <<setval_d<<" "
                  <<setval_s.toStdString()<< "\n";
    }

    return bupdate ? 1 : 0;
}
