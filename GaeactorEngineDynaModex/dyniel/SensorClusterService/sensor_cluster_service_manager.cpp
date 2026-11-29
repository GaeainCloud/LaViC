#pragma execution_character_set("utf-8")
#include "sensor_cluster_service_manager.h"

#include <QTimer>
#include "loghelper.h"

#include "AosKernelCommon.h"
#include "GengineCommon.h"
#include "src/OriginalDateTime.h"
#include "src/OriginalThread.h"

#include "GaeaComm.h"
#include "ConnectionGraph.h"
#include "SensorClusterFactory.h"
#include "SensorFusionUnitFactory.h"
#include "easy/profiler.h"

#include "settingsconfig.h"
#include "runningmodeconfig.h"

#include "./proto/protoc/ProcessTransInfo.pb.h"

namespace sensorclusterservice {

#ifdef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
SensorClusterServiceManager & SensorClusterServiceManager::getInstance()
{
    static SensorClusterServiceManager sensorclusterservice;
    return sensorclusterservice;
}
#endif
SensorClusterServiceManager::SensorClusterServiceManager(QObject *parent)
    :QObject(parent)
    ,m_sensor_route_processor(nullptr)
    ,m_pStepEventDriver(nullptr)
{
    m_sensorclusterservice_id = gng::GengineCommon::generate_random_positive_uint64();

    gaeacomm::ConnectionRedis::getInstance().set_deal_ooda_data_callback(std::bind(&SensorClusterServiceManager::collect_deal_ooda_data_callback, this, std::placeholders::_1));

    m_publish_channel_debug_info = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel<::msg::DebugInfo::msg_Debug_Info_Array> (SettingsConfig::getInstance().getTopicChannelFormat("debug_info").c_str());

    m_publish_channel_sensorclusterservice_sets_changed = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_SENSORCLUSTERSERVICE_SETS_CHANGED_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
#ifndef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
    m_subscribe_process_status = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);


    m_subscribe_channel_agent_sensing_update_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTORHUB_AGENT_SENSING_CHANGED_STR).c_str());


    m_publish_channel_agent_sensing_update_cluster_recv = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(std::string(ECAL_CHANNEL_GAEACTORHUB_AGENT_SENSING_CHANGED_STR)+"_subscribe").c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

    m_subscribe_channel_custom_cmd_info = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_PUBLISH_CUSTOM_CMD_INFO_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
    m_publish_channel_custom_cmd_info = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_PUBLISH_CUSTOM_CMD_INFO_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

    m_agent_sensing_changed_sync_data_index = 0;
    publish_agent_sensing_update_index(m_agent_sensing_changed_sync_data_index);


    std::stringstream ss;
    ss<<"publish sensorclusterservice_sets_changed \n";
    ss<<"subscribe gaectorhub_agent_sensing_changed \n";
    ss<<"subscribe gaector_process_status_changed \n";
    ss<<"subscribe publish_custom_cmd_info \n";

    TRACE_LOG_PRINT_EX2(ss);
    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_channel_custom_cmd_info,std::bind(&SensorClusterServiceManager::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));

    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_process_status,std::bind(&SensorClusterServiceManager::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));


    gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array>(m_subscribe_channel_agent_sensing_update_cluster,
                                                                                                                                   std::bind(&SensorClusterServiceManager::deal_agent_sensing_changed_data_callback,
                                                                                                                                             this,
                                                                                                                                             std::placeholders::_1,
                                                                                                                                             std::placeholders::_2));
