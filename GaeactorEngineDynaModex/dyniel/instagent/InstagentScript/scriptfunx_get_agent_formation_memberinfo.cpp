#include "scriptfunx_get_agent_formation_memberinfo.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_formation_memberinfo::operator()(std::string& result,parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 5) return 0;
    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentidstr  = sfx_extract_qstring(0);
    auto elementname  = sfx_extract_qstring(1);
    generic_type& element_val_d   = parameters[2];
    generic_type& statuscode   = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);

    result = "";
    Instagent * agent = nullptr;
    uint64_t agentid = agentidstr.toULongLong();
    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
        agentid = agent->agentId();
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentid);
    }
    double status_code = 0;
    if (agent)
    {
        if(FORMATION_SIG == elementname ||
            (elementname == FORMATION_CODE) ||
            (elementname == FORMATION_NAME) ||
            (elementname == FORMATION_NAMEI18N) ||
            (elementname == FORMATION_PATTERN) ||
            (elementname == FORMATION_PATTERNPARAMS)||
            (elementname == FORMATION_MAINROOT))
        {
            if(FORMATION_SIG == elementname)
            {
                auto formationSig = iagnt::InstagentFormationsPool::instance().get_agent_formation_info_formationSig(agentid);
                if(formationSig.has_value())
                {
                    result=formationSig.value().toStdString();
                    status_code = 1;
                }
            }
            else if(elementname == FORMATION_MAINROOT)
            {
                std::optional<uint64_t> mainroot_agent = iagnt::InstagentFormationsPool::instance().get_agent_formation_mainroot(agentid);
                if(mainroot_agent.has_value())
                {
                    result = QString::number(mainroot_agent.value()).toStdString();
                }
            }
            else
            {
                auto _old_tagFormationInfo =  iagnt::InstagentFormationsPool::instance().get_agent_formation_info(agentid);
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
                        status_code = 1;
                    }
                    else if(elementname == FORMATION_PATTERNPARAMS)
                    {
                        result = _old_tagFormationInfo.value().m_formationPatternParams.toStdString();
                    }
                    status_code = 1;
                }
            }
        }
        else if(FORMATION_MEMBERINFO_AGENTOFFSETX == elementname ||
                 FORMATION_MEMBERINFO_AGENTOFFSETY == elementname ||
                 FORMATION_MEMBERINFO_AGENTOFFSETZ == elementname ||
                 FORMATION_ISMAINROOT == elementname ||
                 FORMATION_MEMBERINFO_MEMBERINDEX == elementname ||
                 FORMATION_MEMBERINFO_MEMBERLEVELPATH == elementname)
        {
            auto _old_tagFormationMemberInfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info(agentid);

            if(_old_tagFormationMemberInfo.has_value())
            {
                iagnt::InstagentFormationsPool::tagFormationMemberInfo  _tagFormationMemberInfo = _old_tagFormationMemberInfo.value();
                if(elementname == FORMATION_MEMBERINFO_AGENTOFFSETX)
                {
                    memcpy(element_val_d.data, &_tagFormationMemberInfo.agentOffsetx, sizeof(_tagFormationMemberInfo.agentOffsetx));
                    status_code = 1;
                }
                else if(elementname == FORMATION_MEMBERINFO_AGENTOFFSETY)
                {
                    memcpy(element_val_d.data, &_tagFormationMemberInfo.agentOffsety, sizeof(_tagFormationMemberInfo.agentOffsety));
                    status_code = 1;
                }
                else if(elementname == FORMATION_MEMBERINFO_AGENTOFFSETZ)
                {
                    memcpy(element_val_d.data, &_tagFormationMemberInfo.agentOffsetz, sizeof(_tagFormationMemberInfo.agentOffsetz));
                    status_code = 1;
                }
                else if(elementname == FORMATION_ISMAINROOT)
                {
                    double td = -1;
                    td = (_tagFormationMemberInfo.isMainRoot) ? 1 : 0;
                    memcpy(element_val_d.data, &td, sizeof(td));
                    status_code = 1;
                }
                else if(elementname == FORMATION_MEMBERINFO_MEMBERINDEX)
                {
                    double td = -1;
                    td = _tagFormationMemberInfo.memberIndex;
                    memcpy(element_val_d.data, &td, sizeof(td));
                    status_code = 1;
                }
                else if(elementname == FORMATION_MEMBERINFO_MEMBERLEVELPATH)
                {
                    result = _tagFormationMemberInfo.memberLevelPath.toStdString();
                    status_code = 1;
                }
            }
        }
    }
    memcpy(statuscode.data, &status_code, sizeof(status_code));
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_formation_memberinfo " <<agentid<<" "
                  << elementname.toStdString()<<" "
                  << status_code<<" "
                  << *(double*)(element_val_d.data)<<" "
                  << result<< "\n";
    }
    return 1;
}
