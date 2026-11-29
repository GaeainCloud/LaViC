#pragma execution_character_set("utf-8")
#include "comm_cluster_service_manager.h"
#include "CommClusterFactory.h"


#include <QTimer>

#include "loghelper.h"

#include "AosKernelCommon.h"
#include "GengineCommon.h"
#include "src/OriginalDateTime.h"
#include "src/OriginalThread.h"

#include "easy/profiler.h"
#include "settingsconfig.h"
#include "runningmodeconfig.h"
#include "SimParamEventDriver.h"
#include "./proto/protoc/CommStackFrameElement.pb.h"
#include "./proto/protoc/ProcessTransInfo.pb.h"
//#define USING_COMMSTACK_FRAME_BUFFER

#define USING_THREAD_DEAL

#define PROCESS_QUEUE_TIME_OUT (16)

namespace commclusterservice {

CommClusterServiceManager::CommClusterServiceManager(QObject *parent)
    :QObject(parent)
    ,m_frame_thead_processor(nullptr)
    ,m_pStepEventDriver(nullptr)
#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    ,m_commstack_frame_callback(nullptr)
#else
    ,m_ecal_frame_processor(nullptr)
#endif
{
    m_commclusterservice_id = gng::GengineCommon::generate_random_positive_uint64();

    m_publish_channel_commclusterservice_sets_changed = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_COMMCLUSTERSERVICE_SETS_CHANGED_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    m_subscribe_process_status = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

    m_subscribe_channel_agent_update_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::ProcessTransInfo::msg_Agent_Changed_array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTORHUB_AGENT_CHANGED_STR).c_str());

    if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        m_publish_channel_agent_update_cluster_recv = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(std::string(ECAL_CHANNEL_GAEACTORHUB_AGENT_CHANGED_STR)+"_subscribe").c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

        m_agent_changed_sync_data_index = 0;
        publish_agent_update_index(m_agent_changed_sync_data_index);
    }

    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_process_status,std::bind(&CommClusterServiceManager::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));

    gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::ProcessTransInfo::msg_Agent_Changed_array>(m_subscribe_channel_agent_update_cluster,
                                                                                                                           std::bind(&CommClusterServiceManager::deal_agent_changed_data_callback,
                                                                                                                                     this,
                                                                                                                                     std::placeholders::_1,
                                                                                                                                     std::placeholders::_2));

    m_publish_channel_commclusterservice_to_comm_stack_recv = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel<::msg::CommStackFrameElement::msg_CommStackFrameElement_Array> (SettingsConfig::getInstance().getTopicChannelFormat(COMMCLUSTERSVICE_TO_GAEACTOR_HUB_TOPIC).c_str());
    m_subscribe_channel_commclusterservice_from_comm_stack_send = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::CommStackFrameElement::msg_CommStackFrameElement_Array>(SettingsConfig::getInstance().getTopicChannelFormat(GAEACTOR_HUB_TO_COMMCLUSTERSVICE_TOPIC).c_str());

    std::stringstream ss;
    ss<<"publish commclusterservice_sets_changed \n";
    ss<<"subscribe gaeactorhub_agent_changed \n";
    ss<<"subscribe gaector_process_status_changed \n";

    TRACE_LOG_PRINT_EX2(ss);

    gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::CommStackFrameElement::msg_CommStackFrameElement_Array>(m_subscribe_channel_commclusterservice_from_comm_stack_send,std::bind(&CommClusterServiceManager::deal_receive_protobuf_data_callback,this,std::placeholders::_1,std::placeholders::_2));
#endif
    UINT32 usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().commcluster_frame_threads : 1;
    std::cout<<" commcluster_frame_threads "<< usingThreads <<"\n";
    m_frame_thead_processor = new threadpoolutils::ThreadPoolProcessor<tagCommFrameItem>(" frame_thead_processor ",usingThreads);
    m_frame_thead_processor->set_deal_event_func_callback(std::bind(&CommClusterServiceManager::deal_frame_event_callback, this,std::placeholders::_1));
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().commcluster_ecal_sync_frame_threads : 1;
    std::cout<<" commcluster_ecal_sync_frame_threads "<< usingThreads <<"\n";
    m_ecal_frame_processor = new threadpoolutils::ThreadPoolProcessor<tagEventEcalFrameItem>(" ecal_frame_processor ",usingThreads);
    m_ecal_frame_processor->set_deal_event_func_callback(std::bind(&CommClusterServiceManager::deal_ecal_frame_event_callback, this,std::placeholders::_1));
#endif
}

void CommClusterServiceManager::deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata)
{
    ::msg::ProcessTransInfo::msg_Agent_Changed_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_Agent_Changed_array *>(pdata);
    if(pmsg)
    {
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
        if(m_agent_changed_sync_data_index != pmsg->publish_info().sync_pack_index())
#endif
        {
            m_agent_changed_sync_data_index = pmsg->publish_info().sync_pack_index();

#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
            if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
            {                
                publish_agent_update_index(m_agent_changed_sync_data_index);
            }
#endif

            for(int i = 0; i < pmsg->array_elements_size(); i++)
            {
                QString val = QString::fromStdString(pmsg->array_elements(i));
                QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);
                auto infotype = jsonobj.value("infotype").toString();
                auto status = jsonobj.value("status").toString();
//                std::cout<<"deal gaeactorhub_agent_changed"<< std::endl;
                if(infotype == "agent_update" && (status == "running"))
                {
                    update_comm_plugins(jsonobj);
                }
            }
        }
    }
}