#endif

    UINT32 usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().sensorcluster_route_theads : 1;
    std::cout<<" sensorcluster_route_theads "<< usingThreads <<"\n";
    m_sensor_route_processor = new threadpoolutils::ThreadPoolProcessor<tagSensorRouteItem>(" sensor_route_processor ",usingThreads);
    m_sensor_route_processor->set_deal_event_func_callback(std::bind(&SensorClusterServiceManager::deal_sensor_route_event_callback, this,std::placeholders::_1));
}
#ifndef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
void SensorClusterServiceManager::deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata)
{
    QString val = QString::fromStdString(pdata);
    QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);
    if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR))
    {
        auto infotype = jsonobj.value("infotype").toString();
        auto status = jsonobj.value("status").toString();
//        std::cout<<"deal gaectorhub_agent_sensing_changed reset"<< std::endl;
        if((infotype == "sensingmedia_update") && (status == "reset"))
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
    else if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_PUBLISH_CUSTOM_CMD_INFO_STR))
    {
        if(jsonobj.contains("infotype") && jsonobj.value("infotype").isString() &&
            jsonobj.contains("src") && jsonobj.value("src").isString() &&
            jsonobj.contains("dst") && jsonobj.value("dst").isString() &&
            jsonobj.contains("content") && jsonobj.value("content").isString())
        {
            auto infotype = jsonobj.value("infotype").toString();
            auto src = jsonobj.value("src").toString();
            auto dst = jsonobj.value("dst").toString();
            if((infotype == "select_target_id") && src == "gaeactorhub" && dst=="sensorclusterservice")
            {

                QJsonObject cmdcontent = aos::AosKernelCommon::string_to_json_object(jsonobj.value("content").toString());
                QReadLocker locker(&m_sensorcoreplugins_mutex);
                auto _sensorcoreplugins_itor = m_sensorcoreplugins.begin();
                while(_sensorcoreplugins_itor != m_sensorcoreplugins.end())
                {
                    tagSensorCoreInfo &_tagSensorCoreInfo = _sensorcoreplugins_itor->second;
                    m_pStepEventDriver->stop_clearevent(_tagSensorCoreInfo.m_eventid);

                    if(_tagSensorCoreInfo.m_pSensorCoreBase)
                    {
                        _tagSensorCoreInfo.m_pSensorCoreBase->inputCmd(infotype, cmdcontent);
                    }
                    _sensorcoreplugins_itor++;
                }
            }
        }
    }
}

void SensorClusterServiceManager::publish_agent_sensing_update_index(const UINT64 &_agent_changed_sync_data_index)
{
    QJsonObject jsonobj;
    jsonobj.insert("src",QString::fromStdString(gaeacomm::ConnectionRedis::get_sensorclusterservice_sets()+"_subscribe"));
    jsonobj.insert("index",(INT32)_agent_changed_sync_data_index);
    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);

    gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_agent_sensing_update_cluster_recv, val.toStdString());
}

void SensorClusterServiceManager::publish_ooda_remove_echo_direct_command(const gaeacomm::ConnectionRedis::tagOODAItem &_oodadata)
{
    if(_oodadata.m_process_type != gaeacomm::ConnectionRedis::E_OODA_PROCESS_TYPE_REMOVE ||
        _oodadata.ooda_type != gaeacomm::ConnectionRedis::get_o1_senseby() ||
        !_oodadata.src.startsWith(gaeacomm::ConnectionRedis::get_tgtfsn_id_()))
    {
        return;
    }

    QJsonObject content;
    content.insert("src", _oodadata.src);
    content.insert("dst", _oodadata.dst);
    content.insert("ooda_type", _oodadata.ooda_type);

    QJsonObject jsonobj;
    jsonobj.insert("infotype", "ooda_remove_echo_direct");
    jsonobj.insert("src", "sensorclusterservice");
    jsonobj.insert("dst", "gaeactorhub");
    jsonobj.insert("content", aos::AosKernelCommon::json_object_to_string(content));

    const QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
    gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_custom_cmd_info, val.toStdString());

    std::cout << "[GAEA-841][ooda_remove] sensor_ooda_remove_echo_direct_publish"
              << " src=" << _oodadata.src.toStdString()
              << " dst=" << _oodadata.dst.toStdString()
              << " type=" << _oodadata.ooda_type.toStdString()
              << std::endl;
}
#endif

void SensorClusterServiceManager::deal_agent_sensing_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array *pdata)
{
    ::msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array *>(pdata);
    if(pmsg)
    {
        if(m_agent_sensing_changed_sync_data_index != pmsg->publish_info().sync_pack_index())
        {
            m_agent_sensing_changed_sync_data_index = pmsg->publish_info().sync_pack_index();
#ifndef USING_SENSORCLUSTERSERVICE_EXPORT_LIB            
            publish_agent_sensing_update_index(m_agent_sensing_changed_sync_data_index);
#endif
            for(int i = 0; i < pmsg->array_elements_size(); i++)
            {
                QString val = QString::fromStdString(pmsg->array_elements(i));
                QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);
                auto infotype = jsonobj.value("infotype").toString();
                auto status = jsonobj.value("status").toString();
                std::cout<<"deal gaectorhub_agent_sensing_changed"<< std::endl;
                if((infotype == "sensingmedia_update") && (status == "running"))
                {
                    update_sensorcore_plugins(jsonobj);
                }
            }
        }
    }
}

