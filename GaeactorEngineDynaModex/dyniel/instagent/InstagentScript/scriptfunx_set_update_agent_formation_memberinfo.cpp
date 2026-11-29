#include "scriptfunx_set_update_agent_formation_memberinfo.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_update_agent_formation_memberinfo::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 4) return 0;
    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_number;
    const auto agentidstr  = sfx_extract_qstring(0);
    auto elementname  = sfx_extract_qstring(1);
    auto elementvalue  = parameters[2];
    const auto dbgcode = sfx_extract_integer(3);


    uint64_t agentid = agentidstr.toULongLong();
    double _isupdate = -1;
    Instagent * agent = nullptr;
    double setval_d = 0.0;
    QString setval_s = "";
    auto deal=[&]()->int32_t{
        bool bupdate = false;
        if (agent)
        {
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
                    std::cout << "Debugging Context: scriptfunx_set_update_agent_formation_memberinfo" <<agentid<<" "
                              << elementname.toStdString()<<" param type error\n";
                }
            };

            if(/*(elementname == FORMATION_CODE) ||*/
                (elementname == FORMATION_NAME) ||
                (elementname == FORMATION_NAMEI18N) ||
                (elementname == FORMATION_PATTERN) ||
                (elementname == FORMATION_PATTERNPARAMS))
            {
                auto _old_tagFormationInfo =  iagnt::InstagentFormationsPool::instance().get_agent_formation_info(agentid);
                if(_old_tagFormationInfo.has_value())
                {
                    iagnt::InstagentFormationsPool::tagFormationsItemInfo  _tagFormationInfo = _old_tagFormationInfo.value();
                    /*if(elementname == FORMATION_CODE)
                    {
                        dstillparam(1);
                        _old_tagFormationInfo->m_formationCode = setval_s;
                    }
                    else */if(elementname == FORMATION_NAME)
                    {
                        dstillparam(1);
                        _old_tagFormationInfo->m_formationName = setval_s;
                    }
                    else if(elementname == FORMATION_NAMEI18N)
                    {
                        dstillparam(1);
                        _old_tagFormationInfo->m_formationNameI18n = setval_s;
                    }
                    else if(elementname == FORMATION_PATTERN)
                    {
                        dstillparam(2);
                        _old_tagFormationInfo->m_formationPattern = setval_d;
                    }
                    else if(elementname == FORMATION_PATTERNPARAMS)
                    {
                        dstillparam(1);
                        _old_tagFormationInfo->m_formationPatternParams = setval_s;
                    }

                    bupdate = iagnt::InstagentFormationsPool::instance().update_formation_info(_old_tagFormationInfo->m_formationSig, std::move(_tagFormationInfo));
                }
            }
            else if(elementname == FORMATION_MAINROOT)
            {
                dstillparam(1);
                bupdate = iagnt::InstagentFormationsPool::instance().update_agent_formation_mainroot(agentid, setval_s.toULongLong());
            }
            else if(FORMATION_ISMAINROOT == elementname )
            {
                bupdate = iagnt::InstagentFormationsPool::instance().update_agent_formation_mainroot(agentid, agentid, (sfx_extract_integer(2) == 1) ? true : false);
            }
            else if(FORMATION_MEMBERINFO_AGENTOFFSETX == elementname ||
                     FORMATION_MEMBERINFO_AGENTOFFSETY == elementname ||
                     FORMATION_MEMBERINFO_AGENTOFFSETZ == elementname ||
                     FORMATION_MEMBERINFO_MEMBERINDEX == elementname ||
                     FORMATION_MEMBERINFO_MEMBERLEVELPATH == elementname)
            {
                auto _old_tagFormationMemberInfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info(agentid);
                if(_old_tagFormationMemberInfo.has_value())
                {
                    iagnt::InstagentFormationsPool::tagFormationMemberInfo  _tagFormationMemberInfo = _old_tagFormationMemberInfo.value();
                    switch(elementvalue.type)
                    {
                    case generic_type::e_scalar:
                    {                        
                        dstillparam(2);
                        if(elementname == FORMATION_MEMBERINFO_AGENTOFFSETX)
                        {
                            _tagFormationMemberInfo.agentOffsetx = setval_d;
                        }
                        else if(elementname == FORMATION_MEMBERINFO_AGENTOFFSETY)
                        {
                            _tagFormationMemberInfo.agentOffsety = setval_d;
                        }
                        else if(elementname == FORMATION_MEMBERINFO_AGENTOFFSETZ)
                        {
                            _tagFormationMemberInfo.agentOffsetz = setval_d;
                        }
                        else if(elementname == FORMATION_MEMBERINFO_MEMBERINDEX)
                        {
                            _tagFormationMemberInfo.memberIndex = setval_d;
                        }
                    }
                    break;
                    case exprtk::type_store<double>::e_string:
                    {                        
                        dstillparam(1);
                        if(elementname == FORMATION_MEMBERINFO_MEMBERLEVELPATH)
                        {
                            _tagFormationMemberInfo.memberLevelPath = setval_s;
                        }
                    }
                    break;
                    case exprtk::type_store<double>::e_unknown:
                    case generic_type::e_vector: {}
                    break;
                    }

                    bupdate = iagnt::InstagentFormationsPool::instance().update_agent_formationmember_info(agentid, std::move(_tagFormationMemberInfo));
                }
            }
        }
        return bupdate?1:0;
    };

    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
        _isupdate = deal();
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
        _isupdate = deal();
    }

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_update_agent_formation_memberinfo" <<agentid<<" "
                  << elementname.toStdString()<<" "
                  <<_isupdate<<" "
                  << setval_d<<" "
                  << setval_s.toStdString()<< "\n";
    }

    return _isupdate;
}