void CommClusterServiceManager::deal_receive_protobuf_data_callback(const COMM_CHANNEL_INFO &channelinfo, const ::msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pdata)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    ::msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pmsg_CommStackFrameElement_Array = const_cast<msg::CommStackFrameElement::msg_CommStackFrameElement_Array *>(pdata);
    if(pmsg_CommStackFrameElement_Array)
    {
        for(int j = 0; j < pmsg_CommStackFrameElement_Array->commstackframeelements_size(); j++)
        {
            ::msg::CommStackFrameElement::msg_CommStackFrameElement *pmsg_CommStackFrameElement = pmsg_CommStackFrameElement_Array->mutable_commstackframeelements(j);

            if(pmsg_CommStackFrameElement)
            {
                ////////////////////////////////////////////////////////////////////////////////////////////////////
                //test code
                //        std::cout<<"recv comm stack send"<<pmsg_CommStackFrameElement->fromagentid() <<" "<< pmsg_CommStackFrameElement->fromusage()<<" "<<pmsg_CommStackFrameElement->engine_keyed_name()<<"\n";

                //        for(int i = 0; i < pmsg_CommStackFrameElement->toagentid_tousages_size(); i++)
                //        {
                //            std::cout<<pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->toagentid() <<" "<< pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->tousages()<<std::endl;
                //        }
                //gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_commclusterservice_to_comm_stack_recv, *pmsg_CommStackFrameElement);
                ////////////////////////////////////////////////////////////////////////////////////////////////////
                //to do 20240415 ???

                for(int i = 0; i < pmsg_CommStackFrameElement->toagentid_tousages_size(); i++)
                {
                    cmmstk::CommStackFrameElement frameitem;
                    frameitem.engine_keyed_name = QString::fromStdString(pmsg_CommStackFrameElement->engine_keyed_name());
                    frameitem.frameHexTxt = QString::fromStdString(pmsg_CommStackFrameElement->framehextxt());
                    frameitem.fromAgentId = pmsg_CommStackFrameElement->fromagentid();
                    frameitem.fromUsage= QString::fromStdString(pmsg_CommStackFrameElement->fromusage());
                    frameitem.m_frame_timestamp = pmsg_CommStackFrameElement->frame_timestamp();
                    frameitem.m_frame_index = pmsg_CommStackFrameElement->frame_pack_index();

                    frameitem.snr = pmsg_CommStackFrameElement->snr();
                    frameitem.sinr = pmsg_CommStackFrameElement->sinr();

                    frameitem.ref_bits.resize(pmsg_CommStackFrameElement->ref_bits_size());
                    for (int i = 0; i < pmsg_CommStackFrameElement->ref_bits_size(); i++)
                    {
                        frameitem.ref_bits[i] = pmsg_CommStackFrameElement->ref_bits().Get(i);
                    }

                    frameitem.ref_symbols.resize(pmsg_CommStackFrameElement->ref_symbols_size());
                    for (int i = 0; i < pmsg_CommStackFrameElement->ref_symbols_size(); i++)
                    {
                        frameitem.ref_symbols[i] = pmsg_CommStackFrameElement->ref_symbols().Get(i);
                    }

                    frameitem.ber = pmsg_CommStackFrameElement->ber();
                    frameitem.fer = pmsg_CommStackFrameElement->fer();

                    ////////////////////////////////////////////////////////////////////////////////////////////////////
                    //            QByteArray ba;
                    //            ba.resize(pmsg_CommStackFrameElement->ref_bits_size() / 8);
                    //            for (int i = 0; i < ba.size(); i++)
                    //            {
                    //                ba[i] = 0;
                    //                for (int j = 0; j < 8; j++)
                    //                {
                    //                    ba[i] = ba[i] | (pmsg_CommStackFrameElement->ref_bits().Get(i * 8 + j) << j);
                    //                }
                    //            }
                    //            std::cout<<"recv hex "<<QString(ba.toHex()).toStdString()<<"\n";
                    ////////////////////////////////////////////////////////////////////////////////////////////////////

                    uint64_t toagentid = pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->toagentid();

                    QString tousages =  QString::fromStdString(pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->tousages());

                    cmmstk::CommStackFrameElement::TargetAgentIdUsage targetinfo{toagentid, tousages};
                    frameitem.toAgentId_toUsages.append(targetinfo);

#ifdef USING_THREAD_DEAL
#ifdef USING_COMMSTACK_FRAME_BUFFER
                    COMM_STACK_FRAME_KEY _COMMSTACKFRAME_KEY{frameitem.fromAgentId ,std::move(toagentid), std::move(tousages), frameitem.engine_keyed_name};

                    tbb::concurrent_hash_map<COMM_STACK_FRAME_KEY, std::tuple<cmmstk::CommStackFrameElement, bool>>::accessor _commstackframes_accesscor;
                    if(m_commstackframes.find(_commstackframes_accesscor, _COMMSTACKFRAME_KEY))
                    {
                        std::tuple<cmmstk::CommStackFrameElement, bool> &val = _commstackframes_accesscor->second;
                        std::get<0>(val) = std::move(frameitem);
                        std::get<1>(val) = true;
                    }
                    else
                    {
                        m_commstackframes.insert(_commstackframes_accesscor, std::move(_COMMSTACKFRAME_KEY));
                        _commstackframes_accesscor->second = std::make_tuple(std::move(frameitem), true);
                    }
#else

                    tagCommFrameItem _tagCommFrameItem{E_EVENT_PROCESS_TYPE_COMM_STACK_RECV,
                                                       std::move(toagentid),
                                                       std::move(tousages),
                                                       std::move(frameitem)};
                    m_frame_thead_processor->appendEvent(std::move(_tagCommFrameItem));

#endif
#else
                    deal_frame_event_recv(toagentid, tousages, frameitem);
#endif
                }
            }
        }
    }
}

void CommClusterServiceManager::deal_comm_stack_frame_to_send_callback(const cmmstk::CommStackFrameElement &frameElement)
{
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    tagCommFrameItem _tagCommFrameItem{E_EVENT_PROCESS_TYPE_COMM_STACK_SEND,
                                       0,
                                       "",
                                       frameElement};
    m_frame_thead_processor->appendEvent(std::move(_tagCommFrameItem));
#else
    deal_frame_event_send(frameElement);
#endif
}

void CommClusterServiceManager::deal_comm_stack_frame_to_route_callback(const cmmstk::CommStackFrameElement &frameElement)
{
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    tagCommFrameItem _tagCommFrameItem{E_EVENT_PROCESS_TYPE_COMM_STACK_ROUTE,
                                   0,
                                   "",
                                   frameElement};
    m_frame_thead_processor->appendEvent(std::move(_tagCommFrameItem));
#else
    deal_frame_event_route(frameElement);
#endif
}