void SensorClusterServiceManager::eventdriver_callback(eventparam::event_param_base *pParam, const UINT64 &event_id, const E_EVENT_TYPE_ID &eventtype)
{
    switch (eventtype) {
    case E_EVENT_TYPE_ID_PROCESS_TRIGGER:
    {
        QReadLocker locker(&m_sensorcoreplugins_mutex);
        auto itor = m_sensorcoreplugins.begin();
        while(itor != m_sensorcoreplugins.end())
        {
            tagSensorRouteItem _tagSensorRouteItem{E_EVENT_PROCESS_TYPE_TARGET_ROUTE,
                                                   itor->first};
            m_sensor_route_processor->appendEvent(std::move(_tagSensorRouteItem));
            itor++;
        }
    }
    break;
    case E_EVENT_TYPE_ID_OODA_UPDATE:
    {
        tagSensorRouteItem _tagSensorRouteItem{E_EVENT_PROCESS_TYPE_OODA_UPDATE,
                                               QPair<UINT64,UINT64>()};
        m_sensor_route_processor->appendEvent(std::move(_tagSensorRouteItem));
    }
    break;
#ifndef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
    case E_EVENT_TYPE_ID_ECAL_PUBLISH_PROCESS:
    {
        tagSensorRouteItem _tagSensorRouteItem{E_EVENT_PROCESS_TYPE_ECAL_PUBLISH,
                                               QPair<UINT64,UINT64>()};
        m_sensor_route_processor->appendEvent(std::move(_tagSensorRouteItem));
    }
    break;
#endif
    default:break;
    }
}

void SensorClusterServiceManager::deal_sensor_route_event_callback(const tagSensorRouteItem &eventdata)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    switch (eventdata.m_process_type) {
    case E_EVENT_PROCESS_TYPE_TARGET_ROUTE:
    {
        QReadLocker locker(&m_sensorcoreplugins_mutex);
        auto itor = m_sensorcoreplugins.find(eventdata.m_agent_sensor_pair);
        if(itor != m_sensorcoreplugins.end())
        {
            auto & sc = itor->second.m_pSensorCoreBase;
            if(sc)
            {
                sc->sense_target_route();
            }
            itor++;
        }
    }break;
    case E_EVENT_PROCESS_TYPE_OODA_UPDATE:
    {
        gaeacomm::ConnectionRedis::getInstance().update_ooda_trigger();
    }
    break;
#ifndef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
    case E_EVENT_PROCESS_TYPE_ECAL_PUBLISH:
    {
#ifdef USING_TRANS_BY_ECAL
        publish_debug_info_var();
        gaeacomm::GaeaComm::getInstance().conn_channel().publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH |
                                                                                     E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH |
                                                                                     E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH);
#endif
    }
    break;
#endif
    default:
        break;
    }
}


SensorClusterServiceManager::~SensorClusterServiceManager()
{
    deal_status_to_gaeactor_hub_manager(false);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_debug_info);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_sensorclusterservice_sets_changed);
#ifndef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_channel_agent_sensing_update_cluster);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_agent_sensing_update_cluster_recv);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_process_status);
#endif

    if(m_sensor_route_processor)
    {
        delete m_sensor_route_processor;
    }

    if(m_pStepEventDriver)
    {
        delete m_pStepEventDriver;
    }
}

