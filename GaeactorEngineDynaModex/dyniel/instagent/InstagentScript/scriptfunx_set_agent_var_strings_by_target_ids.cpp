#include "scriptfunx_set_agent_var_strings_by_target_ids.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "redismanager.h"
#include "GaeaComm.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_var_strings_by_target_ids::operator()(parameter_list_t parameters)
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

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_set_agent_var_strings_by_target_ids" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    // extract target ids w.r.t. the current agent
    QStringList retvaltmp;
    //////////////////////////////////////////////////////////////////////
#ifdef USING_TRANS_BY_ECAL
    std::set<UINT64> retagenytids;
    std::vector<UINT64> queryagentids;
    queryagentids.push_back(agent->instagent_id());
    AGENTB_MODSIG_AGENTA_SENSINGCONNCTIONS sensingconnectitones = gaeacomm::GaeaComm::getInstance().conn_channel().getSensingConnectiones(queryagentids);

    auto sensingconnectitones_itor = sensingconnectitones.cbegin();
    while(sensingconnectitones_itor != sensingconnectitones.cend())
    {
        const MODSIG_AGENTA_SENSINGCONNCTIONS& modsig_hashmap_val = sensingconnectitones_itor->second;
        for(auto modsigitor = modsig_hashmap_val.cbegin(); modsigitor != modsig_hashmap_val.cend(); modsigitor++)
        {
            const AGENTA_SENSINGCONNCTIONS &aidscs = modsigitor->second;
            for(auto aidscs_itor = aidscs.cbegin(); aidscs_itor != aidscs.cend(); aidscs_itor++)
            {
                const gaeacomm::SensingConnection& sc = aidscs_itor->second;
                if((sc.bvalid_ == E_EVENT_MODE_REMOVE) ? false:true)
                {
                    retagenytids.insert(sc.agnt_aid_);
                }
            }
        }
        sensingconnectitones_itor++;
    }
    auto retagenytids_itor = retagenytids.begin();
    while(retagenytids_itor != retagenytids.end())
    {
        retvaltmp.push_back(QString::number(*retagenytids_itor));
        retagenytids_itor++;
    }
#else

    //bid 获取redis hashkey 的头 sns_bid_
    auto bid_hash_key = gaeacomm::ConnectionGraph::get_sensing_hash_bid_head_key(agent->instagent_id()).toStdString();
    //////////////////////////////////////////////////////////////////////
    //获取 bid_hash_key【sns_bid_xxxx】-modsig【sns_msig_xxxx】-val【sns_b_m_to_a_[bid]-[modsig]】[ val 是 该 bid - mdsig 组成的 hashkey]
    std::unordered_map<QString,std::string> modsig_hashmap_val;
    RedisManager::getInstance().get_hash_map(bid_hash_key, modsig_hashmap_val);
    auto sensing_modsig_prefix = gaeacomm::ConnectionGraph::get_sensing_hash_field_modsig_head();
    //获取遍历 bid_hash_key【sns_bid_xxxx】-modsig【sns_msig_xxxx】-val【sns_b_m_to_a_[bid]-[modsig]】 中的每一项
    for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
    {
        //modsig【sns_msig_xxxx】
        QString modsigstr_val = modsigitor->first.mid(sensing_modsig_prefix.size(), modsigitor->first.size() - sensing_modsig_prefix.size());
        //val【sns_b_m_to_a_[bid]-[modsig]】
        std::string val = modsigitor->second;
        //获取val【sns_b_m_to_a_[bid]-[modsig]】 发现的 target id 项
        std::unordered_map<QString,std::string> _hashmap_val;
        RedisManager::getInstance().get_hash_map(val, _hashmap_val);
        if(!_hashmap_val.empty())
        {
            for(auto itor = _hashmap_val.begin(); itor != _hashmap_val.end(); itor++)
            {
                if(!itor->second.empty())
                {
                    if(itor->second.size() == sizeof(gaeacomm::SensingConnection))
                    {
                        gaeacomm::SensingConnection sc;
                        memcpy(&sc, itor->second.c_str(),sizeof(gaeacomm::SensingConnection));
                        if((sc.bvalid_ == E_EVENT_MODE_REMOVE) ? false:true)
                        {
                            retvaltmp.push_back(itor->first);
                        }
                    }
                }
            }
        }
    }
#endif

    //////////////////////////////////////////////////////////////////////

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

//    if(!retvaltmp.isEmpty())
//    {
//        QString retvaltmplist;
//        for(auto retvaltmpitem : retvaltmp)
//        {
//            retvaltmplist+= QString("%1 ").arg(retvaltmpitem);
//        }
//        std::stringstream ss;
//        ss<<agent->instagent_id()<<" varname "<<varname.toStdString() <<" varvalue "<<retvaltmplist.toStdString();
//        std::cout<<"agent target ids "<<ss.str()<<std::endl;
//    }

    // get the variable as strings
    auto varpool = agent->varpool();

    // 设定参数
    bool bok = varpool->set_var_data<QStringList>(varname, retvaltmp);
    if (!bok) {
        double td = 24;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }


//    QStringList targetidsval;
//    bool btargetidsok = agent->varpool()->get_var_data_stringlist(varname,targetidsval);
//    if(btargetidsok)
//    {
//        if(!targetidsval.isEmpty())
//        {
//            QString retvaltmplist;
//            for(auto retvaltmpitem : targetidsval)
//            {
//                retvaltmplist+= QString("%1 ").arg(retvaltmpitem);
//            }
//            std::stringstream ss;
//            ss<<agent->instagent_id()<<" varname "<<varname.toStdString() <<" -------------  get set varvalue "<<retvaltmplist.toStdString();
//            std::cout<<"agent target ids "<<ss.str()<<std::endl;
//        }
//    }


    // update error code
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));

    return 0;

}
