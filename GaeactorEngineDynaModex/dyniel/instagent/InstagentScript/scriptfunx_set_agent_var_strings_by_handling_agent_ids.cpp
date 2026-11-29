#include "scriptfunx_set_agent_var_strings_by_handling_agent_ids.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "redismanager.h"
#include "GaeaComm.h"
#include "AosKernelCommon.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_var_strings_by_handling_agent_ids::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 6) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;

    const auto filterparam = sfx_extract_qstring(0);
    const auto agentidstr = sfx_extract_qstring(1);
    const auto varname = sfx_extract_qstring(2);
    const auto targetIdStr = sfx_extract_qstring(3);
    generic_type& errorgt   = parameters[4];
    const auto dbgcode = sfx_extract_integer(5);

    Instagent * agent = nullptr;
    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    // given target ids, convert to agent id
    // extract the handling ids to handle the targets


    QStringList alloc_agend_ids;
    //////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////
    std::list<UINT64> handling_ids;

    auto agentid = agent->instagent_id();
    auto agent_iffcode = agent->iffcode();
#ifdef USING_TRANS_BY_ECAL
    std::unordered_map<UINT64, bool> targethandingfollowagents = gaeacomm::GaeaComm::getInstance().conn_channel().get_target_handling_followagent(agentid, agent_iffcode.toStdString(), targetIdStr.toULongLong());

    for(auto targethandingfollowagents_itor = targethandingfollowagents.cbegin(); targethandingfollowagents_itor != targethandingfollowagents.cend(); targethandingfollowagents_itor++)
    {
        const UINT64 & followagentid = targethandingfollowagents_itor->first;
        if(targethandingfollowagents_itor->second)
        {
            QString followagentidstr = QString::number(followagentid);
            if(!alloc_agend_ids.contains(followagentidstr))
            {
                alloc_agend_ids.push_back(followagentidstr);
            }
        }
    }
#else

    QString fusion_id_str = "*";
    std::optional<std::string> fusion_id = gaeacomm::ConnectionRedis::get_iffcode_fusion_id(gaeacomm::ConnectionRedis::get_iffcode_head_key(agent_iffcode));
    if(fusion_id.has_value())
    {
        fusion_id_str = QString::fromStdString(fusion_id.value());
    }
#if 1

    QString detect_handing_id_key_head = QString(AGENTDETECT_STR) +"_";
    //获取该agent发现的指定targetfusionid 的项

    QString target_patternkey = detect_handing_id_key_head + gaeacomm::ConnectionRedis::get_tgtfsn_id_() + targetIdStr + "_";
    if(filterparam == "agentid_iffcode" || filterparam == "iffcode" || filterparam.isEmpty())
    {
        //过滤非指定agent发现的 或者 非本阵营发现的  【即指定agent 或者 agent阵营 发现的】
        target_patternkey += QString("%1").arg(fusion_id_str);
    }
    else if(filterparam == "all")
    {
        //不做过滤
        target_patternkey += QString("*");
    }
    std::unordered_map<QString,std::string> modsig_hashmap_val;
    modsig_hashmap_val = RedisManager::getInstance().get_hscan_match_key(gaeacomm::ConnectionRedis::get_agent_hash_head_key(agentid).toStdString() ,
                                                                         target_patternkey.toStdString());
    for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
    {
        if(modsigitor->second == VAL_VALID)
        {
            QString detect_handing_id_key = modsigitor->first;
            QString handleidstr = detect_handing_id_key.mid(detect_handing_id_key_head.size(), detect_handing_id_key.size() - detect_handing_id_key_head.size());

            std::unordered_map<QString,std::string> handleids_hashmap_val;
            RedisManager::getInstance().get_hash_map(handleidstr.toStdString(), handleids_hashmap_val);

#if 0
            std::string sensor_fusion_unit_id;
            for(auto modsigitor = handleids_hashmap_val.begin(); modsigitor != handleids_hashmap_val.end(); modsigitor++)
            {
                if(!modsigitor->first.isEmpty())
                {
                    if( modsigitor->first == PLACEHOLDER_STR)
                    {
                        sensor_fusion_unit_id = modsigitor->second;
                        break;
                    }
                }
            }


            if(filterparam == "agentid_iffcode" || filterparam == "iffcode" || filterparam.isEmpty())
            {
                //过滤非指定agent发现的 或者 非本阵营发现的  【即指定agent 或者 agent阵营 发现的】
                if(sensor_fusion_unit_id != fusion_id_str.toStdString())
                {
                    continue;
                }
            }
#endif
            for(auto modsigitor = handleids_hashmap_val.begin(); modsigitor != handleids_hashmap_val.end(); modsigitor++)
            {
                if(!modsigitor->first.isEmpty() && !modsigitor->first.startsWith(PLACEHOLDER_STR))
                {
                    if(!alloc_agend_ids.contains(modsigitor->first))
                    {
                        alloc_agend_ids.push_back(modsigitor->first);
                    }
                }
            }
        }
    }