void CommClusterServiceManager::eventdriver_callback(eventparam::event_param_base *pParam, const UINT64 &event_id, const E_EVENT_TYPE_ID &eventtype)
{
    eventutils::sync_simparam_event_driver_speed(m_pStepEventDriver);
    switch (eventtype) {
    case E_EVENT_TYPE_ID_PROCESS_TRIGGER_APP_2_DATALINK_FRAME_QUEUE:
    {
#ifdef USING_CONCURRENT_HASH_MAP
        tagCommFrameItem _tagCommFrameItem{E_EVENT_PROCESS_TYPE_PROCESS_APP_2_DATALINK_FRAME_QUEUE};
        m_frame_thead_processor->appendEvent(std::move(_tagCommFrameItem));
#else
#if 1
        QReadLocker locker(&m_commplugins_mutex);
        auto itor = m_commplugins.cbegin();
        while(itor != m_commplugins.cend())
        {
            const auto& agentid = itor->first;
            const std::unordered_map<QString, tagCommStackInfo>& usage_stacks = itor->second;
            auto usage_stacks_itor = usage_stacks.begin();
            while(usage_stacks_itor != usage_stacks.end())
            {
                const auto & usage = usage_stacks_itor->first;
                tagCommFrameItem _tagCommFrameItem{E_EVENT_PROCESS_TYPE_PROCESS_APP_2_DATALINK_FRAME_QUEUE, agentid, usage};
                m_frame_thead_processor->appendEvent(std::move(_tagCommFrameItem));
                usage_stacks_itor++;
            }
            itor++;
        }
#else
        tagCommFrameItem _tagCommFrameItem{E_EVENT_PROCESS_TYPE_PROCESS_APP_2_DATALINK_FRAME_QUEUE};
        m_frame_thead_processor->appendEvent(std::move(_tagCommFrameItem));
#endif
#endif
    }
    break;
    case E_EVENT_TYPE_ID_PROCESS_TRIGGER_DATALINK_2_APP_FRAME_QUEUE:
    {

#ifdef USING_CONCURRENT_HASH_MAP
        tagCommFrameItem _tagCommFrameItem{E_EVENT_PROCESS_TYPE_PROCESS_DATALINK_2_APP_FRAME_QUEUE};
        m_frame_thead_processor->appendEvent(std::move(_tagCommFrameItem));
#else
#if 1
        QReadLocker locker(&m_commplugins_mutex);
        auto itor = m_commplugins.cbegin();
        while(itor != m_commplugins.cend())
        {
            const auto& agentid = itor->first;
            const std::unordered_map<QString, tagCommStackInfo>& usage_stacks = itor->second;
            auto usage_stacks_itor = usage_stacks.begin();
            while(usage_stacks_itor != usage_stacks.end())
            {
                const auto & usage = usage_stacks_itor->first;
                tagCommFrameItem _tagCommFrameItem{E_EVENT_PROCESS_TYPE_PROCESS_DATALINK_2_APP_FRAME_QUEUE, agentid, usage};
                m_frame_thead_processor->appendEvent(std::move(_tagCommFrameItem));
                usage_stacks_itor++;
            }
            itor++;
        }
#else
        tagCommFrameItem _tagCommFrameItem{E_EVENT_PROCESS_TYPE_PROCESS_DATALINK_2_APP_FRAME_QUEUE};
        m_frame_thead_processor->appendEvent(std::move(_tagCommFrameItem));
#endif
#endif
    }
    break;
    case E_EVENT_TYPE_ID_OODA_UPDATE:
    {
        tagCommFrameItem _tagCommFrameItem{E_EVENT_PROCESS_TYPE_OODA_UPDATE, 0, 0};
        m_frame_thead_processor->appendEvent(std::move(_tagCommFrameItem));
    }
    break;
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    case E_EVENT_TYPE_ID_ECAL_PUBLISH_COMMSTACKFRAME:
    {
        tagEventEcalFrameItem _tagEventEcalFrameItem{E_EVENT_PROCESS_TYPE_ECAL_COMMSTACK_FRAME};
        m_ecal_frame_processor->appendEvent(std::move(_tagEventEcalFrameItem));
    }
    break;
#endif

#ifdef USING_COMMSTACK_FRAME_BUFFER
    case E_EVENT_TYPE_ID_PROCESS_TRIGGER_DEAL_RECV_FRAME:
    {
#if 1
        tagCommFrameItem _tagCommFrameItem{E_EVENT_PROCESS_TYPE_COMM_STACK_RECV,0,0};
        m_frame_thead_processor->appendEvent(std::move(_tagCommFrameItem));
#else


        std::vector<COMMSTACKFRAME_KEY> keys;
        keys.reserve(m_commstackframes.size());
        tbb::concurrent_hash_map<COMMSTACKFRAME_KEY, std::tuple<cmmstk::CommStackFrameElement, bool>>::const_iterator _exist_events_map_itor = m_commstackframes.begin();
        while (_exist_events_map_itor != m_commstackframes.end())
        {
            keys.push_back(_exist_events_map_itor->first);
            _exist_events_map_itor++;
        }
#if 0
        for(int i = 0; i < keys.size(); i++)
        {
            const auto& key = keys[i];
            tbb::concurrent_hash_map<COMMSTACKFRAME_KEY, std::tuple<cmmstk::CommStackFrameElement, bool>>::accessor _commstackframes_accessor;
            if(m_commstackframes.find(_commstackframes_accessor, key))
            {
                const COMMSTACKFRAME_KEY & _COMMSTACKFRAME_KEY = _commstackframes_accessor->first;
                const uint64_t &toagentid = _COMMSTACKFRAME_KEY.toagentid;
                const QString &tousages = _COMMSTACKFRAME_KEY.usage;
                std::tuple<cmmstk::CommStackFrameElement, bool>& frameElement = _commstackframes_accessor->second;

                if(std::get<1>(frameElement))
                {
                    std::get<1>(frameElement) = false;
                    tagCommFrameItem _tagCommFrameItem{E_EVENT_PROCESS_TYPE_COMM_STACK_RECV,
                                                   std::move(toagentid),
                                                   std::move(tousages),
                                                   std::move(std::get<0>(frameElement))};
                    m_frame_thead_processor->appendEvent(std::move(_tagCommFrameItem));
                }
            }
        }
#else
        tbb::parallel_for(tbb::blocked_range<size_t>(0, keys.size()),
                          [&](const tbb::blocked_range<size_t>& r) {
                              for (size_t i = r.begin(); i != r.end(); ++i)
                              {
                                  const auto& key = keys[i];
                                  tbb::concurrent_hash_map<COMMSTACKFRAME_KEY, std::tuple<cmmstk::CommStackFrameElement, bool>>::accessor _commstackframes_accessor;
                                  if(m_commstackframes.find(_commstackframes_accessor, key))
                                  {
                                      const COMMSTACKFRAME_KEY & _COMMSTACKFRAME_KEY = _commstackframes_accessor->first;
                                      const uint64_t &toagentid = _COMMSTACKFRAME_KEY.toagentid;
                                      const QString &tousages = _COMMSTACKFRAME_KEY.usage;
                                      std::tuple<cmmstk::CommStackFrameElement, bool>& frameElement = _commstackframes_accessor->second;

                                      if(std::get<1>(frameElement))
                                      {
                                          std::get<1>(frameElement) = false;
                                          tagCommFrameItem _tagCommFrameItem{E_EVENT_PROCESS_TYPE_COMM_STACK_RECV,
                                                                             std::move(toagentid),
                                                                             std::move(tousages),
                                                                             std::move(std::get<0>(frameElement))};
                                          m_frame_thead_processor->appendEvent(std::move(_tagCommFrameItem));
                                      }
                                  }
                              }
                          });
#endif
#endif
    }
    break;
#endif
    default:break;
    }
}

