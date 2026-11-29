#include "../RouteGraph.h"
#include "scriptfunx_set_agent_var_strings_by_graphroute_neighbors_ids.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "redismanager.h"
#include "ConnectionGraph.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_var_strings_by_graphroute_neighbors_ids::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 4) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;

    const auto agentidstr = sfx_extract_qstring(0);
    const auto varname = sfx_extract_qstring(1);
    generic_type& errorgt   = parameters[2];
    const auto dbgcode = sfx_extract_integer(3);

    Instagent * agent = nullptr;
    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
    }

    if (dbgcode == -1)
    {
        std::cout << "Debugging Context: scriptfunx_set_agent_var_strings_by_graphroute_neighbors_ids \n";
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    QStringList retvaltmp;
    UINT64 aid = agent->instagent_id();

    bool bDeal = false;
    auto smdlist = agent->sensingmedia_indexes();

    auto itor = std::find_if(smdlist.begin(),
                             smdlist.end(),[&agent](const std::unordered_map<ifldmd::SensingMediaIdType, std::tuple<ifldmd::FieldMediaIndexType, QString, ifldmd::WAVE_PTY_USAGE_TYPE> > ::value_type &vt){
                                 const ifldmd::SensingMediaIdType& sensingmedia_modsig_idtmp = vt.first;
                                 ifldmd::InstSensingMedia * smd = agent->sensingmedia_or_null(sensingmedia_modsig_idtmp);
                                 if(smd && smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___ &&
                                     ((smd->usage_type() == ifldmd::WAVE_PTY_USAGE_DETECTION || smd->usage_type() == ifldmd::WAVE_PTY_USAGE__INFRARED  || smd->usage_type() == ifldmd::WAVE_PTY_USAGE___COMM___)))
                                 {
                                     return true;
                                 }
                                 return false;
                             });
    if(itor != smdlist.end())
    {
        bDeal = true;
    }
    if(!bDeal)
    {
        double td = -1;
        memcpy(errorgt.data, &td, sizeof(td));
        return -1;
    }

    auto neighbors = iagnt::RouteGraph::getInstance().get_node_neighbors(aid);
    if(!neighbors.empty())
    {
        for(auto item:neighbors)
        {
            retvaltmp.push_back(item);
        }
    }
#ifdef ENABLE_TRACE_LOG
    if(!retvaltmp.isEmpty())
    {
        QString retvaltmplist;
        for(auto retvaltmpitem : retvaltmp)
        {
            retvaltmplist+= QString("%1 ").arg(retvaltmpitem);
        }
        std::stringstream ss;
        ss<<agent->instagent_id()<<" varname "<<varname.toStdString() <<" varvalue "<<retvaltmplist.toStdString();
        TRACE_LOG_PRINT_EX2(ss);
    }
#endif

    // get the variable as strings
    auto varpool = agent->varpool();

    // 设定参数
    bool bok = varpool->set_var_data<QStringList>(varname, retvaltmp);
    if (!bok) {
        double td = 24;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }


    // update error code
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));

    return 0;

}