#else

#if 1
        //redis存储的targetid 为 trt_id_xxxxxxx【targetid】_xxxxxxx【sensorcluster id】_xxxxxxx【sensoid】_xxxxxxx【iffcode】
    QString target_patternkey = gaeacomm::ConnectionGraph::get_target_hashkey_head() + targetIdStr + "_*_";
    if(filterparam == "agentid_iffcode" || filterparam.isEmpty())
    {
        //过滤非指定agent发现的 或者 非本阵营发现的  【即指定agent 或者 agent阵营 发现的】
        target_patternkey += QString("%1_%2").arg(QString::number(agentid)).arg(agent_iffcode);
    }
    else if(filterparam == "agentid")
    {
        //过滤非指定agent发现的
        target_patternkey += QString("%1_*").arg(QString::number(agentid));
    }
    else if(filterparam == "iffcode")
    {
        //过滤非指定agent 阵营发现的
        target_patternkey += QString("*_%1").arg(agent_iffcode);
    }
    else if(filterparam == "all")
    {
        //不做过滤
        target_patternkey += QString("*_*");
    }
    //redis存储的targetid 为 trt_id_xxxxxxx【targetid】_xxxxxxx【sensorcluster id】_xxxxxxx【sensoid】_xxxxxxx【iffcode】
    auto matchtargetid_str = RedisManager::getInstance().get_all_match_key(target_patternkey.toStdString());
    for(auto target_hash_key : matchtargetid_str)
    {
        //        std::cout<<"agent id"<<agent->instagent_id()<<" iffcode "<<agent->iffcode().toStdString()<<" " <<target_hash_key<<" \n ";
        std::unordered_map<QString,std::string> modsig_hashmap_val;
        RedisManager::getInstance().get_hash_map(target_hash_key, modsig_hashmap_val);
        for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
        {
            if(!modsigitor->second.empty())
            {
                if(modsigitor->second.size() == sizeof(gaeacomm::TargetInformationBase))
                {
                    gaeacomm::TargetInformationBase sc;
                    memcpy(&sc, modsigitor->second.c_str(),sizeof(gaeacomm::TargetInformationBase));
                    if(sc.bvalid_)
                    {
                        handling_ids.push_back(sc.handling_agnt_ids_hash_key);
                    }
                }
            }
        }
    }
#else
        //从 iffcode_agent_目标表中 首先获取符合  iffcode_agent_ 的信息
    QString patternkey = gaeacomm::ConnectionGraph::get_iff_agent_hashkey_head();
    if(filterparam == "agentid_iffcode" || filterparam.isEmpty())
    {
        //过滤非指定agent发现的 或者 非本阵营发现的  【即指定agent 或者 agent阵营 发现的】
        patternkey += QString("%1_%2").arg(agent_iffcode).arg(QString::number(agentid));
    }
    else if(filterparam == "agentid")
    {
        //过滤非指定agent发现的
        patternkey += QString("*_%1").arg(QString::number(agentid));
    }
    else if(filterparam == "iffcode")
    {
        //过滤非指定agent 阵营发现的
        patternkey += QString("%1_*").arg(agent_iffcode);
    }
    else if(filterparam == "all")
    {
        //不做过滤
        patternkey += QString("*_*");
    }
    //根据 iffcode_agent_ 获取 target信息
    std::unordered_map<QString,std::string> target_match_keys;
    auto match_hash_key_str = RedisManager::getInstance().get_all_match_key(patternkey.toStdString());
    for(auto match_hash_key : match_hash_key_str)
    {
        auto targhtpatternkey = gaeacomm::ConnectionGraph::get_target_hashkey_head().toStdString() + targetIdStr.toStdString();

        std::unordered_map<QString,std::string> modsig_hashmap_val;
        modsig_hashmap_val = RedisManager::getInstance().get_hscan_match_key(match_hash_key, targhtpatternkey);
        for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
        {
            if(modsigitor->second == VAL_VALID)
            {
                target_match_keys.insert(std::make_pair(modsigitor->first, modsigitor->second));
            }
        }
    }
    for(auto target_match_keys_itor = target_match_keys.begin(); target_match_keys_itor != target_match_keys.end(); target_match_keys_itor++)
    {
        auto &target_hash_key = target_match_keys_itor->first;

        std::unordered_map<QString,std::string> modsig_hashmap_val;
        RedisManager::getInstance().get_hash_map(target_hash_key.toStdString(), modsig_hashmap_val);
        for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
        {
            if(!modsigitor->second.empty())
            {
                if(modsigitor->second.size() == sizeof(gaeacomm::TargetInformationBase))
                {
                    gaeacomm::TargetInformationBase sc;
                    memcpy(&sc, modsigitor->second.c_str(),sizeof(gaeacomm::TargetInformationBase));
                    if(sc.bvalid_)
                    {
                        handling_ids.push_back(sc.handling_agnt_ids_hash_key);
                    }
                }
            }
        }
    }