void CommClusterServiceManager::deal_frame_event_callback(const tagCommFrameItem &eventdata)
{

    EASY_FUNCTION(profiler::colors::BlueGrey)
    switch (eventdata.m_process_type) {
    case E_EVENT_PROCESS_TYPE_COMM_STACK_RECV:
    {
#ifdef USING_COMMSTACK_FRAME_BUFFER

        std::vector<COMM_STACK_FRAME_KEY> keys;
        keys.reserve(m_commstackframes.size());
        tbb::concurrent_hash_map<COMM_STACK_FRAME_KEY, std::tuple<cmmstk::CommStackFrameElement, bool>>::const_iterator _exist_events_map_itor = m_commstackframes.begin();
        while (_exist_events_map_itor != m_commstackframes.end())
        {
            keys.push_back(_exist_events_map_itor->first);
            _exist_events_map_itor++;
        }

#if 0
        for(int i = 0; i < keys.size(); i++)
        {
            const auto& key = keys[i];
            tbb::concurrent_hash_map<COMMSTACKFRAME_KEY, std::tuple<cmmstk::CommStackFrameElement, bool>>::accessor _commstackframes_accessor;
            if(m_commstackframes.find(_commstackframes_accessor, key))
            {
                const COMMSTACKFRAME_KEY & _COMMSTACKFRAME_KEY = _commstackframes_accessor->first;
                const uint64_t &toagentid = _COMMSTACKFRAME_KEY.toagentid;
                const QString &tousages = _COMMSTACKFRAME_KEY.usage;
                std::tuple<cmmstk::CommStackFrameElement, bool>& frameElement = _commstackframes_accessor->second;

                if(std::get<1>(frameElement))
                {
                                          std::get<1>(frameElement) = false;
                                          deal_frame_event_recv(toagentid, tousages, std::get<0>(frameElement));

                }
            }
        }
#else
        tbb::parallel_for(tbb::blocked_range<size_t>(0, keys.size()),
                          [&](const tbb::blocked_range<size_t>& r) {
                              for (size_t i = r.begin(); i != r.end(); ++i)
                              {
                                  const auto& key = keys[i];
                                  tbb::concurrent_hash_map<COMM_STACK_FRAME_KEY, std::tuple<cmmstk::CommStackFrameElement, bool>>::accessor _commstackframes_accessor;
                                  if(m_commstackframes.find(_commstackframes_accessor, key))
                                  {
                                      const COMM_STACK_FRAME_KEY & _COMMSTACKFRAME_KEY = _commstackframes_accessor->first;
                                      const uint64_t &toagentid = _COMMSTACKFRAME_KEY.agentIdRcv;
                                      const QString &tousages = _COMMSTACKFRAME_KEY.cmmstkUsage;
                                      std::tuple<cmmstk::CommStackFrameElement, bool>& frameElement = _commstackframes_accessor->second;

                                      if(std::get<1>(frameElement))
                                      {
                                          std::get<1>(frameElement) = false;
                                          deal_frame_event_recv(toagentid, tousages, std::get<0>(frameElement));
                                      }
                                  }
                              }
                          });
#endif
#else
//        std::cout<<" E_EVENT_PROCESS_TYPE_COMM_STACK_RECV cost ------------- "<< eventdata.frameitem.m_frame_index <<" ---------------"<<(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - eventdata.frameitem.m_frame_timestamp)<<" ms\n";
        deal_frame_event_recv(eventdata.toagentid, eventdata.tousages, eventdata.frameitem);
#endif
    }break;
    case E_EVENT_PROCESS_TYPE_COMM_STACK_SEND:
    {
//        std::cout<<" E_EVENT_PROCESS_TYPE_COMM_STACK_SEND cost ------------- "<< eventdata.frameitem.m_frame_index <<" ---------------"<<(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - eventdata.frameitem.m_frame_timestamp)<<" ms\n";
        deal_frame_event_send(eventdata.frameitem);
    }break;
    case E_EVENT_PROCESS_TYPE_COMM_STACK_ROUTE:
    {
//        std::cout<<" E_EVENT_PROCESS_TYPE_COMM_STACK_ROUTE cost ------------- "<< eventdata.frameitem.m_frame_index <<" ---------------"<<(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - eventdata.frameitem.m_frame_timestamp)<<" ms\n";
        deal_frame_event_route(eventdata.frameitem);
    }break;
    case E_EVENT_PROCESS_TYPE_PROCESS_APP_2_DATALINK_FRAME_QUEUE:
    {
#ifndef USING_CONCURRENT_HASH_MAP
#if 1
        QReadLocker locker(&m_commplugins_mutex);
        ////////////////////////////////////////////////////////////////////////////
        //    std::cout<<" ++++++++++++++++++++++++++++++++++++++++++++route agent commstack process_app2datalink_frame_queue \n";
        auto itor = m_commplugins.find(eventdata.toagentid);
        if(itor != m_commplugins.end())
        {
            std::unordered_map<QString, tagCommStackInfo> & usagestacks = itor->second;
            auto usagestacks_itor = usagestacks.find(eventdata.tousages);
            if(usagestacks_itor != usagestacks.end())
            {
                if(usagestacks_itor->second.commstack)
                {
                    usagestacks_itor->second.commstack->process_app2datalink_frame_queue();
                }
            }
        }
#else
        QReadLocker locker(&m_commplugins_mutex);
        auto itor = m_commplugins.cbegin();
        while(itor != m_commplugins.cend())
        {
            const std::unordered_map<QString, tagCommStackInfo>& usage_stacks = itor->second;
            auto usage_stacks_itor = usage_stacks.begin();
            while(usage_stacks_itor != usage_stacks.end())
            {
                if(usagestacks_itor->second.commstack)
                {
                    usagestacks_itor->second.commstack->process_app2datalink_frame_queue();
                }
                usage_stacks_itor++;
            }
            itor++;
        }
#endif
#else

        std::vector<UINT64> _commplugins_keys;
        _commplugins_keys.reserve(m_commplugins.size());
        COMMPLUGINS_HASHMAP::const_iterator _commplugins_itor = m_commplugins.begin();
        while (_commplugins_itor != m_commplugins.end())
        {
            _commplugins_keys.push_back(_commplugins_itor->first);
            _commplugins_itor++;
        }

#if 0
        for(auto i = 0; i < _commplugins_keys.size(); i++)
        {
            const UINT64& _commplugins_key = _commplugins_keys[i];
            COMMPLUGINS_HASHMAP::accessor _commplugins_accrssor;
            if(m_commplugins.find(_commplugins_accrssor, _commplugins_key))
            {
                COMMSTACKINFO_HASHMAP& usage_stacks = _commplugins_accrssor->second;

                std::vector<QString> keys;
                keys.reserve(usage_stacks.size());
                COMMSTACKINFO_HASHMAP::const_iterator _exist_events_map_itor = usage_stacks.begin();
                while (_exist_events_map_itor != usage_stacks.end())
                {
                    keys.push_back(_exist_events_map_itor->first);
                    _exist_events_map_itor++;
                }

                for(auto j = 0; j < keys.size(); j++)
                {
                    const QString& usage_key = keys[j];
                    COMMSTACKINFO_HASHMAP::const_accessor usagestacks_accessor;
                    if(usage_stacks.find(usagestacks_accessor, usage_key))
                    {
                        const tagCommStackInfo& commstackinfo = usagestacks_accessor->second;

                        if(commstackinfo.commstack)
                        {
                            commstackinfo.commstack->process_app2datalink_frame_queue();
                        }
                    }
                }
            }
        }
#else
        tbb::parallel_for(tbb::blocked_range<size_t>(0, _commplugins_keys.size()),
                          [&](const tbb::blocked_range<size_t>& _commplugins_keys_r) {
                              for (size_t i = _commplugins_keys_r.begin(); i != _commplugins_keys_r.end(); ++i)
                              {
                                  const UINT64& _commplugins_key = _commplugins_keys[i];
                                  COMMPLUGINS_HASHMAP::accessor _commplugins_accrssor;
                                  if(m_commplugins.find(_commplugins_accrssor, _commplugins_key))
                                  {
                                      COMMSTACKINFO_HASHMAP& usage_stacks = _commplugins_accrssor->second;

                                      std::vector<QString> keys;
                                      keys.reserve(usage_stacks.size());
                                      COMMSTACKINFO_HASHMAP::const_iterator _exist_events_map_itor = usage_stacks.begin();
                                      while (_exist_events_map_itor != usage_stacks.end())
                                      {
                                          keys.push_back(_exist_events_map_itor->first);
                                          _exist_events_map_itor++;
                                      }

                                      tbb::parallel_for(tbb::blocked_range<size_t>(0, keys.size()),
                                                        [&](const tbb::blocked_range<size_t>& r) {
                                                            for (size_t j = r.begin(); j != r.end(); ++j)
                                                            {
                                                                const QString& usage_key = keys[j];
                                                                COMMSTACKINFO_HASHMAP::const_accessor usagestacks_accessor;
                                                                if(usage_stacks.find(usagestacks_accessor, usage_key))
                                                                {
                                                                    const tagCommStackInfo& commstackinfo = usagestacks_accessor->second;

                                                                    if(commstackinfo.commstack)
                                                                    {
                                                                        commstackinfo.commstack->process_app2datalink_frame_queue();
                                                                    }
                                                                }
                                                            }
                                                        });
                                  }
                              }
                          });
#endif

#endif
    }
    break;
    case E_EVENT_PROCESS_TYPE_PROCESS_DATALINK_2_APP_FRAME_QUEUE:
    {
#ifndef USING_CONCURRENT_HASH_MAP
#if 1
        QReadLocker locker(&m_commplugins_mutex);
        auto itor = m_commplugins.find(eventdata.toagentid);
        if(itor != m_commplugins.end())
        {
            std::unordered_map<QString, tagCommStackInfo> & usagestacks = itor->second;
            auto usagestacks_itor = usagestacks.find(eventdata.tousages);
            if(usagestacks_itor != usagestacks.end())
            {
                if(usagestacks_itor->second.commstack)
                {
                    usagestacks_itor->second.commstack->process_datalink2app_frame_queue();
                }
            }
        }
#else
        QReadLocker locker(&m_commplugins_mutex);
        auto itor = m_commplugins.cbegin();
        while(itor != m_commplugins.cend())
        {
            const std::unordered_map<QString, tagCommStackInfo>& usage_stacks = itor->second;
            auto usage_stacks_itor = usage_stacks.begin();
            while(usage_stacks_itor != usage_stacks.end())
            {
                if(usagestacks_itor->second.commstack)
                {
                    usagestacks_itor->second.commstack->process_datalink2app_frame_queue();
                }
                usage_stacks_itor++;
            }
            itor++;
        }
#endif
#else

        std::vector<UINT64> _commplugins_keys;
        _commplugins_keys.reserve(m_commplugins.size());
        COMMPLUGINS_HASHMAP::const_iterator _commplugins_itor = m_commplugins.begin();
        while (_commplugins_itor != m_commplugins.end())
        {
            _commplugins_keys.push_back(_commplugins_itor->first);
            _commplugins_itor++;
        }

#if 0
        for(auto i = 0; i < _commplugins_keys.size(); i++)
        {
            const UINT64& _commplugins_key = _commplugins_keys[i];
            COMMPLUGINS_HASHMAP::accessor _commplugins_accrssor;
            if(m_commplugins.find(_commplugins_accrssor, _commplugins_key))
            {
                COMMSTACKINFO_HASHMAP& usage_stacks = _commplugins_accrssor->second;

                std::vector<QString> keys;
                keys.reserve(usage_stacks.size());
                COMMSTACKINFO_HASHMAP::const_iterator _exist_events_map_itor = usage_stacks.begin();
                while (_exist_events_map_itor != usage_stacks.end())
                {
                    keys.push_back(_exist_events_map_itor->first);
                    _exist_events_map_itor++;
                }

                for(auto j = 0; j < keys.size(); j++)
                {
                    const QString& usage_key = keys[j];
                    COMMSTACKINFO_HASHMAP::const_accessor usagestacks_accessor;
                    if(usage_stacks.find(usagestacks_accessor, usage_key))
                    {
                        const tagCommStackInfo& commstackinfo = usagestacks_accessor->second;

                        if(commstackinfo.commstack)
                        {
                            commstackinfo.commstack->process_datalink2app_frame_queue();
                        }
                    }
                }
            }
        }
#else
        tbb::parallel_for(tbb::blocked_range<size_t>(0, _commplugins_keys.size()),
                          [&](const tbb::blocked_range<size_t>& _commplugins_keys_r) {
                              for (size_t i = _commplugins_keys_r.begin(); i != _commplugins_keys_r.end(); ++i)
                              {
                                  const UINT64& _commplugins_key = _commplugins_keys[i];
                                  COMMPLUGINS_HASHMAP::accessor _commplugins_accrssor;
                                  if(m_commplugins.find(_commplugins_accrssor, _commplugins_key))
                                  {
                                      COMMSTACKINFO_HASHMAP& usage_stacks = _commplugins_accrssor->second;

                                      std::vector<QString> keys;
                                      keys.reserve(usage_stacks.size());
                                      COMMSTACKINFO_HASHMAP::const_iterator _exist_events_map_itor = usage_stacks.begin();
                                      while (_exist_events_map_itor != usage_stacks.end())
                                      {
                                          keys.push_back(_exist_events_map_itor->first);
                                          _exist_events_map_itor++;
                                      }

                                      tbb::parallel_for(tbb::blocked_range<size_t>(0, keys.size()),
                                                        [&](const tbb::blocked_range<size_t>& r) {
                                                            for (size_t j = r.begin(); j != r.end(); ++j)
                                                            {
                                                                const QString& usage_key = keys[j];
                                                                COMMSTACKINFO_HASHMAP::const_accessor usagestacks_accessor;
                                                                if(usage_stacks.find(usagestacks_accessor, usage_key))
                                                                {
                                                                    const tagCommStackInfo& commstackinfo = usagestacks_accessor->second;

                                                                    if(commstackinfo.commstack)
                                                                    {
                                                                        commstackinfo.commstack->process_datalink2app_frame_queue();
                                                                    }
                                                                }
                                                            }
                                                        });
                                  }
                              }
                          });
#endif

#endif
    }
    break;
    case E_EVENT_PROCESS_TYPE_OODA_UPDATE:
    {
        if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
        {
            gaeacomm::ConnectionRedis::getInstance().update_ooda_trigger();
        }
    }
    break;
    default:
        break;
    }
}

