#include "RouteGraph.h"
#include "scriptfunx_commstack_send.h"
#include "ScriptDefines.h"
#include "AgentContacts.h"
#include "GaeaComm.h"
#include "GaeaCommGlobals.h"
#include "InstagentWaypointPack.h"
#include "InstagentCommon.h"
#include "InstagentVariable.h"
#include "InstagentVariablePool.h"
#include "InstagentVariables.h"
#include "CommStackGlobals.h"

#include "loghelper.h"

#include "CommClusterCommon.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_commstack_send::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 6) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentTgtIdStr   = sfx_extract_qstring(0);
    const auto commStackUsage  = sfx_extract_qstring(1);
    const auto engineKeyedName = sfx_extract_qstring(2);
    const auto frameHexTxt     = sfx_extract_qstring(3);
    generic_type& errgt        = parameters[4];
    const auto dbgcode         = sfx_extract_integer(5);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_commstack_send" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errgt.data, &td, sizeof(td));
        return 0;
    }

    const auto agentSndId = QString::number(agent->agentId());
    auto& comm = gaeacomm::GaeaComm::getInstance();

    // 通过协议栈通信时，不用判定链接关系，因为链接关系可以通过协议栈的网络层统一判断
//    auto connected = comm.isCommRoutingViable(agentSndId,
//                                              agentTgtIdStr);
//    if (!connected) {
//        double td = 4;
//        memcpy(errgt.data, &td, sizeof(td));
//        return 0;
//    }



//    cmmstk::tagTest TT{22,333,111,12345678,66.6};

//    QByteArray by((char*)(&TT), sizeof(cmmstk::tagTest));

//    QByteArray hex = by.toHex();

//    QString frameHexTxttmp = hex;

    // use comm stack to send frame

    if(commStackUsage == "Iff_request" && engineKeyedName =="IFF_REQUEST")
    {
        bool bSendIff = true;
//        std::optional<std::string> iffcode = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_iffcode(agentSndId.toULongLong());
//        if(iffcode.has_value())
//        {
//            std::optional<gaeacomm::iffcodeinfo> iffcodeinfo = gaeacomm::GaeaComm::getInstance().conn_channel().get_iffcodeinfo(iffcode.value());
//            if(iffcodeinfo.has_value())
//            {
//                std::optional<gaeacomm::E_THREAT_STATUS> threatstatus = gaeacomm::GaeaComm::getInstance().conn_channel().getTargetHandingThreadStatus(agentTgtIdStr.toULongLong(), iffcodeinfo.value().fusion_id);
//                if(threatstatus == gaeacomm::E_THREAT_STATUS_NOTHREAT)
//                {
//                    bSendIff = false;
//                }
//            }
//        }
        if(bSendIff)
        {
            QString frameHexTxt_tmp = agent->iffcode();
            comm.commStackSend(agentSndId, agentTgtIdStr, commStackUsage, engineKeyedName, frameHexTxt_tmp);
        }

//        std::stringstream ss;
//        ss<<" ----commstatcksend iff-----   send "<<agentSndId.toStdString()<<" recv "<<agentTgtIdStr.toStdString()<<" iffcode  "<<frameHexTxt_tmp.toStdString()<<"\n";
//        std::cout<<ss.str();
    }
    else
    {

#if 0
    UINT64 aid = agentSndId.toULongLong();
    UINT64 bid = agentTgtIdStr.toULongLong();
    auto _edgeinfo = iagnt::RouteGraph::getInstance().get_edge_info(aid, bid);
    if(!_edgeinfo._edges.empty())
    {
        float snr = _edgeinfo._snr;
        float sinr = _edgeinfo._sinr;

        std::stringstream ss;
        ss<<" ----commstatcksend-----  bid "<<agentTgtIdStr.toStdString()<<" path bid "<<bid<<" aid "<<agentSndId.toStdString()<<" path aid "<<aid<<" snr "<<snr<<" sinr "<<sinr<<"\n";
        TRACE_LOG_PRINT_EX2(ss)
        ///////////////////////////////////////////////////////////////////////////////////////////////

        comm.commStackSendSnr(agentSndId, agentTgtIdStr, commStackUsage, engineKeyedName, frameHexTxt, snr, sinr);
    }
#else

        std::vector<QPair<UINT64, UINT64> > pairnodes;
        pairnodes.push_back(qMakePair(agentSndId.toULongLong(),agentTgtIdStr.toULongLong()));

        std::vector<CXXGraph::DijkstraResult> rets = iagnt::RouteGraph::getInstance().generate_graph_paths(pairnodes);

        if(!rets.size())
        {
            double td = 1;
            memcpy(errgt.data, &td, sizeof(td));
            return 1;
        }
#if 0
    for(auto item : rets)
    {
        for(int index = 0;index < item.path.size()-1;index++)
        {
            UINT64 aid = QString::fromStdString(item.path.at(index)).toULongLong();
            UINT64 bid = QString::fromStdString(item.path.at(index + 1)).toULongLong();
            auto _edgeinfo = iagnt::RouteGraph::getInstance().get_edge_info(aid, bid);
            if(!_edgeinfo._edges.empty())
            {
                float snr = _edgeinfo._snr;
                float sinr = _edgeinfo._sinr;

                std::stringstream ss;
                ss<<" ----commstatcksend-----  bid "<<agentTgtIdStr.toStdString()<<" path bid "<<bid<<" aid "<<agentSndId.toStdString()<<" path aid "<<aid<<" snr "<<snr<<" sinr "<<sinr<<"\n";
                TRACE_LOG_PRINT_EX2(ss)
                ///////////////////////////////////////////////////////////////////////////////////////////////

                comm.commStackSendSnr(agentSndId, agentTgtIdStr, commStackUsage, engineKeyedName, frameHexTxt, snr, sinr);
            }
        }
    }
#else
#if 1
        std::vector<double> snrs;
        std::vector<double> sinrs;
        for(auto item : rets)
        {
            for(int index = 0;index < item.path.size()-1;index++)
            {
                UINT64 aid = QString::fromStdString(item.path.at(index)).toULongLong();
                UINT64 bid = QString::fromStdString(item.path.at(index + 1)).toULongLong();
                auto _edgeinfo = iagnt::RouteGraph::getInstance().get_edge_info(aid, bid);
                if(!_edgeinfo._edges.empty())
                {
                    float snr = _edgeinfo._snr;
                    float sinr = _edgeinfo._sinr;
                    snrs.push_back(snr);
                    sinrs.push_back(sinr);
                }
            }
        }

        float snr = cmmstk::CommClusterCommon::sum_snrs(snrs);
        float sinr = cmmstk::CommClusterCommon::sum_snrs(sinrs);
        if(!snrs.empty() && sinrs.size() == snrs.size())
#else
        float snr = 20.81;
        float sinr = 26.35;
#endif
        {
            comm.commStackSendSnr(agentSndId, agentTgtIdStr, commStackUsage, engineKeyedName, frameHexTxt, snr, sinr);
        }
#endif
#endif
    }
    double td = 0;
    memcpy(errgt.data, &td, sizeof(td));

    return 0;

}