#endif

    {
        auto itor = handling_ids.begin();
        while(itor != handling_ids.end())
        {
            QString handlestr_val = QString::number(*itor);
            auto handleidstr = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(targetIdStr.toULongLong(), handlestr_val.toULongLong());
            std::unordered_map<QString,std::string> handleids_hashmap_val;
            RedisManager::getInstance().get_hash_map(handleidstr.toStdString(), handleids_hashmap_val);

            std::string sensor_fusion_unit_id;
            QString biffcodestr;
            for(auto modsigitor = handleids_hashmap_val.begin(); modsigitor != handleids_hashmap_val.end(); modsigitor++)
            {
                if(!modsigitor->first.isEmpty())
                {
                    if( modsigitor->first == PLACEHOLDER_STR)
                    {
                        sensor_fusion_unit_id = modsigitor->second;

                        std::optional<std::string> biffcode = gaeacomm::ConnectionRedis::get_fusion_id_iffcode(gaeacomm::ConnectionRedis::get_iffcode_field_head_key(QString::fromStdString(sensor_fusion_unit_id).toULongLong()));
                        if(biffcode.has_value())
                        {
                            biffcodestr = QString::fromStdString(biffcode.value());
                        }
                        break;
                    }
                }
            }

            if(filterparam == "agentid_iffcode" || filterparam.isEmpty())
            {
                //过滤非指定agent发现的 或者 非本阵营发现的  【即指定agent 或者 agent阵营 发现的】
                if(biffcodestr != agent->iffcode())
                {
                    continue;
                }
            }
            else if(filterparam == "iffcode")
            {
                //过滤非指定agent 阵营发现的
                if(biffcodestr != agent->iffcode())
                {
                    continue;
                }
            }

            for(auto modsigitor = handleids_hashmap_val.begin(); modsigitor != handleids_hashmap_val.end(); modsigitor++)
            {
                if(!modsigitor->first.isEmpty() && !modsigitor->first.startsWith(PLACEHOLDER_STR))
                {
                    if(!alloc_agend_ids.contains(modsigitor->first))
                    {
                        alloc_agend_ids.push_back(modsigitor->first);
                    }
                }
            }
            itor++;
        }
    }
#endif
#endif


#ifdef ENABLE_TRACE_LOG
    if(!alloc_agend_ids.isEmpty())
    {
        QString retvaltmplist;
        for(auto retvaltmpitem : alloc_agend_ids)
        {
            retvaltmplist+= QString("%1 ").arg(retvaltmpitem);
        }
        std::stringstream ss;
        ss<<agent->instagent_id()<<" varname "<<varname.toStdString() <<" varvalue "<<retvaltmplist.toStdStriong();
        TRACE_LOG_PRINT_EX2(ss);
    }
#endif
//    if(!handling_ids.empty() ||  !alloc_agend_ids.isEmpty())
//    {
//        QString retvaltmplist;
//        retvaltmplist += "handle ids:";
//        for(auto handling_ids_item : handling_ids)
//        {
//            retvaltmplist+= QString("%1 ").arg(handling_ids_item);
//        }
//        retvaltmplist += "agents ids:";
//        for(auto retvaltmpitem : alloc_agend_ids)
//        {
//            retvaltmplist+= QString("%1 ").arg(retvaltmpitem);
//        }
//        std::stringstream ss;
//        ss<<agent->instagent_id()<<" varname "<<varname.toStdString() <<" varvalue "<<retvaltmplist.toStdString();
//        std::cout<<"target handle ids "<<ss.str()<<std::endl;
//    }

    auto varpool = agent->varpool();

    // 设定参数
    bool bok = varpool->set_var_data<QStringList>(varname, alloc_agend_ids);

    if (!bok) {
        double td = 24;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    //////////////////////////////////////////////////////////////////////


    if (dbgcode == 2) {
        std::cout << "Debugging Context: scriptfunx_set_agent_var_strings_by_handling_agent_ids";
        QStringList handleagentidsval;
        bool bhandleagentidsvalok = agent->varpool()->get_var_data_stringlist("handleagentids",handleagentidsval);
        if(bhandleagentidsvalok)
        {
            if(!handling_ids.empty() ||  !handleagentidsval.isEmpty())
            {
                QString retvaltmplist;
                retvaltmplist += "handle ids:";
                for(auto handling_ids_item : handling_ids)
                {
                    retvaltmplist+= QString("%1 ").arg(handling_ids_item);
                }
                retvaltmplist += "agents ids:";
                for(auto retvaltmpitem : handleagentidsval)
                {
                    retvaltmplist+= QString("%1 ").arg(retvaltmpitem);
                }
                std::stringstream ss;
                ss<<agent->instagent_id()<<" varname "<<varname.toStdString() <<" --------------- get set varvalue "<<retvaltmplist.toStdString();
                std::cout<<"target handle ids "<<ss.str()<<std::endl;
            }
        }
    }



    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