void CommClusterServiceManager::deal_ecal_frame_event_callback(const tagEventEcalFrameItem &eventdata)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    switch (eventdata.m_process_type)
    {
    case E_EVENT_PROCESS_TYPE_ECAL_COMMSTACK_FRAME:
    {
        publish_data();
    }break;
    default:break;
    }
}

void CommClusterServiceManager::deal_frame_event_recv(const uint64_t &toagentid,
                                                      const QString &tousages,
                                                      const cmmstk::CommStackFrameElement& frameElement)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
#ifdef USING_CONCURRENT_HASH_MAP
    cmmstk::CommStack* commstack = nullptr;

    {
        COMMPLUGINS_HASHMAP::const_accessor _commplugins_constaccrssor;
        if(m_commplugins.find(_commplugins_constaccrssor,toagentid))
        {
            COMMSTACKINFO_HASHMAP::accessor usagestacks_accessor;
            if(_commplugins_constaccrssor->second.find(usagestacks_accessor, tousages))
            {
                commstack = usagestacks_accessor->second.commstack;
            }
        }
    }
    if(commstack)
    {
        commstack->enqueue_app2datalink_from_agent(frameElement);

#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
        commstack->process_app2datalink_frame_queue();
#endif
    }

#else
    QReadLocker locker(&m_commplugins_mutex);
    if(m_commplugins.find(toagentid) != m_commplugins.end())
    {
        std::unordered_map<QString, tagCommStackInfo> & usagestacks = m_commplugins.at(toagentid);
        if(usagestacks.find(tousages) != usagestacks.end())
        {
            cmmstk::CommStack* &commstack = usagestacks.at(tousages).commstack;
            commstack->enqueue_app2datalink_from_agent(frameElement);
        }
    }
#endif
}