void SensorClusterServiceManager::init()
{
    m_pStepEventDriver = new eventutils::UVEventDriver(this);
    m_pStepEventDriver->set_event_callback(std::bind(&SensorClusterServiceManager::eventdriver_callback,this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

    m_pStepEventDriver->start();

    {
        TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        eventutils::tagEventInfo eventinfo_driveralive;
        eventinfo_driveralive.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
        eventinfo_driveralive.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
        eventinfo_driveralive.timeout = 1000;
        eventinfo_driveralive.bEnableAdjustSpeed = false;
        eventinfo_driveralive.bEnablePause = false;
        eventinfo_driveralive.repeattimes = 0;
        eventinfo_driveralive.peventpayload.m_eventtype = E_EVENT_TYPE_ID_EVENT_DRIVER_ALIVE;
        eventinfo_driveralive.peventpayload.m_itime = curtimestamp+1000;

        m_pStepEventDriver->addevent_run(std::move(eventinfo_driveralive));


        eventutils::tagEventInfo eventinfo_ooda_update;
        eventinfo_ooda_update.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
        eventinfo_ooda_update.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
        eventinfo_ooda_update.timeout = SettingsConfig::getInstance().ooda_update_period();
        eventinfo_ooda_update.bEnableAdjustSpeed = false;
        eventinfo_ooda_update.bEnablePause = false;
        eventinfo_ooda_update.repeattimes = 0;
        eventinfo_ooda_update.peventpayload.m_eventtype = E_EVENT_TYPE_ID_OODA_UPDATE;
        eventinfo_ooda_update.peventpayload.m_itime = curtimestamp+SettingsConfig::getInstance().ooda_update_period();

        m_pStepEventDriver->addevent_run(std::move(eventinfo_ooda_update));


        eventutils::tagEventInfo process_trigger_eventinfo;
        process_trigger_eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
        process_trigger_eventinfo.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
        process_trigger_eventinfo.timeout = SettingsConfig::getInstance().sensorclusterdealInterval();
        process_trigger_eventinfo.bEnableAdjustSpeed = false;
        process_trigger_eventinfo.bEnablePause = false;
        process_trigger_eventinfo.repeattimes = 0;
        process_trigger_eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_PROCESS_TRIGGER;
        process_trigger_eventinfo.peventpayload.m_itime = curtimestamp + SettingsConfig::getInstance().sensorclusterdealInterval();


        m_pStepEventDriver->addevent_run(std::move(process_trigger_eventinfo));
#ifndef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
#ifdef USING_TRANS_BY_ECAL
        eventutils::tagEventInfo eventinfo_ecal_publish_process;
        eventinfo_ecal_publish_process.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
        eventinfo_ecal_publish_process.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
        eventinfo_ecal_publish_process.timeout = 3;
        eventinfo_ecal_publish_process.bEnableAdjustSpeed = false;
        eventinfo_ecal_publish_process.bEnablePause = false;
        eventinfo_ecal_publish_process.repeattimes = 0;
        eventinfo_ecal_publish_process.peventpayload.m_eventtype = E_EVENT_TYPE_ID_ECAL_PUBLISH_PROCESS;
        eventinfo_ecal_publish_process.peventpayload.m_itime = curtimestamp+SettingsConfig::getInstance().ooda_update_period();

        m_pStepEventDriver->addevent_run(std::move(eventinfo_ecal_publish_process));
#endif
#endif


    }
}


void SensorClusterServiceManager::collect_deal_ooda_data_callback(const gaeacomm::ConnectionRedis::tagOODAItem &_oodadata)
{
#ifndef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
    publish_ooda_remove_echo_direct_command(_oodadata);
#endif
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEBUG_INFO())
    {
        EASY_FUNCTION(profiler::colors::DarkRed)
        ::msg::DebugInfo::msg_Debug_OODA _ooda;
        _ooda.set_src(_oodadata.src.toStdString());
        _ooda.set_dst(_oodadata.dst.toStdString());
        _ooda.set_oodatype(_oodadata.ooda_type.toStdString());
        _ooda.set_ooda_simtimestamp(gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().sim_timestamp);

        _ooda.set_src_lon(_oodadata.src_lon);
        _ooda.set_src_lat(_oodadata.src_lat);
        _ooda.set_src_hgt(_oodadata.src_hgt);
        _ooda.set_src_ref(_oodadata.src_ref);
        _ooda.set_src_sim_timestamp(_oodadata.src_sim_timestamp);

        _ooda.set_dst_lon(_oodadata.dst_lon);
        _ooda.set_dst_lat(_oodadata.dst_lat);
        _ooda.set_dst_hgt(_oodadata.dst_hgt);
        _ooda.set_dst_ref(_oodadata.dst_ref);
        _ooda.set_dst_sim_timestamp(_oodadata.dst_sim_timestamp);

        static std::atomic<uint64_t> _info_index = 1;
        _ooda.set_infoindex(_info_index++);

        ::msg::DebugInfo::msg_Debug_Info _debug_info;
        _debug_info.set_messagecode(::msg::DebugInfo::E_DEBUG_MESSAGECODE_OODA);
        _debug_info.set_agentid(0);

        _debug_info.set_doeconfigsig("");
        _debug_info.set_doeinstsignature("");

        _debug_info.set_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        _debug_info.set_sim_time(gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().sim_timestamp);
        *_debug_info.mutable_ooda_info() = std::move(_ooda);
        append_debug_info_item(std::move(_debug_info));
    }
}

void SensorClusterServiceManager::run()
{
    m_pStepEventDriver->setRunning_status(eventutils::E_RUNNING_STATUS_TYPE_START);
}

void SensorClusterServiceManager::deal_status_to_gaeactor_hub_manager(bool bStatus)
{
    QJsonObject jsonobj;
    jsonobj.insert("infotype","sensorclusterservice_update");
    jsonobj.insert("operatetype",bStatus);
    jsonobj.insert("sensorclusterserviceid",get_redis_sensorclusterservice_key());
    jsonobj.insert("sensorclusterids",QJsonArray());
    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
    if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_sensorclusterservice_sets(),get_redis_sensorclusterservice_channel().toStdString(),val.toStdString());
    }
    gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_sensorclusterservice_sets_changed, val.toStdString());
}

QString SensorClusterServiceManager::get_redis_sensorclusterservice_key()
{
    return QString::number(m_sensorclusterservice_id);
}

QString SensorClusterServiceManager::get_redis_sensorclusterservice_channel()
{
    return "sensorclusterservice_"+QString::fromStdString(SettingsConfig::getInstance().getHostName())+"_"+get_redis_sensorclusterservice_key();
}

bool SensorClusterServiceManager::update_sensorcore_plugins(const QJsonObject &initjson)
{
    auto operatetype = initjson.value("operatetype").toBool();
    auto infotype = initjson.value("infotype").toString();
    auto agentid = initjson.value("agentid").toString();
    QString modsigid = initjson.value("modsigid").toString();
    auto usage = initjson.value("usage").toInt();
    //回波感知域不处理
//    if(usage == 0x01)
//    {
//        return false;
//    }
    bool ret = false;
    if(operatetype)
    {
        auto sensorCorePlugin = initjson.value("sensorCorePlugin").toString();
        auto sensorCorePluginSettings = initjson.value("sensorCorePluginSettings").toObject();

        auto _sensorFusionUnitPlugin = initjson.value("sensorFusionUnitPlugin").toString("sensorfusionunit_simple_target_id_fusion");
        auto _sensorFusionUnitPluginSettings = initjson.value("sensorFusionUnitPluginSettings").toObject();

        auto iffcode = initjson.value("iffcode").toString();
        auto clusterCodes = initjson.value("clusterCodes").toArray();

        QStringList _clusterCodes;
        for(auto item:clusterCodes)
        {
            _clusterCodes.append(item.toString());
        }

        ret = append_sensorcore_plugins(agentid.toULongLong(),
                                        modsigid.toULongLong(),
                                        std::move(sensorCorePlugin),
                                        std::move(sensorCorePluginSettings),
                                        std::move(_sensorFusionUnitPlugin),
                                        std::move(_sensorFusionUnitPluginSettings),
                                        std::move(iffcode),
                                        std::move(_clusterCodes));
    }
    else
    {
        ret = remove_sensorcore_plugins(agentid.toULongLong(), modsigid.toULongLong());
    }


    QJsonArray sensorclusterids;
    {
        QReadLocker locker(&m_sensorcoreplugins_mutex);
        auto itor = m_sensorcoreplugins.begin();
        while(itor != m_sensorcoreplugins.end())
        {
            auto & sc = itor->second.m_pSensorCoreBase;
            if(sc)
            {
                sensorclusterids.append(QString::number(sc->sensorCoreId()));
            }
            itor++;
        }
    }

    {
        QJsonObject jsonobj;
        jsonobj.insert("infotype","sensorclusterservice_update");
        jsonobj.insert("operatetype",true);
        jsonobj.insert("sensorclusterserviceid",get_redis_sensorclusterservice_key());
        jsonobj.insert("sensorclusterids",sensorclusterids);
        QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
        if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
        {
            RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_sensorclusterservice_sets(),get_redis_sensorclusterservice_channel().toStdString(),val.toStdString());
        }
    }
    return ret;
}