void CommClusterServiceManager::deal_frame_event_send(const cmmstk::CommStackFrameElement& frameElement)
{
    EASY_FUNCTION(profiler::colors::Pink)
    for(auto item : frameElement.toAgentId_toUsages)
    {
        ::msg::CommStackFrameElement::msg_CommStackFrameElement *pnewmsg = nullptr;
        try {
            pnewmsg = new ::msg::CommStackFrameElement::msg_CommStackFrameElement();
        } catch (...) {
            if(pnewmsg)
            {
                delete pnewmsg;
            }
            return;
        }
        if(nullptr == pnewmsg)
        {
            return;
        }
        pnewmsg->set_engine_keyed_name(frameElement.engine_keyed_name.toStdString());
        pnewmsg->set_framehextxt(frameElement.frameHexTxt.toStdString());
        pnewmsg->set_fromagentid(frameElement.fromAgentId);
        pnewmsg->set_fromusage(frameElement.fromUsage.toStdString());

        pnewmsg->set_snr(frameElement.snr);
        pnewmsg->set_sinr(frameElement.sinr);
        pnewmsg->set_ber(frameElement.ber);
        pnewmsg->set_fer(frameElement.fer);

        pnewmsg->set_frame_pack_index(frameElement.m_frame_index);
        pnewmsg->set_frame_timestamp(frameElement.m_frame_timestamp);

        for (int i = 0; i < frameElement.ref_bits.size(); i++)
        {
            pnewmsg->add_ref_bits(frameElement.ref_bits[i]);
        }

        for (int i = 0; i < frameElement.ref_symbols.size(); i++)
        {
            pnewmsg->add_ref_symbols(frameElement.ref_symbols[i]);
        }

        ::msg::CommStackFrameElement::msg_toAgentId_toUsages targetinfo;
        targetinfo.set_toagentid(item.toAgentId);
        targetinfo.set_tousages(item.toUsages.toStdString());
        std::list<::msg::CommStackFrameElement::msg_toAgentId_toUsages> toagentid_tousages;
        toagentid_tousages.push_back(targetinfo);
        for (const ::msg::CommStackFrameElement::msg_toAgentId_toUsages& custom_struct : toagentid_tousages)
        {
            *(pnewmsg->add_toagentid_tousages()) = custom_struct;
        }

#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
        if(m_commstack_frame_callback)
        {
            m_commstack_frame_callback(COMM_CHANNEL_INFO(), pnewmsg);
        }
        delete pnewmsg;
#else
        //      gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_commclusterservice_to_comm_stack_recv, *pnewmsg);
        // delete pnewmsg;

        {
            COMM_STACK_FRAME_KEY _COMM_STACK_FRAME_KEY{frameElement.fromAgentId, item.toAgentId, item.toUsages, frameElement.engine_keyed_name};
#ifdef USING_COMM_STACK_QUEUE
            m_msg_CommStackFrameElement_array.push_back(std::move(msg));
#else
            QWriteLocker locker(&m_msg_CommStackFrameElement_array_mutex);
            auto itor = m_msg_CommStackFrameElement_array.find(_COMM_STACK_FRAME_KEY);
            if(itor != m_msg_CommStackFrameElement_array.end())
            {
                ::msg::CommStackFrameElement::msg_CommStackFrameElement *poldmsg = std::get<0>(itor->second);
                if(poldmsg)
                {
                    delete poldmsg;
                    std::get<0>(itor->second) = nullptr;
                }
                std::get<0>(itor->second) = std::move(pnewmsg);
                std::get<1>(itor->second) = true;
            }
            else
            {
                m_msg_CommStackFrameElement_array.insert(std::make_pair(std::move(_COMM_STACK_FRAME_KEY), std::make_tuple(std::move(pnewmsg), true)));
            }
#endif
        }
#endif
    }
}

void CommClusterServiceManager::deal_frame_event_route(const cmmstk::CommStackFrameElement& frameElement)
{
    EASY_FUNCTION(profiler::colors::DarkCyan)
    for(auto item : frameElement.toAgentId_toUsages)
    {
        const cmmstk::CommStackAgentIdType& toAgentId = item.toAgentId;
        const cmmstk::CommStackUsage& toUsages = item.toUsages;
#ifdef USING_CONCURRENT_HASH_MAP

        cmmstk::CommStack* commstack = nullptr;
        {
            COMMPLUGINS_HASHMAP::const_accessor _commplugins_accrssor;
            if(m_commplugins.find(_commplugins_accrssor,toAgentId))
            {
                COMMSTACKINFO_HASHMAP::accessor usagestacks_accessor;
                if(_commplugins_accrssor->second.find(usagestacks_accessor, toUsages))
                {
                    commstack = usagestacks_accessor->second.commstack;
                }
            }
        }
        if(commstack)
        {
            //                std::cout<<" route agent commstack id "<<toAgentId<<" "<<toUsages.toStdString()<<"\n";
            commstack->enqueue_datalink2app_among_commstks(frameElement);

#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
            commstack->process_datalink2app_frame_queue();
#endif
        }
#else
        QReadLocker locker(&m_commplugins_mutex);
        auto itor = m_commplugins.find(toAgentId);
        if(itor != m_commplugins.end())
        {
            std::unordered_map<QString, tagCommStackInfo> & usagestacks = itor->second;
            auto usagestacks_itor = usagestacks.find(toUsages);
            if(usagestacks_itor != usagestacks.end())
            {
                //                std::cout<<" route agent commstack id "<<toAgentId<<" "<<toUsages.toStdString()<<"\n";
                usagestacks_itor->second.commstack->enqueue_datalink2app_among_commstks(frameElement);
            }
        }
#endif
    }
    //TO DO 分布式路由
}

void CommClusterServiceManager::publish_data()
{
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    ::msg::CommStackFrameElement::msg_CommStackFrameElement_Array  msg;
    {
        QWriteLocker locker(&m_msg_CommStackFrameElement_array_mutex);
        auto itor = m_msg_CommStackFrameElement_array.begin();
        while(itor != m_msg_CommStackFrameElement_array.end())
        {
#ifdef USING_COMM_STACK_QUEUE
            *msg.add_commstackframeelements() = *itor;
#else
            if(std::get<1>(itor->second))
            {
                ::msg::CommStackFrameElement::msg_CommStackFrameElement *pmsg = std::get<0>(itor->second);
                if(pmsg)
                {
                    *msg.add_commstackframeelements() = *pmsg;
                    delete pmsg;
                    std::get<0>(itor->second) = nullptr;
                }
                std::get<1>(itor->second) = false;
            }
#endif
            itor++;
        }
#ifdef USING_COMM_STACK_QUEUE
        m_msg_CommStackFrameElement_array.clear();
#endif
    }
    if(msg.commstackframeelements_size() > 0)
    {
        gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_commclusterservice_to_comm_stack_recv, msg);
    }
#endif
}

#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
CommClusterServiceManager & CommClusterServiceManager::getInstance()
{
    static CommClusterServiceManager commclusterservice;
    return commclusterservice;
}