bool SensorClusterServiceManager::append_sensorcore_plugins(const uint64_t &agentid,
                                                            const uint64_t &modsigid,
                                                            QString&& sensorCorePlugin,
                                                            QJsonObject&& sensorCorePluginSettings,
                                                            QString &&_sensorFusionUnitPlugin,
                                                            QJsonObject &&_sensorFusionUnitPluginSettings,
                                                            QString&& iffcode,
                                                            QStringList&& _clusterCodes)
{
    QWriteLocker locker(&m_sensorcoreplugins_mutex);

    snscr::SensorFusionUnitBase * sf = nullptr;
    {
#ifdef USING_TRANS_BY_ECAL
#else
        std::string iffcode_hash_key = gaeacomm::ConnectionRedis::get_iffcode_head_key(iffcode).toStdString();
#endif

        auto _iffcodeagentSensorFusionUnitplugins_itor = m_iffcodeagentSensorFusionUnitplugins.find(iffcode);
        if(_iffcodeagentSensorFusionUnitplugins_itor != m_iffcodeagentSensorFusionUnitplugins.end())
        {
            tagIffcodeSensorFusionUnit & _IffcodeSensorFusionUnit = _iffcodeagentSensorFusionUnitplugins_itor->second;
            const UINT64 &sensor_fusion_unit_id = _IffcodeSensorFusionUnit.sensor_fusion_unit_id;

            AGENT_SENSOR_FUSIONUNIT_PLUGIN_MAP& _agentSensorFusionUnitplugins = _IffcodeSensorFusionUnit.m_agentSensorFusionUnitplugins;

            if(_agentSensorFusionUnitplugins.find(agentid) == _agentSensorFusionUnitplugins.end())
            {
                sf = snscr::SensorFusionUnitFactory::build_sensorfusionunit_or_null(_sensorFusionUnitPlugin);
                sf->initialize(sensor_fusion_unit_id);
                tagSensorFusionUnit sensorFusionUnit{sensor_fusion_unit_id, sf};
                _agentSensorFusionUnitplugins.insert(std::make_pair(agentid, std::move(sensorFusionUnit)));
                std::cout<<" add sensorFusionUnit plugin+++++++++++agentid: "<<agentid <<" plugins count "<<_agentSensorFusionUnitplugins.size()<<std::endl;

                //记录该阵营iffcode 下 存在的agentid
#ifdef USING_TRANS_BY_ECAL
                gaeacomm::GaeaComm::getInstance().conn_channel().publish_update_iffcode(iffcode.toStdString(),E_IFFCODE_CONTENT_TYPE_AGENT_ADD,agentid);
#else
                QString agentidstr = QString::number(agentid);
                RedisManager::getInstance().set_hash(iffcode_hash_key, agentidstr.toStdString(),QString::number(sensor_fusion_unit_id).toStdString());
#endif

            }
            else
            {
                sf = _agentSensorFusionUnitplugins.at(agentid).m_pSensorFusionUnitBase;
            }
        }
        else
        {
            //生成或获取 iffcode 唯一的 sensor_fusion_unit_id
            UINT64 sensor_fusion_unit_id = gng::GengineCommon::generate_random_positive_uint64();
            //获取 是否存在已经生成的iffcode 唯一的 sensor_fusion_unit_id
#ifdef USING_TRANS_BY_ECAL

            std::optional<UINT64> fusion_id = gaeacomm::GaeaComm::getInstance().conn_channel().get_iffcode_fusion_id(iffcode.toStdString());


            if(fusion_id.has_value())
            {
                sensor_fusion_unit_id = fusion_id.value();
            }
            else
            {
                std::cout<<" add iffcode sensorFusionUnit plugin+++++++++++iffcode "<<iffcode.toStdString()<<" agentid: "<<agentid <<std::endl;
                gaeacomm::GaeaComm::getInstance().conn_channel().publish_update_iffcode(iffcode.toStdString(),E_IFFCODE_CONTENT_TYPE_FUSION_ID,sensor_fusion_unit_id);
            }
#else
            std::optional<std::string> fusion_id = gaeacomm::ConnectionRedis::get_iffcode_fusion_id(QString::fromStdString(iffcode_hash_key));
            if(fusion_id.has_value())
            {
                sensor_fusion_unit_id = QString::fromStdString(fusion_id.value()).toULongLong();
            }
            else
            {
                std::cout<<" add iffcode sensorFusionUnit plugin+++++++++++iffcode "<<iffcode.toStdString()<<" agentid: "<<agentid <<std::endl;
                RedisManager::getInstance().set_hash(iffcode_hash_key, gaeacomm::ConnectionRedis::get_iffcode_sensor_fusion_unit_id(),QString::number(sensor_fusion_unit_id).toStdString());
                RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_iffcode_field_head_key(sensor_fusion_unit_id).toStdString(), gaeacomm::ConnectionRedis::get_iffcode_(),iffcode.toStdString());
            }
#endif

            AGENT_SENSOR_FUSIONUNIT_PLUGIN_MAP _agentSensorFusionUnitplugins;
            sf = snscr::SensorFusionUnitFactory::build_sensorfusionunit_or_null(_sensorFusionUnitPlugin);
            sf->initialize(sensor_fusion_unit_id);
            tagSensorFusionUnit sensorFusionUnit{sensor_fusion_unit_id, sf};
            _agentSensorFusionUnitplugins.insert(std::make_pair(agentid, std::move(sensorFusionUnit)));
            std::cout<<" add sensorFusionUnit plugin+++++++++++agentid: "<<agentid <<" plugins count "<<_agentSensorFusionUnitplugins.size()<<std::endl;

            //记录该阵营iffcode 下 存在的agentid
#ifdef USING_TRANS_BY_ECAL
            gaeacomm::GaeaComm::getInstance().conn_channel().publish_update_iffcode(iffcode.toStdString(),E_IFFCODE_CONTENT_TYPE_AGENT_ADD,agentid);
#else
            QString agentidstr = QString::number(agentid);
            RedisManager::getInstance().set_hash(iffcode_hash_key, agentidstr.toStdString(),QString::number(sensor_fusion_unit_id).toStdString());
#endif

            tagIffcodeSensorFusionUnit _IffcodeSensorFusionUnit={sensor_fusion_unit_id,
                                                                   std::move(_agentSensorFusionUnitplugins)};
            m_iffcodeagentSensorFusionUnitplugins.insert(std::make_pair(iffcode, std::move(_IffcodeSensorFusionUnit)));
        }
    }

    auto _pair = qMakePair(agentid, modsigid);
    if(m_sensorcoreplugins.find(_pair) == m_sensorcoreplugins.end())
    {
        snscr::SensorClusterBase * sc = snscr::SensorClusterFactory::build_sensorcluster_or_null(sensorCorePlugin);
        if(sc && sf)
        {
            auto sensorcoreid = gng::GengineCommon::generate_random_positive_uint64();
            sc->initialize(agentid, modsigid, sensorcoreid, sf, sensorCorePluginSettings);

            sf->register_sensorcluster_id(sensorcoreid);

            UINT64 event_id = gng::GengineCommon::generate_random_positive_uint64();
            tagSensorCoreInfo sensorInfo{event_id,
                                         sensorcoreid,
                                         std::move(sensorCorePlugin),
                                         std::move(sensorCorePluginSettings),
                                         std::move(_sensorFusionUnitPlugin),
                                         std::move(_sensorFusionUnitPluginSettings),
                                         sc,
                                         sf,
                                         std::move(iffcode),
                                         std::move(_clusterCodes)};

            m_sensorcoreplugins.insert(std::make_pair(_pair, std::move(sensorInfo)));

            std::cout<<" add sensorcore plugin+++++++++++agentid: "<<agentid <<" modsigid: "<< modsigid<<" plugins count "<<m_sensorcoreplugins.size()<<std::endl;
        }
        return true;
    }
    return false;
}

bool SensorClusterServiceManager::remove_sensorcore_plugins(const uint64_t &agentid, const uint64_t &modsigid)
{
    QWriteLocker locker(&m_sensorcoreplugins_mutex);
    auto _pair = qMakePair(agentid, modsigid);
    auto itor = m_sensorcoreplugins.find(_pair);
    if(itor != m_sensorcoreplugins.end())
    {
        std::cout<<" rem sensorcore plugin-------------agentid: "<<agentid <<" modsigid: "<< modsigid<<" pluginname: "<<itor->second.m_sensorCorePlugin.toStdString()<<" plugins count "<<m_sensorcoreplugins.size() - 1<<std::endl;
        tagSensorCoreInfo &sensorInfo = itor->second;

        //移除记录该阵营iffcode 下 存在的agentid
#ifdef USING_TRANS_BY_ECAL
        gaeacomm::GaeaComm::getInstance().conn_channel().publish_update_iffcode(sensorInfo.iffcode.toStdString(), E_IFFCODE_CONTENT_TYPE_AGENT_REMOVE, agentid);
#else
        QString iffcode_hash_key = gaeacomm::ConnectionRedis::get_iffcode_head_key(sensorInfo.iffcode);
        QString agentidstr = QString::number(agentid);
        RedisManager::getInstance().set_hash(iffcode_hash_key.toStdString(), agentidstr.toStdString(),"",false);
#endif

        m_pStepEventDriver->stop_clearevent(sensorInfo.m_eventid);

        m_sensorcoreplugins.erase(itor);
        return true;
    }
    return false;
}