void CommClusterServiceManager::set_commstack_frame_callback(ex_commstack_frame_callback _commstack_frame_callback)
{
    m_commstack_frame_callback = std::move(_commstack_frame_callback);
}
#else
void CommClusterServiceManager::deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata)
{
    QString val = QString::fromStdString(pdata);
    QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);
    auto infotype = jsonobj.value("infotype").toString();
    auto status = jsonobj.value("status").toString();
    if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR))
    {
//        std::cout<<"deal gaeactorhub_agent_changed reset"<< std::endl;
        if((infotype == "agent_update") && (status == "reset"))
        {
            if(jsonobj.contains("base_log_dir") && jsonobj.value("base_log_dir").isString())
            {
                auto base_log_dir = jsonobj.value("base_log_dir").toString();
                if(!base_log_dir.isEmpty())
                {
                    std::stringstream ss;
                    ss<<SettingsConfig::getInstance().getCommserviceName()<<" reset update base_log_dir "<<base_log_dir.toStdString()<<"\n";
                    TRACE_LOG_PRINT_EX2(ss);
                    std::cout<<ss.str();
                    SettingsConfig::getInstance().set_base_log_dir(base_log_dir);
                }
            }
            reset();
        }
    }
}
void CommClusterServiceManager::publish_agent_update_index(const UINT64 &_agent_changed_sync_data_index)
{
    QJsonObject jsonobj;
    jsonobj.insert("src",QString::fromStdString(gaeacomm::ConnectionRedis::get_commclusterservice_sets()+"_subscribe"));
    jsonobj.insert("index",(INT32)_agent_changed_sync_data_index);
    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);

    gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_agent_update_cluster_recv, val.toStdString());
}
#endif

CommClusterServiceManager::~CommClusterServiceManager()
{
    deal_status_to_gaeactor_hub_manager(false);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_commclusterservice_sets_changed);
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_channel_agent_update_cluster);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_agent_update_cluster_recv);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_process_status);

    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_commclusterservice_to_comm_stack_recv);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_channel_commclusterservice_from_comm_stack_send);
#endif

    if(m_frame_thead_processor)
    {
        delete m_frame_thead_processor;
    }

    if(m_pStepEventDriver)
    {
        delete m_pStepEventDriver;
    }
}

void CommClusterServiceManager::init()
{
    m_pStepEventDriver = new eventutils::SimParamUVEventDriver(this);
    m_pStepEventDriver->set_event_callback(std::bind(&CommClusterServiceManager::eventdriver_callback,this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

    m_pStepEventDriver->start();


    TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    auto registerEvent=[&](const E_EVENT_TYPE_ID &_eventtype,const UINT64 &timeout, bool bEnableAdjustSpeed = false)
    {
        eventutils::tagEventInfo eventinfo_;
        eventinfo_.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
        eventinfo_.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
        eventinfo_.timeout = timeout;
        eventinfo_.bEnableAdjustSpeed = bEnableAdjustSpeed;
        eventinfo_.bEnablePause = false;
        eventinfo_.repeattimes = 0;
        eventinfo_.peventpayload.m_eventtype = _eventtype;
        eventinfo_.peventpayload.m_itime = curtimestamp+timeout;

        m_pStepEventDriver->addevent_run(std::move(eventinfo_));

    };

    registerEvent(E_EVENT_TYPE_ID_EVENT_DRIVER_ALIVE, 1000);
    registerEvent(E_EVENT_TYPE_ID_OODA_UPDATE, SettingsConfig::getInstance().ooda_update_period());
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    registerEvent(E_EVENT_TYPE_ID_ECAL_PUBLISH_COMMSTACKFRAME, PROCESS_QUEUE_TIME_OUT);
    registerEvent(E_EVENT_TYPE_ID_PROCESS_TRIGGER_APP_2_DATALINK_FRAME_QUEUE, PROCESS_QUEUE_TIME_OUT);
    registerEvent(E_EVENT_TYPE_ID_PROCESS_TRIGGER_DATALINK_2_APP_FRAME_QUEUE, PROCESS_QUEUE_TIME_OUT);
#endif
#ifdef USING_COMMSTACK_FRAME_BUFFER
    registerEvent(E_EVENT_TYPE_ID_PROCESS_TRIGGER_DEAL_RECV_FRAME, PROCESS_QUEUE_TIME_OUT);
#endif
}

void CommClusterServiceManager::run()
{
    m_pStepEventDriver->setRunning_status(eventutils::E_RUNNING_STATUS_TYPE_START);
}

void CommClusterServiceManager::deal_status_to_gaeactor_hub_manager(bool bStatus)
{
    QJsonObject jsonobj;
    jsonobj.insert("infotype","commclusterservice_update");
    jsonobj.insert("operatetype",bStatus);
    jsonobj.insert("commclusterserviceid",get_redis_sensorclusterservice_key());
    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
    if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_commclusterservice_sets(), get_redis_sensorclusterservice_channel().toStdString(),val.toStdString());
    }

    gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_commclusterservice_sets_changed, val.toStdString());
}

QString CommClusterServiceManager::get_redis_sensorclusterservice_key()
{
    return QString::number(m_commclusterservice_id);
}

QString CommClusterServiceManager::get_redis_sensorclusterservice_channel()
{
    return "commclusterservice_"+QString::fromStdString(SettingsConfig::getInstance().getHostName())+"_"+get_redis_sensorclusterservice_key();
}

bool CommClusterServiceManager::update_comm_plugins(const QJsonObject &initjson)
{
    auto operatetype = initjson.value("operatetype").toBool();
    auto infotype = initjson.value("infotype").toString();
    auto agentid = initjson.value("agentid").toString();
    auto agentkey = initjson.value("agentkey").toString();
    auto patternsig = initjson.value("patternsig").toString();

    auto commStackConfig = initjson.value("commStackConfig").toObject();
    if(operatetype)
    {
        return append_comm_plugins(agentid.toULongLong(), agentkey, patternsig, std::move(commStackConfig));
    }
    return remove_comm_plugins(agentid.toULongLong(), agentkey, patternsig);
}

bool CommClusterServiceManager::append_comm_plugins(const uint64_t &agentid, const QString &agentkey, const QString &patternsig, QJsonObject&& commStackConfig)
{
    if(commStackConfig.contains("commStacks") && commStackConfig.value("commStacks").isArray())
    {
#ifdef USING_CONCURRENT_HASH_MAP
        COMMPLUGINS_HASHMAP::accessor _commplugins_accrssor;
        if(!m_commplugins.find(_commplugins_accrssor,agentid))
        {
            m_commplugins.insert(_commplugins_accrssor, agentid);
        }

        if(m_commplugins.find(_commplugins_accrssor,agentid))
        {
//            qDebug()<<agentid<<" "<<m_commplugins.size()<<" append comm plugins";

            COMMSTACKINFO_HASHMAP& usage_stacks = _commplugins_accrssor->second;
            auto commStacks = commStackConfig.value("commStacks").toArray();
            for(auto commStacksitem : commStacks)
            {
                auto commStacksitemobj = commStacksitem.toObject();

                QString usage = commStacksitemobj.value("usage").toString();

                COMMSTACKINFO_HASHMAP::accessor usage_stacks_accessor;
                if(!usage_stacks.find(usage_stacks_accessor, usage))
                {
                    //                qDebug()<<agentid<<" "<<usage<<" append comm plugins";
                    tagCommStackInfo commstackinfo;
                    commstackinfo.commstack = new cmmstk::CommStack(nullptr);
                    commstackinfo.commstack->from_json(commStacksitemobj);
                    commstackinfo.commstack->set_comm_stack_frame_to_send_callback(std::bind(&CommClusterServiceManager::deal_comm_stack_frame_to_send_callback, this, std::placeholders::_1));
                    commstackinfo.commstack->set_comm_stack_frame_to_route_callback(std::bind(&CommClusterServiceManager::deal_comm_stack_frame_to_route_callback, this, std::placeholders::_1));


                    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                    usage_stacks.insert(usage_stacks_accessor, usage);
                    usage_stacks_accessor->second = std::move(commstackinfo);
                    //qDebug()<<agentid<<" "<<usage<<"-----------------------------------------------";
                }
            }
        }
#else
        QWriteLocker locker(&m_commplugins_mutex);
        if(m_commplugins.find(agentid) == m_commplugins.end())
        {
            m_commplugins.insert(std::make_pair(agentid, std::unordered_map<QString, tagCommStackInfo>()));
        }

//        qDebug()<<agentid<<" "<<m_commplugins.size()<<" append comm plugins";

        std::unordered_map<QString, tagCommStackInfo>& usage_stacks = m_commplugins.at(agentid);
        auto commStacks = commStackConfig.value("commStacks").toArray();
        for(auto commStacksitem : commStacks)
        {
            auto commStacksitemobj = commStacksitem.toObject();

            QString usage = commStacksitemobj.value("usage").toString();

            if(usage_stacks.find(usage) == usage_stacks.end())
            {
                //                qDebug()<<agentid<<" "<<usage<<" append comm plugins";
                tagCommStackInfo commstackinfo;
                commstackinfo.commstack = new cmmstk::CommStack(nullptr);
                commstackinfo.commstack->from_json(commStacksitemobj);
                commstackinfo.commstack->set_comm_stack_frame_to_send_callback(std::bind(&CommClusterServiceManager::deal_comm_stack_frame_to_send_callback, this, std::placeholders::_1));
                commstackinfo.commstack->set_comm_stack_frame_to_route_callback(std::bind(&CommClusterServiceManager::deal_comm_stack_frame_to_route_callback, this, std::placeholders::_1));


                ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                usage_stacks.insert(std::make_pair(usage, std::move(commstackinfo)));
                //qDebug()<<agentid<<" "<<usage<<"-----------------------------------------------";
            }
        }
#endif
    }
    return true;
}

bool CommClusterServiceManager::remove_comm_plugins(const uint64_t &agentid, const QString &agentkey, const QString &patternsig)
{
#ifdef USING_CONCURRENT_HASH_MAP
    COMMPLUGINS_HASHMAP::accessor _commplugins_accrssor;
    if(m_commplugins.find(_commplugins_accrssor, agentid))
    {
//        std::cout<<" rem comm plugin-------------agentid: "<<agentid <<" modsigid: "<< agentkey.toStdString()<<std::endl;

        COMMSTACKINFO_HASHMAP& usage_stacks = _commplugins_accrssor->second;

        std::vector<QString> keys;
        keys.reserve(usage_stacks.size());
        COMMSTACKINFO_HASHMAP::const_iterator _exist_events_map_itor = usage_stacks.begin();
        while (_exist_events_map_itor != usage_stacks.end())
        {
            keys.push_back(_exist_events_map_itor->first);
            _exist_events_map_itor++;
        }

        for(auto i = 0; i < keys.size(); i++)
        {            
            COMMSTACKINFO_HASHMAP::accessor usagestacks_accessor;
            if(usage_stacks.find(usagestacks_accessor, keys[i]))
            {
                tagCommStackInfo& commstackinfo = usagestacks_accessor->second;

                if(commstackinfo.commstack)
                {
                    commstackinfo.commstack->deleteLater();
                }
            }
        }

        m_commplugins.erase(_commplugins_accrssor);
        return true;
    }
#else
    QWriteLocker locker(&m_commplugins_mutex);
    auto itor = m_commplugins.find(agentid);
    if(itor != m_commplugins.end())
    {
        std::cout<<" rem comm plugin-------------agentid: "<<agentid <<" modsigid: "<< agentkey.toStdString()<<std::endl;

        std::unordered_map<QString, tagCommStackInfo>& usage_stacks = m_commplugins.at(agentid);
        for(auto itor = usage_stacks.begin(); itor != usage_stacks.end(); itor++)
        {
            tagCommStackInfo& commstackinfo = itor->second;

            if(commstackinfo.commstack)
            {
                commstackinfo.commstack->deleteLater();
            }

        }

        m_commplugins.erase(itor);
        return true;
    }
#endif
    return false;
}

void CommClusterServiceManager::reset()
{

#ifdef USING_CONCURRENT_HASH_MAP
    std::vector<UINT64> _commplugins_keys;
    _commplugins_keys.reserve(m_commplugins.size());
    COMMPLUGINS_HASHMAP::const_iterator _commplugins_itor = m_commplugins.begin();
    while (_commplugins_itor != m_commplugins.end())
    {
        _commplugins_keys.push_back(_commplugins_itor->first);
        _commplugins_itor++;
    }

    for(auto i = 0; i < _commplugins_keys.size(); i++)
    {
        COMMPLUGINS_HASHMAP::accessor _commplugins_accrssor;
        if(m_commplugins.find(_commplugins_accrssor, _commplugins_keys[i]))
        {
            COMMSTACKINFO_HASHMAP& usage_stacks = _commplugins_accrssor->second;

            std::vector<QString> keys;
            keys.reserve(usage_stacks.size());
            COMMSTACKINFO_HASHMAP::const_iterator _exist_events_map_itor = usage_stacks.begin();
            while (_exist_events_map_itor != usage_stacks.end())
            {
                keys.push_back(_exist_events_map_itor->first);
                _exist_events_map_itor++;
            }

            for(auto j = 0; j < keys.size(); j++)
            {
                COMMSTACKINFO_HASHMAP::accessor usagestacks_accessor;
                if(usage_stacks.find(usagestacks_accessor, keys[j]))
                {
                    tagCommStackInfo& commstackinfo = usagestacks_accessor->second;

                    if(commstackinfo.commstack)
                    {
                        commstackinfo.commstack->deleteLater();
                    }
                    usage_stacks.erase(usagestacks_accessor);
                }
            }
            m_commplugins.erase(_commplugins_accrssor);
        }
    }
#else
    {
        QWriteLocker locker(&m_commplugins_mutex);
        auto itor = m_commplugins.begin();
        while(itor != m_commplugins.end())
        {
            std::unordered_map<QString, tagCommStackInfo> & val = itor->second;
            auto tagCommStackInfoitor = val.begin();
            while(tagCommStackInfoitor != val.end())
            {
                tagCommStackInfo &_tagCommStackInfo = tagCommStackInfoitor->second;
                if(_tagCommStackInfo.commstack)
                {
                    delete _tagCommStackInfo.commstack;
                }
                tagCommStackInfoitor++;
            }
            itor++;
        }
        m_commplugins.clear();
    }
#endif

    deal_status_to_gaeactor_hub_manager(true);
#ifdef USING_TRANS_BY_ECAL
    gaeacomm::GaeaComm::getInstance().conn_channel().resetdb();
#endif

    {
        QWriteLocker _msg_CommStackFrameElement_array_mutex_locker(&m_msg_CommStackFrameElement_array_mutex);
        m_msg_CommStackFrameElement_array.clear();
    }
    if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        gaeacomm::ConnectionRedis::getInstance().reset_ooda_update_frames();
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
        m_agent_changed_sync_data_index = 0;        
        publish_agent_update_index(m_agent_changed_sync_data_index);
#endif
    }
    std::cout<<"reset---------------------------------\n";
}


}