void SensorClusterServiceManager::reset()
{
    QWriteLocker locker(&m_sensorcoreplugins_mutex);
    auto _iffcodeagentSensorFusionUnitplugins_itor = m_iffcodeagentSensorFusionUnitplugins.begin();
    while(_iffcodeagentSensorFusionUnitplugins_itor != m_iffcodeagentSensorFusionUnitplugins.end())
    {
        tagIffcodeSensorFusionUnit & _IffcodeSensorFusionUnit = _iffcodeagentSensorFusionUnitplugins_itor->second;
        //const UINT64 &sensor_fusion_unit_id = _IffcodeSensorFusionUnit.sensor_fusion_unit_id;

        AGENT_SENSOR_FUSIONUNIT_PLUGIN_MAP& _agentSensorFusionUnitplugins = _IffcodeSensorFusionUnit.m_agentSensorFusionUnitplugins;
        auto itor = _agentSensorFusionUnitplugins.begin();
        while(itor != _agentSensorFusionUnitplugins.end())
        {
            tagSensorFusionUnit & val = itor->second;
            if(val.m_pSensorFusionUnitBase)
            {
                delete val.m_pSensorFusionUnitBase;
            }
            itor++;
        }
        _iffcodeagentSensorFusionUnitplugins_itor++;
    }
    m_iffcodeagentSensorFusionUnitplugins.clear();

    auto _sensorcoreplugins_itor = m_sensorcoreplugins.begin();
    while(_sensorcoreplugins_itor != m_sensorcoreplugins.end())
    {
        tagSensorCoreInfo &_tagSensorCoreInfo = _sensorcoreplugins_itor->second;
        m_pStepEventDriver->stop_clearevent(_tagSensorCoreInfo.m_eventid);

        if(_tagSensorCoreInfo.m_pSensorCoreBase)
        {
            delete _tagSensorCoreInfo.m_pSensorCoreBase;
        }
        _sensorcoreplugins_itor++;
    }
    m_sensorcoreplugins.clear();
    deal_status_to_gaeactor_hub_manager(true);
#ifdef USING_TRANS_BY_ECAL
    gaeacomm::GaeaComm::getInstance().conn_channel().resetdb();
#endif

    gaeacomm::ConnectionRedis::getInstance().reset_ooda_update_frames();
#ifndef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
    m_agent_sensing_changed_sync_data_index = 0;
    publish_agent_sensing_update_index(m_agent_sensing_changed_sync_data_index);
#endif

    {
        QWriteLocker locker2(&m_debug_infos_mutex);
        m_debug_infos.clear_debug_info();
    }
    std::cout<<"reset---------------------------------\n";
}

void SensorClusterServiceManager::append_debug_var(const msg::DebugInfo::E_DEBUG_MESSAGECODE &msgcode, const UINT64 &agentid, msg::DebugInfo::msg_Debug_Element_Array &&debug_info_elements)
{
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEBUG_INFO())
    {
        EASY_FUNCTION(profiler::colors::DarkRed)
        ::msg::DebugInfo::msg_Debug_Info _debug_info;
        _debug_info.set_messagecode(msgcode);
        _debug_info.set_agentid(agentid);

        _debug_info.set_doeconfigsig("");
        _debug_info.set_doeinstsignature("");

        _debug_info.set_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        _debug_info.set_sim_time(gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().sim_timestamp);
        *_debug_info.mutable_elements_array() = std::move(debug_info_elements);
        append_debug_info_item(std::move(_debug_info));
    }
}

void SensorClusterServiceManager::publish_debug_info_var()
{
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEBUG_INFO())
    {
        EASY_FUNCTION(profiler::colors::DarkRed)
        bool bSend = false;
        {
            QReadLocker locker(&m_debug_infos_mutex);
            if(m_debug_infos.debug_info_size() != 0)
            {
                bSend = true;
                m_debug_infos.set_packindex(m_debug_infos_index);
                m_debug_infos_index++;
                gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_debug_info, m_debug_infos);
            }
        }
        if(bSend)
        {
            QWriteLocker locker(&m_debug_infos_mutex);
            m_debug_infos.clear_debug_info();
        }
    }

}

void SensorClusterServiceManager::append_debug_info_item(msg::DebugInfo::msg_Debug_Info &&_debug_info)
{
    QWriteLocker locker(&m_debug_infos_mutex);
    _debug_info.set_packindex(m_debug_info_item_index++);
    *m_debug_infos.add_debug_info() = std::move(_debug_info);
}
}
