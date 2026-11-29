#pragma execution_character_set("utf-8")
#include "CommPhysicalLayerServiceManager.h"
#include "ConnectionGraph.h"

#include "redismanager.h"
#include <QJsonArray>
#include <QJsonObject>

#include "src/OriginalDateTime.h"
#include "src/OriginalThread.h"
#include "AosKernelCommon.h"

#include "GengineCommon.h"
#include "gaeactor_comm_interface.h"
#include "easy/profiler.h"
#include "loghelper.h"

#include <memory>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonObject>
#include <QMutex>
#include <QTextStream>
#include <cstdlib>
#include <unistd.h>

#include "InstagentUtilities.h"
#include "InstagentCommon.h"
#include <geos/geom/GeometryFactory.h>
#include <geos/geom/CoordinateSequence.h>
#include <geos/geom/LinearRing.h>
#include <geos/geom/Polygon.h>
#include <geos/geom/LineString.h>
#include <geos/geom/Point.h>
#include <geos/geom/prep/PreparedGeometryFactory.h>
#include <geos/index/ItemVisitor.h>

namespace {
    static void lonLatToWebMercator(double lon, double lat, double& x, double& y) {
        const double a = 20037508.34;
        x = lon * a / 180.0;
        if (lat > 85.0511) lat = 85.0511;
        if (lat < -85.0511) lat = -85.0511;
        double rad = (90.0 + lat) * M_PI / 360.0;
        y = std::log(std::tan(rad)) / (M_PI / 180.0);
        y = y * a / 180.0;
    }

    struct WeatherVisitor : public geos::index::ItemVisitor {
        std::vector<const phylyr::CommPhysicalLayerServiceManager::WeatherPolygon*> items;
        void visitItem(void* item) override {
            items.push_back(reinterpret_cast<const phylyr::CommPhysicalLayerServiceManager::WeatherPolygon*>(item));
        }
    };

	    static const geos::geom::GeometryFactory& geosFactory() {
	        static geos::geom::GeometryFactory::Ptr f = geos::geom::GeometryFactory::create();
	        return *f;
	    }

	    bool lavic_env_enabled(const char* name)
	    {
	        const char* value = std::getenv(name);
	        return value && value[0] != '\0' && !(value[0] == '0' && value[1] == '\0');
	    }

	    bool lavic_ooda_chain_log_enabled()
	    {
	        const char* disabled = std::getenv("LAVIC_OODA_CHAIN_DISABLED");
	        if(disabled && disabled[0] != '\0' && !(disabled[0] == '0' && disabled[1] == '\0'))
	        {
	            return false;
	        }
	        return lavic_env_enabled("LAVIC_OODA_CHAIN_FILE_LOG")
	            || lavic_env_enabled("LAVIC_DEBUG_OODA_CHAIN")
	            || lavic_env_enabled("LAVIC_DEBUG_COVERAGE_ECHO");
	    }

	    QString lavic_ooda_chain_log_path()
	    {
	        const char* configured = std::getenv("LAVIC_OODA_CHAIN_LOG_FILE");
	        if(configured && configured[0] != '\0')
	        {
	            return QString::fromLocal8Bit(configured);
	        }
	        const char* log_dir = std::getenv("GAEACTOR_LOG_DIR");
	        if(log_dir && log_dir[0] != '\0')
	        {
	            return QDir(QString::fromLocal8Bit(log_dir)).filePath(QStringLiteral("lavic_ooda_chain.log"));
	        }
	        return QStringLiteral("lavic_ooda_chain.log");
	    }

	    void append_lavic_ooda_chain_log(const QString& stage, const QString& detail)
	    {
	        if(!lavic_ooda_chain_log_enabled())
	        {
	            return;
	        }

	        static QMutex log_mutex;
	        QMutexLocker locker(&log_mutex);

	        const QString path = lavic_ooda_chain_log_path();
	        const QFileInfo file_info(path);
	        if(!file_info.absolutePath().isEmpty())
	        {
	            QDir().mkpath(file_info.absolutePath());
	        }

	        QFile file(path);
	        if(!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
	        {
	            return;
	        }

	        QTextStream stream(&file);
	        const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
	        stream << now_ms
	               << " pid=" << static_cast<qulonglong>(getpid())
	               << " [lavic_ooda_chain] stage=" << stage
	               << " " << detail
	               << " utc_ms=" << now_ms << "\n";
	        if(lavic_env_enabled("LAVIC_OODA_CHAIN_FLUSH_EACH_LINE"))
	        {
	            stream.flush();
	            file.flush();
	        }
	    }
	}

// ...
#include "GainGraphFactory.h"
#include "FreqHoppingFactory.h"
#include "PropagatorFactory.h"
#include "RadioNoiseService.h"
#include "InstFieldMediaGlobals.h"
#include "CommClusterCommon.h"
#include "GaeaComm.h"
#include "SimParamEventDriver.h"
#include "./proto/protoc/ProcessTransInfo.pb.h"
#include "settingsconfig.h"
#include "runningmodeconfig.h"
using std::make_shared;

#define SC_VALID_TIMEOUT (5000)

namespace phylyr {
#ifdef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
CommPhysicalLayerServiceManager & CommPhysicalLayerServiceManager::getInstance()
{
    static CommPhysicalLayerServiceManager commphysicallayerclusterservice;
    return commphysicallayerclusterservice;
}
#endif
CommPhysicalLayerServiceManager::CommPhysicalLayerServiceManager(QObject *parent)
    : QObject(parent)
    ,m_comm_physical_layer_processor(nullptr)
    ,m_pStepEventDriver(nullptr)
{
    init();
}

CommPhysicalLayerServiceManager::~CommPhysicalLayerServiceManager()
{
    deal_status_to_gaeactor_hub_manager(false);

    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_commphysicallayerservice_sets_changed);
#ifndef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_channel_agent_update_cluster);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_agent_update_cluster_recv);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_process_status);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_weather_geojson);
#endif

    if(m_comm_physical_layer_processor)
    {
        delete m_comm_physical_layer_processor;
    }

    if(m_pStepEventDriver)
    {
        delete m_pStepEventDriver;
    }
}


void CommPhysicalLayerServiceManager::append(const UINT64 &bid)
{
    QWriteLocker locker(&m_agent_bids_mutex);
    auto itor = agent_bids_.find(bid);
    if(itor == agent_bids_.end())
    {
        update_agent_bid_Physics(bid);
        {
            QWriteLocker _bid_suppression_power_mappings_mutex_locker(&m_bid_suppression_power_mappings_mutex);
            auto bid_suppression_power_mappingsitor = bid_suppression_power_mappings.find(bid);
            if(bid_suppression_power_mappingsitor == bid_suppression_power_mappings.end())
            {
                this->bid_suppression_power_mappings.insert(std::make_pair(bid, 0.0));
            }
        }
        {
            QWriteLocker _bid_interference_power_mappings_mutex_locker(&m_bid_interference_power_mappings_mutex);
            auto bid_interference_power_mappingsitor = bid_interference_power_mappings.find(bid);
            if(bid_interference_power_mappingsitor == bid_interference_power_mappings.end())
            {
                this->bid_interference_power_mappings.insert(std::make_pair(bid, 0.0));
            }
        }

        UINT64 event_id = gng::GengineCommon::generate_random_positive_uint64();
        agent_bids_.insert(std::make_pair(bid,event_id));
    }
}

void CommPhysicalLayerServiceManager::remove(const UINT64 &bid)
{
    QWriteLocker locker(&m_agent_bids_mutex);
    auto itor = agent_bids_.find(bid);
    if(itor != agent_bids_.end())
    {
        agent_bids_.erase(itor);
        {
            QWriteLocker _bid_suppression_power_mappings_mutex_locker(&m_bid_suppression_power_mappings_mutex);
            auto bid_suppression_power_mappingsitor = bid_suppression_power_mappings.find(bid);
            if(bid_suppression_power_mappingsitor != bid_suppression_power_mappings.end())
            {
                this->bid_suppression_power_mappings.erase(bid_suppression_power_mappingsitor);
            }
        }
        {
            QWriteLocker _bid_interference_power_mappings_mutex_locker(&m_bid_interference_power_mappings_mutex);
            auto bid_interference_power_mappingsitor = bid_interference_power_mappings.find(bid);
            if(bid_interference_power_mappingsitor != bid_interference_power_mappings.end())
            {
                this->bid_interference_power_mappings.erase(bid_interference_power_mappingsitor);
            }
        }

        {
            QWriteLocker _commPhysics_mutex_locker(&m_commPhysics_mutex);

            auto _commPhysicsitor = m_commPhysics.find(bid);
            if(_commPhysicsitor != m_commPhysics.end())
            {
                this->m_commPhysics.erase(_commPhysicsitor);
            }
        }

        {
            QWriteLocker _commModsigStatus_mutex_locker(&m_commModsigStatus_mutex);

            auto _commModsigStatus_itor = m_commModsigStatus.find(bid);
            if(_commModsigStatus_itor != m_commModsigStatus.end())
            {
                this->m_commModsigStatus.erase(_commModsigStatus_itor);
            }
        }
    }
}

void CommPhysicalLayerServiceManager::init()
{
    m_commphysicallayerservice_id = gng::GengineCommon::generate_random_positive_uint64();

    m_publish_channel_commphysicallayerservice_sets_changed = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_COMMPHYSICALLAYERSERVICE_SETS_CHANGED_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
#ifndef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
    m_subscribe_process_status = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

#ifdef USING_TRANS_BY_ECAL
    // Subscribe to weather GeoJSON data from environment service
    m_subscribe_weather_geojson = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel("chl_weather_geojson", E_COMM_CHANNEL_DATE_TYPE_STRING);
    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_weather_geojson, [this](const COMM_CHANNEL_INFO& info, const std::string& data) {
        QJsonDocument doc = QJsonDocument::fromJson(QByteArray::fromStdString(data));
        if (doc.isObject()) {
            QJsonObject root = doc.object();
            if (root.value("type").toString() == "FeatureCollection") {
                this->updateWeatherPolygons(root.value("features").toArray());
            }
        }
    });
#endif


    m_subscribe_channel_agent_update_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::ProcessTransInfo::msg_Agent_Changed_array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTORHUB_AGENT_CHANGED_STR).c_str());

    m_publish_channel_agent_update_cluster_recv = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(std::string(ECAL_CHANNEL_GAEACTORHUB_AGENT_CHANGED_STR)+"_subscribe").c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

    m_agent_changed_sync_data_index = 0;
    publish_agent_update_index(m_agent_changed_sync_data_index);

    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_process_status,std::bind(&CommPhysicalLayerServiceManager::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));
    gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::ProcessTransInfo::msg_Agent_Changed_array>(m_subscribe_channel_agent_update_cluster,
                                                                                                                           std::bind(&CommPhysicalLayerServiceManager::deal_agent_changed_data_callback,
                                                                                                                                     this,
                                                                                                                                     std::placeholders::_1,
                                                                                                                                     std::placeholders::_2));
    std::stringstream ss;
    ss<<"publish commphysicallayerservice_sets_changed \n";
    ss<<"subscribe gaeactorhub_agent_changed \n";
    ss<<"subscribe gaector_process_status_changed \n";

    TRACE_LOG_PRINT_EX2(ss);
#endif

    UINT32 usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().commphysicallayer_threads : 1;

    std::cout<<" commphysicallayer_threads "<< usingThreads <<"\n";
    m_comm_physical_layer_processor = new threadpoolutils::ThreadPoolProcessor<tagPhysicallayerItem>(" comm_physical_layer_processor ", usingThreads);
    m_comm_physical_layer_processor->set_deal_event_func_callback(std::bind(&CommPhysicalLayerServiceManager::deal_physicallayer_event_callback, this,std::placeholders::_1));


    m_pStepEventDriver = new eventutils::SimParamUVEventDriver(this);
    m_pStepEventDriver->set_event_callback(std::bind(&CommPhysicalLayerServiceManager::eventdriver_callback,this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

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
        process_trigger_eventinfo.timeout = SettingsConfig::getInstance().commphylardealInterval();
        process_trigger_eventinfo.bEnableAdjustSpeed = false;
        process_trigger_eventinfo.bEnablePause = false;
        process_trigger_eventinfo.repeattimes = 0;
        process_trigger_eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_PROCESS_TRIGGER;
        process_trigger_eventinfo.peventpayload.m_itime = curtimestamp + SettingsConfig::getInstance().commphylardealInterval();

        m_pStepEventDriver->addevent_run(std::move(process_trigger_eventinfo));
#ifndef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
#ifdef USING_TRANS_BY_ECAL
        eventutils::tagEventInfo eventinfo_ecal_publish_process;
        eventinfo_ecal_publish_process.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
        eventinfo_ecal_publish_process.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
        eventinfo_ecal_publish_process.timeout = 50;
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

void CommPhysicalLayerServiceManager::update_agent_(const QJsonObject &agentinfo)
{
    bool operatetype = agentinfo.value("operatetype").toBool(false);
    auto agentid = agentinfo.value("agentid").toString().toULongLong();
    if(operatetype)
    {
        append(agentid);
//        std::cout<<" append  "<<agentid<< " taotal size: "<<agent_bids_.size()<<std::endl;
    }
    else
    {
        remove(agentid);
    }
}

void CommPhysicalLayerServiceManager::start()
{
    m_pStepEventDriver->setRunning_status(eventutils::E_RUNNING_STATUS_TYPE_START);
}

void CommPhysicalLayerServiceManager::stop()
{
    m_pStepEventDriver->setRunning_status(eventutils::E_RUNNING_STATUS_TYPE_STOP);
}

#ifndef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB

void CommPhysicalLayerServiceManager::deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata)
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


void CommPhysicalLayerServiceManager::publish_agent_update_index(const UINT64 &_agent_changed_sync_data_index)
{
    QJsonObject jsonobj;
    jsonobj.insert("src",QString::fromStdString(gaeacomm::ConnectionRedis::get_commphysicallayerservice_sets()+"_subscribe"));
    jsonobj.insert("index",(INT32)_agent_changed_sync_data_index);
    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);

    gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_agent_update_cluster_recv, val.toStdString());
}
#endif

void CommPhysicalLayerServiceManager::deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata)
{
    ::msg::ProcessTransInfo::msg_Agent_Changed_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_Agent_Changed_array *>(pdata);
    if(pmsg)
    {
        if(m_agent_changed_sync_data_index != pmsg->publish_info().sync_pack_index())
        {
            m_agent_changed_sync_data_index = pmsg->publish_info().sync_pack_index();
#ifndef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
            publish_agent_update_index(m_agent_changed_sync_data_index);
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
                    update_agent_(jsonobj);
                }
            }
        }
    }
}

void CommPhysicalLayerServiceManager::eventdriver_callback(eventparam::event_param_base *pParam, const UINT64 &event_id, const E_EVENT_TYPE_ID &eventtype)
{
    eventutils::sync_simparam_event_driver_speed(m_pStepEventDriver);
    switch (eventtype) {
    case E_EVENT_TYPE_ID_PROCESS_TRIGGER:
    {
//#ifdef USING_TRANS_BY_ECAL
//        gaeacomm::GaeaComm::getInstance().conn_channel().reset_proto_array_channel(E_TRANS_MSG_TYPE_UPDATEEDGE_PUBLISH);
//#endif
        QReadLocker locker(&m_agent_bids_mutex);
        auto itor = agent_bids_.begin();
        quint64 total_agents = 0;
        quint64 appended_agents = 0;
        quint64 attached_skipped = 0;
        while(itor != agent_bids_.end())
        {
            total_agents++;
            if(!gaeacomm::GaeaComm::getInstance().conn_channel().is_agent_attached(itor->first))
            {
                tagPhysicallayerItem _tagPhysicallayerItem{E_EVENT_PROCESS_TYPE_PHYSICALLAYER,
                                                           itor->first};
                m_comm_physical_layer_processor->appendEvent(std::move(_tagPhysicallayerItem));
                appended_agents++;
            }
            else
            {
                attached_skipped++;
            }
            itor++;
        }
        if(total_agents > 0)
        {
            append_lavic_ooda_chain_log(QStringLiteral("commphy_process_trigger"),
                                        QStringLiteral("total=%1 appended=%2 attached_skipped=%3")
                                            .arg(total_agents)
                                            .arg(appended_agents)
                                            .arg(attached_skipped));
        }
    }
    break;
#ifndef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
    case E_EVENT_TYPE_ID_ECAL_PUBLISH_PROCESS:
    {
#ifdef USING_TRANS_BY_ECAL
        tagPhysicallayerItem _tagPhysicallayerItem{E_EVENT_PROCESS_TYPE_ECAL_PUBLISH,
                                                   0};
        m_comm_physical_layer_processor->appendEvent(std::move(_tagPhysicallayerItem));

#endif
    }
    break;
#endif
    case E_EVENT_TYPE_ID_OODA_UPDATE:
    {
        tagPhysicallayerItem _tagPhysicallayerItem{E_EVENT_PROCESS_TYPE_OODA_UPDATE,
                                                   0};
        m_comm_physical_layer_processor->appendEvent(std::move(_tagPhysicallayerItem));
    }
    break;
    default:break;
    }
}

void CommPhysicalLayerServiceManager::deal_physicallayer_event_callback(const tagPhysicallayerItem &eventdata)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    switch (eventdata.m_process_type) {
    case E_EVENT_PROCESS_TYPE_PHYSICALLAYER:
    {
        // 1. 扫描agent_bids_里面的所有bid

        QReadLocker locker(&m_agent_bids_mutex);
#ifndef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
        {
            update_agent_bid_Physics(eventdata.m_agent_id);
        }
#endif

        auto itor = agent_bids_.find(eventdata.m_agent_id);
        if(itor != agent_bids_.end())
        {
            QReadLocker _commPhysics_mutex_locker(&m_commPhysics_mutex);
            auto _commPhysics_itor = m_commPhysics.find(eventdata.m_agent_id);
            if(_commPhysics_itor != m_commPhysics.end())
            {
                const tagCommPhysics& _tagCommPhysics = _commPhysics_itor->second;
                if(!_tagCommPhysics.m_Physics.empty())
                {
                    deal_agent_physicallayer(eventdata.m_agent_id, _tagCommPhysics);
                }
            }
        }
    }break;
    case E_EVENT_PROCESS_TYPE_OODA_UPDATE:
    {
        gaeacomm::ConnectionRedis::getInstance().update_ooda_trigger();
    }
    break;
#ifndef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
    case E_EVENT_PROCESS_TYPE_ECAL_PUBLISH:
    {
#ifdef USING_TRANS_BY_ECAL
        gaeacomm::GaeaComm::getInstance().conn_channel().publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATEEDGE_PUBLISH);
#endif
    }
    break;
#endif
    default:
        break;
    }
}

void CommPhysicalLayerServiceManager::update_power_and_noise(const UINT64 &aid,
                                                              const UINT64 &bid,
                                                              const QString &modsig,
                                                              double power_after_loss,
                                                              double noise_power)
{
    noise_power = noise_power < 1E-30 ? 1E-30 : noise_power;
    QWriteLocker _bid_modsig_aid_pwr_noise_mappings_mutex_locker(&m_bid_modsig_aid_pwr_noise_mappings_mutex);
    if (this->bid_modsig_aid_pwr_noise_mappings.contains(bid)) {
        if (this->bid_modsig_aid_pwr_noise_mappings[bid].contains(modsig)) {
            auto& tuple = this->bid_modsig_aid_pwr_noise_mappings[bid][modsig];
            std::get<1>(tuple) = power_after_loss;
            std::get<2>(tuple) = noise_power;
        } else {
            this->bid_modsig_aid_pwr_noise_mappings[bid].insert(modsig, std::make_tuple(aid, power_after_loss, noise_power));
        }
    } else {
        QHash<QString, std::tuple<UINT64, double, double>> h;
        h.insert(modsig, std::make_tuple(aid, power_after_loss, 1.0e-12));
        this->bid_modsig_aid_pwr_noise_mappings.insert(bid, h);
    }
}


void CommPhysicalLayerServiceManager::reset_power_interference(const UINT64& bid)
{
    QWriteLocker _bid_interference_power_mappings_mutex_locker(&m_bid_interference_power_mappings_mutex);
    auto itor = bid_interference_power_mappings.find(bid);
    if(itor != bid_interference_power_mappings.end())
    {
        itor->second = 0;
    }

}

void CommPhysicalLayerServiceManager::reset_power_suppression(const UINT64 &bid)
{
    QWriteLocker _bid_suppression_power_mappings_mutex_locker(&m_bid_suppression_power_mappings_mutex);
    auto itor = bid_suppression_power_mappings.find(bid);
    if(itor != bid_suppression_power_mappings.end())
    {
        itor->second = 0;
    }
}

void CommPhysicalLayerServiceManager::add_power_interference(const UINT64& bid, const double& interference_power)
{
    QWriteLocker _bid_interference_power_mappings_mutex_locker(&m_bid_interference_power_mappings_mutex);
    auto itor = bid_interference_power_mappings.find(bid);
    if(itor == bid_interference_power_mappings.end())
    {
        this->bid_interference_power_mappings.insert(std::make_pair(bid, interference_power));
    }
    else
    {
        itor->second += interference_power;
    }
}

void CommPhysicalLayerServiceManager::add_power_suppression(const UINT64& bid, const double& suppression_power)
{
    QWriteLocker _bid_suppression_power_mappings_mutex_locker(&m_bid_suppression_power_mappings_mutex);
    auto itor = bid_suppression_power_mappings.find(bid);
    if(itor == bid_suppression_power_mappings.end())
    {
        this->bid_suppression_power_mappings.insert(std::make_pair(bid, suppression_power));
    }
    else
    {
        itor->second += suppression_power;
    }
}

double CommPhysicalLayerServiceManager::get_SNR(const UINT64& aid, const UINT64& bid, const QString &modsig)
{    
    QReadLocker _bid_modsig_aid_pwr_noise_mappings_mutex_locker(&m_bid_modsig_aid_pwr_noise_mappings_mutex);
    if (this->bid_modsig_aid_pwr_noise_mappings.contains(bid) && this->bid_modsig_aid_pwr_noise_mappings[bid].contains(modsig)) {
        const auto& tuple = this->bid_modsig_aid_pwr_noise_mappings[bid][modsig];
        const auto power_epsilon = 1.0E-30;
        auto power = std::get<1>(tuple) + power_epsilon;
        auto noise = std::get<2>(tuple);
        noise = noise < power_epsilon ? power_epsilon : noise;
        double val = 10.0 * std::log10(power / noise);
        return cmmstk::CommClusterCommon::canonical_snr_correction(val);
    } else {
        return 0.0;
    }


}

double CommPhysicalLayerServiceManager::get_SINR(const UINT64& aid, const UINT64& bid, const QString &modsig)
{
    auto interf_power = 0.0;
    {
        QReadLocker _bid_interference_power_mappings_mutex_locker(&m_bid_interference_power_mappings_mutex);
        if (this->bid_interference_power_mappings.find(bid) != this->bid_interference_power_mappings.end())
        {
            interf_power += this->bid_interference_power_mappings[bid];
        }
    }
    {
        QReadLocker _bid_suppression_power_mappings_mutex_locker(&m_bid_suppression_power_mappings_mutex);
        if (this->bid_suppression_power_mappings.find(bid) != this->bid_suppression_power_mappings.end())
        {
            interf_power += this->bid_suppression_power_mappings[bid];
        }
    }
    {
        QReadLocker _bid_modsig_aid_pwr_noise_mappings_mutex_locker(&m_bid_modsig_aid_pwr_noise_mappings_mutex);
        if (this->bid_modsig_aid_pwr_noise_mappings.contains(bid) && this->bid_modsig_aid_pwr_noise_mappings[bid].contains(modsig)) {
            auto& tuple = this->bid_modsig_aid_pwr_noise_mappings[bid][modsig];
            const auto power_epsilon = 1.0E-30;
            auto power = std::get<1>(tuple) + power_epsilon;
            auto noise = std::get<2>(tuple);
            noise = noise < power_epsilon ? power_epsilon : noise;
            double val = 10.0 * std::log10(power / (noise + interf_power));
            return cmmstk::CommClusterCommon::canonical_snr_correction(val);
        } else {
            return 0.0;
        }
    }
}

void CommPhysicalLayerServiceManager::update_agent_bid_Physics(const uint64_t &agentid)
{

    auto updateAgentCommPhysics=[&](std::unordered_map<QString, gaeacomm::tagPhysics>& agent_bid_tagPhysics,
                                     QString& iffcode,
                                     QStringList& _clusterCodes)
    {
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        QJsonObject agent_bid_commstack_obj;
        QJsonObject patternAgentsitemobj;
#ifdef USING_TRANS_BY_ECAL
        auto commstack_val = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_commstackconfig(agentid);
        if(commstack_val.has_value())
        {
            agent_bid_commstack_obj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(commstack_val.value()));
        }

        auto patternAgentsitemobj_val = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_patterndata(agentid);
        if(patternAgentsitemobj_val.has_value())
        {
            patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(patternAgentsitemobj_val.value()));
        }
#else
        std::string agent_bid_commstack_str;
        RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(agentid).toStdString(), PLACEHOLDER_COMMSTACKCFG_FIELD_STR, agent_bid_commstack_str);
        agent_bid_commstack_obj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(agent_bid_commstack_str));

        std::string agent_bid_pattern_str;
        RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(agentid).toStdString(), PLACEHOLDER_PATTERN_FIELD_STR, agent_bid_pattern_str);

        patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(agent_bid_pattern_str));
#endif

        if(agent_bid_commstack_obj.contains("commStacks") && agent_bid_commstack_obj.value("commStacks").isArray())
        {
            auto commStacks = agent_bid_commstack_obj.value("commStacks").toArray();
            for(auto commStacksitem:commStacks)
            {
                auto commStacksitemobj = commStacksitem.toObject();
                if(commStacksitemobj.contains("commStackKey") && commStacksitemobj.value("commStackKey").isString() &&
                    commStacksitemobj.contains("physics") && commStacksitemobj.value("physics").isObject())
                {
                    auto commStackKey = commStacksitemobj.value("commStackKey").toString();

                    auto physics = commStacksitemobj.value("physics").toObject();
                    gaeacomm::tagPhysics _tagPhysics{
                        (UINT8)physics.value("emgwpty").toInt(),
                        (UINT8)physics.value("sndwpty").toInt(),
                        physics.value("frqmean").toDouble(),
                        physics.value("frqvarn").toDouble(),
                        physics.value("frqdist").toInt(),
                        physics.value("wavescale").toDouble(),
                        (UINT8)physics.value("frqusage").toInt(),
                        (UINT8)physics.value("wavesndrcv").toInt(),
                        physics.value("pwr_watts").toDouble(),
                        physics.value("ppgt_mdl").toInt(),
                        (UINT8)physics.value("gaingraph").toInt(0)
                    };
                    agent_bid_tagPhysics.insert(std::make_pair(std::move(commStackKey),std::move(_tagPhysics)));
                }
            }
        }

        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

        iffcode = patternAgentsitemobj.value("iffcode").toString("");
        auto clusterCodesjsa = patternAgentsitemobj.value("clusterCodes").toArray();
        for(auto item:clusterCodesjsa)
        {
            _clusterCodes.append(item.toString());
        }
    };
    QWriteLocker locker(&m_commPhysics_mutex);
    auto itor = m_commPhysics.find(agentid);
    if(itor == m_commPhysics.end())
    {
        std::unordered_map<QString, gaeacomm::tagPhysics> agent_bid_tagPhysics;
        QString iffcode;        
        QStringList _clusterCodes;
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        updateAgentCommPhysics(agent_bid_tagPhysics, iffcode, _clusterCodes);
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        tagCommPhysics _tagCommPhysics{std::move(agent_bid_tagPhysics), std::move(iffcode), std::move(_clusterCodes)};
        m_commPhysics.insert(std::make_pair(agentid, std::move(_tagCommPhysics)));

        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    }
    else
    {
        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        std::unordered_map<QString, gaeacomm::tagPhysics> &agent_bid_tagPhysics = itor->second.m_Physics;
        bool isNeedUpdate = false;
        QString &iffcode = itor->second.m_iffcode;
        QStringList &_clusterCodes = itor->second.m_clusterCodes;
        if(agent_bid_tagPhysics.empty() || iffcode.isEmpty())
        {
            isNeedUpdate = true;
            _clusterCodes.clear();
        }
        if(isNeedUpdate)
        {
            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            updateAgentCommPhysics(agent_bid_tagPhysics, iffcode, _clusterCodes);
            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        }
    }
}

void CommPhysicalLayerServiceManager::reset()
{
    QWriteLocker locker(&m_agent_bids_mutex);
    auto itor = agent_bids_.begin();
    while(itor != agent_bids_.end())
    {
        m_pStepEventDriver->stop_clearevent(itor->second);
        {
            {
                QWriteLocker _bid_suppression_power_mappings_mutex_locker(&m_bid_suppression_power_mappings_mutex);
                auto bid_suppression_power_mappingsitor = bid_suppression_power_mappings.find(itor->first);
                if(bid_suppression_power_mappingsitor != bid_suppression_power_mappings.end())
                {
                    this->bid_suppression_power_mappings.erase(bid_suppression_power_mappingsitor);
                }
            }
            {
                QWriteLocker _bid_interference_power_mappings_mutex_locker(&m_bid_interference_power_mappings_mutex);
                auto bid_interference_power_mappingsitor = bid_interference_power_mappings.find(itor->first);
                if(bid_interference_power_mappingsitor != bid_interference_power_mappings.end())
                {
                    this->bid_interference_power_mappings.erase(bid_interference_power_mappingsitor);
                }
            }

            {
                QWriteLocker _commPhysics_mutex_locker(&m_commPhysics_mutex);

                auto _commPhysicsitor = m_commPhysics.find(itor->first);
                if(_commPhysicsitor != m_commPhysics.end())
                {
                    this->m_commPhysics.erase(_commPhysicsitor);
                }
            }

            {
                QWriteLocker _commModsigStatus_mutex_locker(&m_commModsigStatus_mutex);
                auto _commModsigStatus_itor = m_commModsigStatus.find(itor->first);
                if(_commModsigStatus_itor != m_commModsigStatus.end())
                {
                    this->m_commModsigStatus.erase(_commModsigStatus_itor);
                }
            }
        }
        itor++;

    }
    agent_bids_.clear();
    deal_status_to_gaeactor_hub_manager(true);
#ifdef USING_TRANS_BY_ECAL
    gaeacomm::GaeaComm::getInstance().conn_channel().resetdb();
#endif

    gaeacomm::ConnectionRedis::getInstance().reset_ooda_update_frames();
#ifndef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
    m_agent_changed_sync_data_index = 0;
    publish_agent_update_index(m_agent_changed_sync_data_index);
#endif
    std::cout<<"reset---------------------------------\n";
}

void CommPhysicalLayerServiceManager::deal_status_to_gaeactor_hub_manager(bool bStatus)
{
    QJsonObject jsonobj;
    jsonobj.insert("infotype","commphysicallayerservice_update");
    jsonobj.insert("operatetype",bStatus);
    jsonobj.insert("commphysicallayerserviceid",get_redis_commphysicallayerservice_key());
    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);

    RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_commphysicallayerservice_sets(), get_redis_commphysicallayerservice_channel().toStdString(),val.toStdString());

    gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_commphysicallayerservice_sets_changed, val.toStdString());
}


QString CommPhysicalLayerServiceManager::get_redis_commphysicallayerservice_key()
{
    return QString::number(m_commphysicallayerservice_id);
}

QString CommPhysicalLayerServiceManager::get_redis_commphysicallayerservice_channel()
{
    return "commphysicallayerservice_"+QString::fromStdString(SettingsConfig::getInstance().getHostName())+"_"+get_redis_commphysicallayerservice_key();
}


void CommPhysicalLayerServiceManager::deal_agent_physicallayer(const uint64_t &agentbid, const tagCommPhysics& _tagCommPhysics)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    
    // 1. Collect all potential source agents (Aids) and their physics info
    AidsPhysicsMap aidsPhysics;
    collectAidsPhysics(agentbid, aidsPhysics);

    // 2. Process each source agent (Aid)
    const auto& bPhysMap = _tagCommPhysics.m_Physics;
    const auto& bIff = _tagCommPhysics.m_iffcode;
    const auto& bClusters = _tagCommPhysics.m_clusterCodes;

    // Reset interference/suppression power for this calculation cycle
    this->reset_power_interference(agentbid);
    this->reset_power_suppression(agentbid);

    quint64 link_evaluated_count = 0;
    quint64 link_matched_count = 0;
    quint64 echosense_evaluated_count = 0;
    quint64 echosense_matched_count = 0;
    quint64 detection_evaluated_count = 0;
    quint64 detection_matched_count = 0;
    quint64 friendly_detection_suppressed_count = 0;

    auto markLinkConfirmed = [&](UINT64 aid, UINT64 modsig, UINT8 usage) {
        QWriteLocker locker(&m_commModsigStatus_mutex);
        auto statusIt = m_commModsigStatus.find(agentbid);
        if(statusIt == m_commModsigStatus.end())
        {
            return;
        }
        auto& statusInfo = statusIt->second.m_status_aid_modsig[aid][modsig];
        statusInfo.invalidcout = 0;
        statusInfo.bValid = true;
        statusInfo.linkValid = true;
        statusInfo.observed_current = true;
        statusInfo.explicit_remove = false;
        statusInfo.frequseage = usage;
    };

    for (const auto& [aid, aidData] : aidsPhysics) {
        const auto& [aIff, aClusters, smdList] = aidData;
        const bool sameIff = !aIff.isEmpty() && aIff == bIff;

        // Check against all physics configurations of the receiver (Bid)
        for (const auto& [bKey, bPhys] : bPhysMap) {
            
            for (auto& smd : const_cast<std::list<gaeacomm::tagSmd>&>(smdList)) {
                const auto usage = smd._tagPhysics.frqusage;
                if(sameIff &&
                   (usage == ifldmd::WAVE_PTY_USAGE_DETECTION ||
                    usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE ||
                    usage == ifldmd::WAVE_PTY_USAGE_EXPLOSION))
                {
                    // IFF is already available here, before an edge can create
                    // an ADD/UPDATE event.  Suppressing the edge at the physical
                    // layer also closes the startup window in which hub-side
                    // runtime-agent metadata has not been loaded yet.
                    friendly_detection_suppressed_count++;
                    continue;
                }
                
                // Physics overlap check (frequency range, etc.)
                if (!gaeacomm::ConnectionGraph::is_physics_overlapping(bPhys, smd._tagPhysics)) {
                    continue;
                }

                QString modsigId = QString::number(smd.modsig_id);
                auto& aPhys = smd._tagPhysics;
                
                double pwrAfterLoss = 0.0;
                double pwrNoise = 0.0;
                double freqB = 0.0;
                
                // Calculate link budget
                bool isFreqMatch = calculateLinkPower(agentbid, aid, aIff, bIff, smd, bPhys, 
                                                    pwrAfterLoss, pwrNoise, freqB);
                link_evaluated_count++;
                if(aPhys.frqusage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
                {
                    echosense_evaluated_count++;
                }
                else if(aPhys.frqusage == ifldmd::WAVE_PTY_USAGE_DETECTION)
                {
                    detection_evaluated_count++;
                }

                if (isFreqMatch) {
                    link_matched_count++;
                    if(aPhys.frqusage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
                    {
                        echosense_matched_count++;
                    }
                    else if(aPhys.frqusage == ifldmd::WAVE_PTY_USAGE_DETECTION)
                    {
                        detection_matched_count++;
                    }
                    markLinkConfirmed(aid, smd.modsig_id, aPhys.frqusage);

                    // Apply power to interference or signal maps based on usage
                    switch (aPhys.frqusage) {
                        case ifldmd::WAVE_PTY_USAGE_SUPRESSOR:
                            add_power_suppression(agentbid, pwrAfterLoss);
                            break;
                        case ifldmd::WAVE_PTY_USAGE_INTFERNCE:
                            add_power_interference(agentbid, pwrAfterLoss);
                            break;
                        case ifldmd::WAVE_PTY_USAGE_DETECTION:
                        case ifldmd::WAVE_PTY_USAGE___COMM___:
                        case ifldmd::WAVE_PTY_USAGE_ECHOSENSE:
                            update_power_and_noise(aid, agentbid, modsigId, pwrAfterLoss, pwrNoise);
                            break;
                    }
                }

                // Update edge info only for communication/detection/echo
                if (aPhys.frqusage != ifldmd::WAVE_PTY_USAGE_SUPRESSOR && 
                    aPhys.frqusage != ifldmd::WAVE_PTY_USAGE_INTFERNCE) {
                    
                    updateAndPublishEdge(aid, agentbid, modsigId, aIff, bIff, 
                                       aClusters, bClusters, freqB, smd, isFreqMatch, aPhys.frqusage);
                }
            }
        }
    }

    append_lavic_ooda_chain_log(QStringLiteral("commphy_link_eval_summary"),
                                QStringLiteral("bid=%1 evaluated=%2 matched=%3 echosense_eval=%4 echosense_match=%5 detection_eval=%6 detection_match=%7 friendly_detection_suppressed=%8 aids=%9")
                                    .arg(agentbid)
                                    .arg(link_evaluated_count)
                                    .arg(link_matched_count)
                                    .arg(echosense_evaluated_count)
                                    .arg(echosense_matched_count)
                                    .arg(detection_evaluated_count)
                                    .arg(detection_matched_count)
                                    .arg(friendly_detection_suppressed_count)
                                    .arg(static_cast<qulonglong>(aidsPhysics.size())));

    // 3. Clean up invalid or stale connections
    cleanupInvalidConnections(agentbid);
}

void CommPhysicalLayerServiceManager::collectAidsPhysics(UINT64 agentbid, AidsPhysicsMap& aidsPhysics)
{
    EASY_FUNCTION(profiler::colors::LightGreen)
    quint64 scanned_connections = 0;
    quint64 valid_connections = 0;
    quint64 remove_connections = 0;
    quint64 processed_connections = 0;
    quint64 processed_echosense = 0;
    quint64 processed_detection = 0;
    
    // Ensure ModsigStatus entry exists
    {
        QWriteLocker locker(&m_commModsigStatus_mutex);
        if (m_commModsigStatus.find(agentbid) == m_commModsigStatus.end()) {
            m_commModsigStatus.insert({agentbid, tagCommModsigStatus()});
        }
        m_commModsigStatus.at(agentbid).reset_status_aid_modsig();
    }

    auto markRemovedConn = [&](const gaeacomm::SensingConnection& sc) {
        QWriteLocker locker(&m_commModsigStatus_mutex);
        auto& statusMap = m_commModsigStatus.at(agentbid).m_status_aid_modsig;
        auto& statusInfo = statusMap[sc.agnt_aid_][sc.modsig_];
        if(!statusInfo.explicit_remove)
        {
            statusInfo.invalidcout = 0;
        }
        statusInfo.bValid = false;
        statusInfo.linkValid = false;
        statusInfo.observed_current = true;
        statusInfo.explicit_remove = true;
        statusInfo.frequseage = sc.frq_usg_;
        statusInfo.sensing_connection = sc;
        statusInfo.has_sensing_connection = true;
    };

    auto rememberConn = [&](const gaeacomm::SensingConnection& sc) {
        QWriteLocker locker(&m_commModsigStatus_mutex);
        auto& statusMap = m_commModsigStatus.at(agentbid).m_status_aid_modsig;
        auto& statusInfo = statusMap[sc.agnt_aid_][sc.modsig_];
        statusInfo.bValid = true;
        statusInfo.observed_current = false;
        statusInfo.explicit_remove = false;
        statusInfo.frequseage = sc.frq_usg_;
        statusInfo.sensing_connection = sc;
        statusInfo.has_sensing_connection = true;
    };

    auto markConnPhysicsReady = [&](const gaeacomm::SensingConnection& sc) {
        QWriteLocker locker(&m_commModsigStatus_mutex);
        auto& statusMap = m_commModsigStatus.at(agentbid).m_status_aid_modsig;
        auto& statusInfo = statusMap[sc.agnt_aid_][sc.modsig_];
        statusInfo.observed_current = true;
        statusInfo.frequseage = sc.frq_usg_;
        statusInfo.sensing_connection = sc;
        statusInfo.has_sensing_connection = true;
    };

#ifdef USING_TRANS_BY_ECAL
    std::vector<UINT64> queryIds = {agentbid};
    auto sensingConns = gaeacomm::GaeaComm::getInstance().conn_channel().getSensingConnectiones(queryIds);
    
    // Lambda to process single connection
    auto processConn = [&](const gaeacomm::SensingConnection& sc) {
        // ... (Logic extracted from get_agent_aid_Physics lambda) ...
        // Note: For brevity in this refactor step, assuming we reuse the logic.
        // In full implementation, we would move the parsing logic here.
        
        // Fetch pattern data
        auto patternStr = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_patterndata(sc.agnt_aid_);
        if (!patternStr.has_value()) return;
        
        auto patternObj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(patternStr.value()));
        QString aIff = patternObj.value("iffcode").toString();
        QStringList aClusters;
        for (auto item : patternObj.value("clusterCodes").toArray()) {
            aClusters.append(item.toString());
        }

        auto modsigVal = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_modsig_fields(sc.agnt_aid_);
        if (!modsigVal.has_value()) return;

        for (const auto& [key, val] : modsigVal.value()) {
            auto parts = QString::fromStdString(key).split("_");
            if (parts.size() != 3) continue;
            
            if (parts.at(2).toULongLong() != sc.modsig_) continue;

            auto smdObj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(val));
            gaeacomm::tagPhysics phys{
                (UINT8)smdObj.value("emgwpty").toInt(),
                (UINT8)smdObj.value("sndwpty").toInt(),
                smdObj.value("frqmean").toDouble(),
                smdObj.value("frqvarn").toDouble(),
                smdObj.value("frqdist").toInt(),
                smdObj.value("wavescale").toDouble(),
                (UINT8)smdObj.value("frqusage").toInt(),
                (UINT8)smdObj.value("wavesndrcv").toInt(),
                smdObj.value("pwr_watts").toDouble(),
                smdObj.value("ppgt_mdl").toInt(),
                (UINT8)smdObj.value("gaingraph").toInt()
            };

            gaeacomm::tagSmd smd{std::move(phys), parts.at(1).toULongLong(), sc.modsig_,
                               sc.direction_pitch_, sc.direction_azimuth_,
                               sc.alon_, sc.alat_, sc.ahgt_, sc.aref_, sc.asim_timestamp_,
                               sc.blon_, sc.blat_, sc.bhgt_, sc.bref_, sc.bsim_timestamp_,
                               sc.distab_, sc.timestamp_};

            if (aidsPhysics.find(sc.agnt_aid_) == aidsPhysics.end()) {
                aidsPhysics[sc.agnt_aid_] = std::make_tuple(aIff, aClusters, std::list<gaeacomm::tagSmd>{});
            }
            
            auto& list = std::get<2>(aidsPhysics[sc.agnt_aid_]);
            if (smd._tagPhysics.frqusage == ifldmd::WAVE_PTY_USAGE_SUPRESSOR ||
                smd._tagPhysics.frqusage == ifldmd::WAVE_PTY_USAGE_INTFERNCE) {
                list.push_front(std::move(smd));
            } else {
                list.push_back(std::move(smd));
            }
            markConnPhysicsReady(sc);
            processed_connections++;
            if(sc.frq_usg_ == ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
            {
                processed_echosense++;
            }
            else if(sc.frq_usg_ == ifldmd::WAVE_PTY_USAGE_DETECTION)
            {
                processed_detection++;
            }

        }
    };

    for (const auto& [bid, modsigMap] : sensingConns) {
        for (const auto& [modsigId, aidMap] : modsigMap) {
            for (const auto& [aid, sc] : aidMap) {
                scanned_connections++;
                bool bValid = (sc.bvalid_ != (INT32)E_EVENT_MODE_REMOVE);
                if (bValid) {
                    valid_connections++;
                    rememberConn(sc);
                    processConn(sc);
                }
                else
                {
                    remove_connections++;
                    markRemovedConn(sc);
                }
            }
        }
    }
#else
    // Redis implementation (simplified for brevity, mirroring original logic)
    std::unordered_map<QString, std::string> modsigMap;
    RedisManager::getInstance().get_hash_map(gaeacomm::ConnectionGraph::get_sensing_hash_bid_head_key(agentbid).toStdString(), modsigMap);
    auto prefix = gaeacomm::ConnectionGraph::get_sensing_hash_field_modsig_head();

    for (const auto& [key, val] : modsigMap) {
        std::unordered_map<QString, std::string> connMap;
        RedisManager::getInstance().get_hash_map(val, connMap);
        
        for (const auto& [connKey, connVal] : connMap) {
            if (connVal.size() != sizeof(gaeacomm::SensingConnection)) continue;
            
            gaeacomm::SensingConnection sc;
            memcpy(&sc, connVal.c_str(), sizeof(gaeacomm::SensingConnection));
            scanned_connections++;

            if (sc.bvalid_ != (INT32)E_EVENT_MODE_REMOVE) {
                valid_connections++;
                rememberConn(sc);
                // Reuse the same processing logic as above (or call a shared helper)
                // For this refactor, we'll just replicate the core fetch:
                
                std::string patternStr;
                RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(sc.agnt_aid_).toStdString(), PLACEHOLDER_PATTERN_FIELD_STR, patternStr);
                auto patternObj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(patternStr));
                
                QString aIff = patternObj.value("iffcode").toString();
                QStringList aClusters;
                for (auto item : patternObj.value("clusterCodes").toArray()) aClusters.append(item.toString());

                // Fetch Modsigs
                auto modsigs = RedisManager::getInstance().get_hscan_match_key(gaeacomm::ConnectionRedis::get_attach_hash_head_key(sc.agnt_aid_).toStdString(), PLACEHOLDER_MODSIG_FIELD_STR);
                
                auto modsigPrefix = QString(PLACEHOLDER_MODSIG_FIELD_STR) + "_";
                for (const auto& [mKey, mVal] : modsigs) {
                    QString mStr = mKey.mid(modsigPrefix.size());
                    auto parts = mStr.split("_");
                    if (parts.size() != 2) continue;
                    if (parts.at(1).toULongLong() != sc.modsig_) continue;

                    auto smdObj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(mVal));
                    gaeacomm::tagPhysics phys{
                        (UINT8)smdObj.value("emgwpty").toInt(),
                        (UINT8)smdObj.value("sndwpty").toInt(),
                        smdObj.value("frqmean").toDouble(),
                        smdObj.value("frqvarn").toDouble(),
                        smdObj.value("frqdist").toInt(),
                        smdObj.value("wavescale").toDouble(),
                        (UINT8)smdObj.value("frqusage").toInt(),
                        (UINT8)smdObj.value("wavesndrcv").toInt(),
                        smdObj.value("pwr_watts").toDouble(),
                        smdObj.value("ppgt_mdl").toInt(),
                        (UINT8)smdObj.value("gaingraph").toInt()
                    };
                    
                    gaeacomm::tagSmd smd{std::move(phys), parts.at(0).toULongLong(), sc.modsig_,
                                       sc.direction_pitch_, sc.direction_azimuth_,
                                       sc.alon_, sc.alat_, sc.ahgt_, sc.aref_, sc.asim_timestamp_,
                                       sc.blon_, sc.blat_, sc.bhgt_, sc.bref_, sc.bsim_timestamp_,
                                       sc.distab_, sc.timestamp_};

                    if (aidsPhysics.find(sc.agnt_aid_) == aidsPhysics.end()) {
                        aidsPhysics[sc.agnt_aid_] = std::make_tuple(aIff, aClusters, std::list<gaeacomm::tagSmd>{});
                    }
                    std::get<2>(aidsPhysics[sc.agnt_aid_]).push_back(std::move(smd));
                    markConnPhysicsReady(sc);
                    processed_connections++;
                    if(sc.frq_usg_ == ifldmd::WAVE_PTY_USAGE_ECHOSENSE)
                    {
                        processed_echosense++;
                    }
                    else if(sc.frq_usg_ == ifldmd::WAVE_PTY_USAGE_DETECTION)
                    {
                        processed_detection++;
                    }

                }
            }
            else
            {
                remove_connections++;
                markRemovedConn(sc);
            }
        }
    }
#endif
    quint64 smd_count = 0;
    for(const auto& aid_item : aidsPhysics)
    {
        smd_count += static_cast<quint64>(std::get<2>(aid_item.second).size());
    }
    append_lavic_ooda_chain_log(QStringLiteral("commphy_collect_sensing"),
                                QStringLiteral("bid=%1 scanned=%2 valid=%3 remove=%4 processed=%5 echosense=%6 detection=%7 aids=%8 smds=%9")
                                    .arg(agentbid)
                                    .arg(scanned_connections)
                                    .arg(valid_connections)
                                    .arg(remove_connections)
                                    .arg(processed_connections)
                                    .arg(processed_echosense)
                                    .arg(processed_detection)
                                    .arg(static_cast<qulonglong>(aidsPhysics.size()))
                                    .arg(smd_count));
}

bool CommPhysicalLayerServiceManager::calculateLinkPower(UINT64 bid, UINT64 aid,
                                                       const QString& aIff, const QString& bIff,
                                                       gaeacomm::tagSmd& smd, const gaeacomm::tagPhysics& bPhys,
                                                       double& pwrAfterLoss, double& pwrNoise, double& freqB)
{
    EASY_FUNCTION(profiler::colors::Blue)
    
    auto& aPhys = smd._tagPhysics;
    
    // 1. Gain Graph setup
    ggph::GainGraphBase* gg = nullptr;
    {
        QWriteLocker locker(&m_modsig_gaingraphs_mutex);
        if (modsig_gaingraphs_.contains(smd.modsig_id)) {
            gg = modsig_gaingraphs_.value(smd.modsig_id);
        } else {
            gg = ggph::GainGraphFactory::build_gaingraph_default();
            modsig_gaingraphs_.insert(smd.modsig_id, gg);
        }
    }

    // 2. Frequency Hopping setup (A & B)
    frqdst::FreqHoppingBase* frqhpA = nullptr;
    frqdst::FreqHoppingBase* frqhpB = nullptr;
    QString aidModsig = QString("%1~%2").arg(aid).arg(smd.modsig_id);
    QString bidModsig = QString("%1~%2").arg(bid).arg(smd.modsig_id);

    auto setupFreqHopping = [&](const QString& key, int dist, const QString& iff, frqdst::FreqHoppingBase*& ptr) {
        QWriteLocker locker(&m_modsig_freqhoppings_mutex);
        if (modsig_freqhoppings_.contains(key)) {
            ptr = modsig_freqhoppings_.value(key);
        } else {
            ptr = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(dist);
            if (!ptr) ptr = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(1);
            ptr->initialize();
            ptr->reseed_prng_seedcode(iff);
            modsig_freqhoppings_.insert(key, ptr);
        }
    };

    setupFreqHopping(aidModsig, aPhys.frqdist, aIff, frqhpA);
    setupFreqHopping(bidModsig, bPhys.frqdist, bIff, frqhpB);

    // 3. Frequency Probe & Check
    auto epoch = QDateTime::currentMSecsSinceEpoch();
    auto freqTupleA = frqhpA->probe_frequency(epoch);
    auto freqTupleB = frqhpB->probe_frequency(epoch);
    
    freqB = std::get<frqdst::FSI_FREQUENCY>(freqTupleB);
    
    if (!frqdst::FreqHoppingBase::check_freqA_in_freqB(freqTupleA, freqTupleB)) {
        return false;
    }

    // 4. Calculate Link Budget
    const auto& alon = smd.alon_; const auto& alat = smd.alat_; const auto& ahgt = smd.ahgt_;
    const auto& blon = smd.blon_; const auto& blat = smd.blat_; const auto& bhgt = smd.bhgt_;

    auto azimuth = iagnt::InstagentUtilities::lonlat_azimuth(alon, alat, blon, blat);
    auto pitch = iagnt::InstagentUtilities::lonlat_pitch(alon, alat, ahgt, blon, blat, bhgt);

    const auto freqHzA = std::get<frqdst::FSI_FREQUENCY>(freqTupleA);
    const auto freqHzB = std::get<frqdst::FSI_FREQUENCY>(freqTupleB);
    const auto bw = fabs(std::get<frqdst::FSI_BANDWDHGH>(freqTupleB)) + fabs(std::get<frqdst::FSI_BANDWDLOW>(freqTupleB));

    auto gain = gg->get_gain_in_db_by_pitch_and_azimuth_in_degrees(freqHzA, smd.direction_azimuth_, smd.direction_pitch_, azimuth, pitch);
    auto powerGained = aPhys.pwr_watts * std::pow(10.0, -fabs(gain) / 10.0);

    // 1. Calculate Weather Attenuation first
    double weatherLoss = calculateWeatherAttenuation(freqHzA, alon, alat, ahgt, blon, blat, bhgt);

    // 2. Propagation Loss with Weather Context
    auto prpgtr = ppgt::PropagatorFactory::build_propagator_by_plugin_index(0);
    prpgtr->setFrequency(freqHzA);
    prpgtr->setTransmitterLocation(alon, alat, ahgt);
    prpgtr->setReceiverLocation(blon, blat, bhgt);
    
    // Pass weather attenuation as an environmental parameter to the propagator.
    // This allows advanced propagators to incorporate weather into their internal physical models.
    prpgtr->update("weather_attenuation", fabs(weatherLoss));
    
    double loss = -fabs(prpgtr->get_loss_in_dB());

    // If the propagator is a basic model (like index 0) that doesn't internally sum weather_attenuation,
    // we apply it here. This ensures the weather impact is always accounted for.
    if (prpgtr->plugin_index() == 0) {
        loss -= fabs(weatherLoss);
    }
    // ---------------------------

    pwrAfterLoss = powerGained * std::pow(10.0, loss / 10.0);
    
    // Noise
    pwrNoise = radionoise::RadioNoiseService::instance().get_radio_noise_power(blon, blat, freqHzB, bw);

    return true;
}

double CommPhysicalLayerServiceManager::calculateWeatherAttenuation(double freqHz,
                                                                  double lonA, double latA, double hgtA,
                                                                  double lonB, double latB, double hgtB)
{
    QReadLocker locker(&m_weatherMutex);
    if (!m_weatherTree) return 0.0;

    double xA, yA, xB, yB;
    lonLatToWebMercator(lonA, latA, xA, yA);
    lonLatToWebMercator(lonB, latB, xB, yB);

    // Create LineString for the signal path
    std::vector<geos::geom::Coordinate> coords;
    coords.emplace_back(xA, yA);
    coords.emplace_back(xB, yB);
    auto lineString = geosFactory().createLineString(std::move(coords));
    const auto* env = lineString->getEnvelopeInternal();

    // Query R-Tree
    WeatherVisitor visitor;
    m_weatherTree->query(env, visitor);

    double totalAttenuation = 0.0;
    
    // Scale factor to convert WebMercator distance back to Approx Km (simplified for small areas)
    // A better approach would be to calculate intersection in mercator, then scale by average latitude factor
    double distKm = iagnt::InstagentUtilities::lonlat_distance(lonA, latA, lonB, latB);
    double distMercator = lineString->getLength();
    double scaleFactor = (distMercator > 1e-6) ? (distKm / distMercator) : 0.0;

    for (const auto* polyPtr : visitor.items) {
        const auto& poly = *polyPtr;
        if (!poly.footprint) continue;

        double intersectionLen = 0.0;
        
        // Use PreparedGeometry for faster 'intersects' check
        if (poly.prepared && poly.prepared->intersects(lineString.get())) {
             try {
                auto intersection = poly.footprint->intersection(lineString.get());
                if (intersection) {
                    intersectionLen = intersection->getLength() * scaleFactor;
                }
            } catch (...) {
                continue;
            }
        }

        if (intersectionLen > 0 && poly.rainRate > 0) {
            // ITU-R P.838 simplified model
            // gamma = k * R^alpha (dB/km)
            double freqGHz = freqHz / 1e9;
            double k = 0.0001 * std::pow(freqGHz, 2.0); // Rough frequency scaling
            double alpha = 1.0 + 0.01 * freqGHz;
            double gamma = k * std::pow(poly.rainRate, alpha); // gamma is in dB/km
            
            // intersectionLen is in WebMercator meters (approx meters)
            // ITU-R model requires distance in km
            double intersectionKm = intersectionLen / 1000.0;
            
            totalAttenuation += gamma * intersectionKm;
        }
    }
    return totalAttenuation;
}

void CommPhysicalLayerServiceManager::updateWeatherPolygons(const QJsonArray& features)
{
    QWriteLocker locker(&m_weatherMutex);
    m_weatherPolygons.clear();
    m_weatherTree.reset(new geos::index::strtree::STRtree());
    
    const auto& gf = geosFactory();

    for (int i = 0; i < features.size(); ++i) {
        QJsonObject feature = features.at(i).toObject();
        QJsonObject geometry = feature.value("geometry").toObject();
        
        if (geometry.value("type").toString() == "Polygon") {
            auto poly = std::make_shared<WeatherPolygon>();
            poly->areaId = feature.value("id").toString();
            QJsonObject props = feature.value("properties").toObject();
            poly->rainRate = props.value("precipitation_rate").toDouble(0.0);
            if (poly->rainRate <= 0) poly->rainRate = props.value("rain_rate").toDouble(0.0);
            
            // Convert Coordinates
            QJsonArray coords = geometry.value("coordinates").toArray();
            if (coords.isEmpty() || !coords.at(0).isArray()) continue;
            
            QJsonArray ring = coords.at(0).toArray();
            std::vector<geos::geom::Coordinate> pts;
            pts.reserve(ring.size());
            
            for (const auto& pVal : ring) {
                QJsonArray p = pVal.toArray();
                if (p.size() < 2) continue;
                double lon = p.at(0).toDouble();
                double lat = p.at(1).toDouble();
                double x, y;
                lonLatToWebMercator(lon, lat, x, y);
                pts.emplace_back(x, y);
            }
            
            // Close ring if needed
            if (pts.size() >= 3) {
                if (pts.front() != pts.back()) pts.push_back(pts.front());
                
                try {
                    poly->footprint = gf.createPolygon(std::move(pts));
                    poly->prepared = std::shared_ptr<geos::geom::prep::PreparedGeometry>(geos::geom::prep::PreparedGeometryFactory::prepare(poly->footprint.get()));
                    
                    m_weatherPolygons.push_back(poly);
                } catch (...) {}
            }
        }
    }
    
    // Populate Tree
    for (const auto& poly : m_weatherPolygons) {
         m_weatherTree->insert(poly->footprint->getEnvelopeInternal(), (void*)poly.get());
    }
}

void CommPhysicalLayerServiceManager::updateAndPublishEdge(UINT64 aid, UINT64 bid,
                                                         const QString& modsig, const QString& aIff, const QString& bIff,
                                                         const QStringList& aClusters, const QStringList& bClusters,
                                                         double freqB, gaeacomm::tagSmd& smd, bool isFreqMatch, UINT8 usage)
{
    EASY_FUNCTION(profiler::colors::Yellow)
    
    double snr = get_SNR(aid, bid, modsig);
    double sinr = get_SINR(aid, bid, modsig);
    double bandwidth = 0.0; // Placeholder

#ifdef USING_TRANS_BY_ECAL
    QJsonArray aArr, bArr;
    for(const auto& c : aClusters) aArr.append(c);
    for(const auto& c : bClusters) bArr.append(c);
    
    QJsonObject aObj; aObj.insert("a_clusterCodes", aArr);
    QJsonObject bObj; bObj.insert("b_clusterCodes", bArr);
    
    gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateEdgeInfoList(
        aid, bid, smd.tmpl_modsig, modsig.toULongLong(),
        snr, sinr, usage, bIff.toStdString(), aIff.toStdString(),
        aos::AosKernelCommon::json_object_to_string(bObj).toStdString(),
        aos::AosKernelCommon::json_object_to_string(aObj).toStdString(),
        bandwidth, freqB, "{}", "{}", true
    );
#else
    // Redis update logic
    QJsonObject edgeInfo;
    edgeInfo.insert("tmplmodsig", QString::number(smd.tmpl_modsig));
    edgeInfo.insert("modsig", modsig);
    edgeInfo.insert("snr", snr);
    edgeInfo.insert("sinr", sinr);
    edgeInfo.insert("frqusage", usage);
    edgeInfo.insert("b_iffcode", bIff);
    edgeInfo.insert("a_iffcode", aIff);
    
    QJsonArray aArr, bArr;
    for(const auto& c : aClusters) aArr.append(c);
    for(const auto& c : bClusters) bArr.append(c);
    edgeInfo.insert("b_clusterCodes", bArr);
    edgeInfo.insert("a_clusterCodes", aArr);
    edgeInfo.insert("bandwidth", bandwidth);
    edgeInfo.insert("freqHzB", freqB);

    auto dir1 = gaeacomm::ConnectionGraph::get_edge_hash_head_key(aid, bid, true, false, usage);
    auto dir2 = gaeacomm::ConnectionGraph::get_edge_hash_head_key(bid, aid, false, true, usage);

    QJsonObject posInfo;
    posInfo.insert("n1", QString::number(aid));
    posInfo.insert("n2", QString::number(bid));
    posInfo.insert("positive", edgeInfo);
    
    QJsonObject negInfo;
    negInfo.insert("n1", QString::number(bid));
    negInfo.insert("n2", QString::number(aid));
    negInfo.insert("negative", edgeInfo);

    RedisManager::getInstance().set_hash(dir1.toStdString(), modsig.toStdString(), aos::AosKernelCommon::json_object_to_string(posInfo).toStdString());
    RedisManager::getInstance().set_hash(dir2.toStdString(), modsig.toStdString(), aos::AosKernelCommon::json_object_to_string(negInfo).toStdString());
#endif
}

void CommPhysicalLayerServiceManager::cleanupInvalidConnections(UINT64 bid)
{
    QWriteLocker locker(&m_commModsigStatus_mutex);
    auto& statusMap = m_commModsigStatus.at(bid).m_status_aid_modsig;
    quint64 status_aid_count = static_cast<quint64>(statusMap.size());
    quint64 status_modsig_count = 0;
    quint64 invalid_seen_count = 0;
    quint64 invalid_publish_count = 0;
    quint64 invalid_suppressed_count = 0;
    quint64 sensing_remove_publish_count = 0;
    quint64 sensing_remove_suppressed_count = 0;
    quint64 invalid_retained_count = 0;
    quint64 link_unmatched_count = 0;
    quint64 explicit_remove_count = 0;
    quint64 missing_current_count = 0;
    quint64 valid_not_ready_count = 0;
    
    for (auto it = statusMap.begin(); it != statusMap.end(); ) {
        auto& modsigMap = it->second;
        for (auto mit = modsigMap.begin(); mit != modsigMap.end(); ) {
            status_modsig_count++;
            auto& statusInfo = mit->second;
            const bool link_unmatched = statusInfo.bValid && statusInfo.observed_current && !statusInfo.linkValid;
            const bool echosense_link_unmatched =
                link_unmatched && statusInfo.frequseage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE;
            // ECHOSENSE removes must come from the OODA/H3 sensing source, not from RF link mismatch.
            const bool confirmed_echosense_link_remove = false;
            const bool explicit_remove = statusInfo.explicit_remove;
            const bool missing_current = !statusInfo.observed_current && !statusInfo.bValid;
            if (link_unmatched || explicit_remove || missing_current) {
                invalid_seen_count++;
                QString reason;
                if(explicit_remove)
                {
                    explicit_remove_count++;
                    reason = QStringLiteral("explicit_sensing_remove");
                }
                else if(link_unmatched)
                {
                    link_unmatched_count++;
                    reason = echosense_link_unmatched
                        ? QStringLiteral("echosense_link_unmatched_keep_ooda_source")
                        : QStringLiteral("link_unmatched_keep_sensing");
                }
                else
                {
                    missing_current_count++;
                    reason = QStringLiteral("missing_current_keep_sensing");
                }

                const bool should_attempt_remove = statusInfo.invalidcout == 0 || confirmed_echosense_link_remove;
                if(should_attempt_remove)
                {
                    UINT64 aid = it->first;
                    QString modsigId = QString::number(mit->first);
                    const bool publish_edge_remove = explicit_remove || confirmed_echosense_link_remove;
                    if(publish_edge_remove)
                    {
                        invalid_publish_count++;
                        append_lavic_ooda_chain_log(QStringLiteral("commphy_cleanup_remove_publish"),
                                                    QStringLiteral("aid=%1 bid=%2 modsig=%3 usage=%4 invalid_count=%5 reason=%6 observed=%7 link_valid=%8 explicit_remove=%9")
                                                        .arg(aid)
                                                        .arg(bid)
                                                        .arg(modsigId)
                                                        .arg(static_cast<int>(statusInfo.frequseage))
                                                        .arg(statusInfo.invalidcout)
                                                        .arg(reason)
                                                        .arg(statusInfo.observed_current ? 1 : 0)
                                                        .arg(statusInfo.linkValid ? 1 : 0)
                                                        .arg(statusInfo.explicit_remove ? 1 : 0));

#ifdef USING_TRANS_BY_ECAL
                        gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateEdgeInfoList(
                            aid, bid, 0, mit->first, 0.0, 0.0, statusInfo.frequseage,
                            "", "", "", "", 0.0, 0.0, "", "", false
                        );
#else
                        auto dir1 = gaeacomm::ConnectionGraph::get_edge_hash_head_key(aid, bid, true, false, statusInfo.frequseage);
                        auto dir2 = gaeacomm::ConnectionGraph::get_edge_hash_head_key(bid, aid, false, true, statusInfo.frequseage);
                        RedisManager::getInstance().set_hash(dir1.toStdString(), modsigId.toStdString(), "{}", false);
                        RedisManager::getInstance().set_hash(dir2.toStdString(), modsigId.toStdString(), "{}", false);
#endif
                    }
                    else
                    {
                        invalid_suppressed_count++;
                        append_lavic_ooda_chain_log(QStringLiteral("commphy_cleanup_remove_skip"),
                                                    QStringLiteral("aid=%1 bid=%2 modsig=%3 usage=%4 invalid_count=%5 reason=%6 observed=%7 link_valid=%8 explicit_remove=%9")
                                                        .arg(aid)
                                                        .arg(bid)
                                                        .arg(modsigId)
                                                        .arg(static_cast<int>(statusInfo.frequseage))
                                                        .arg(statusInfo.invalidcout)
                                                        .arg(reason)
                                                        .arg(statusInfo.observed_current ? 1 : 0)
                                                        .arg(statusInfo.linkValid ? 1 : 0)
                                                        .arg(statusInfo.explicit_remove ? 1 : 0));
                    }

                    bool sensing_remove_published = false;
                    if(statusInfo.has_sensing_connection)
                    {
                        const auto& sc = statusInfo.sensing_connection;
                        if(sc.agnt_aid_ == aid && sc.agnt_bid_ == bid && sc.modsig_ == mit->first)
                        {
                            if(explicit_remove || confirmed_echosense_link_remove)
                            {
                                sensing_remove_publish_count++;
                                sensing_remove_published = true;
                                append_lavic_ooda_chain_log(QStringLiteral("commphy_cleanup_sensing_remove_publish"),
                                                            QStringLiteral("aid=%1 bid=%2 modsig=%3 usage=%4 field=%5 event_ts=%6 asim=%7 bsim=%8 reason=%9")
                                                                .arg(sc.agnt_aid_)
                                                                .arg(sc.agnt_bid_)
                                                                .arg(sc.modsig_)
                                                                .arg(static_cast<int>(sc.frq_usg_))
                                                                .arg(sc.fldmd_id_)
                                                                .arg(sc.timestamp_)
                                                                .arg(sc.asim_timestamp_)
                                                                .arg(sc.bsim_timestamp_)
                                                                .arg(reason));

#ifdef USING_TRANS_BY_ECAL
                                gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateSensingGraph(E_EVENT_MODE_REMOVE,
                                                                                                            sc.agnt_aid_,
                                                                                                            sc.agnt_bid_,
                                                                                                            sc.modsig_,
                                                                                                            sc.fldmd_id_,
                                                                                                            sc.frq_mnv_,
                                                                                                            sc.frq_sdv_,
                                                                                                            sc.frq_dst_,
                                                                                                            sc.frq_scl_,
                                                                                                            sc.frq_usg_,
                                                                                                            sc.pwr0_watts_,
                                                                                                            sc.ppgt_mdl_,
                                                                                                            sc.direction_pitch_,
                                                                                                            sc.direction_azimuth_,
                                                                                                            sc.emgwpty_,
                                                                                                            sc.sndwpty_,
                                                                                                            sc.gaingraph_,
                                                                                                            sc.sndrcv_,
                                                                                                            sc.alon_,
                                                                                                            sc.alat_,
                                                                                                            sc.ahgt_,
                                                                                                            sc.aref_,
                                                                                                            sc.aphysical_timestamp,
                                                                                                            sc.a_roll,
                                                                                                            sc.a_pitch,
                                                                                                            sc.a_yaw,
                                                                                                            sc.a_speed,
                                                                                                            sc.asim_timestamp_,
                                                                                                            sc.blon_,
                                                                                                            sc.blat_,
                                                                                                            sc.bhgt_,
                                                                                                            sc.bref_,
                                                                                                            sc.bphysical_timestamp,
                                                                                                            sc.b_roll,
                                                                                                            sc.b_pitch,
                                                                                                            sc.b_yaw,
                                                                                                            sc.b_speed,
                                                                                                            sc.bsim_timestamp_,
                                                                                                            sc.distab_,
                                                                                                            sc.timestamp_,
                                                                                                            false);
#else
                                gaeacomm::GaeaComm::getInstance().conn_graph().updateSensingGraph(E_EVENT_MODE_REMOVE,
                                                                                                  sc.agnt_aid_,
                                                                                                  sc.agnt_bid_,
                                                                                                  sc.modsig_,
                                                                                                  sc.fldmd_id_,
                                                                                                  sc.frq_mnv_,
                                                                                                  sc.frq_sdv_,
                                                                                                  sc.frq_dst_,
                                                                                                  sc.frq_scl_,
                                                                                                  sc.frq_usg_,
                                                                                                  sc.pwr0_watts_,
                                                                                                  sc.ppgt_mdl_,
                                                                                                  sc.direction_pitch_,
                                                                                                  sc.direction_azimuth_,
                                                                                                  sc.emgwpty_,
                                                                                                  sc.sndwpty_,
                                                                                                  sc.gaingraph_,
                                                                                                  sc.sndrcv_,
                                                                                                  sc.alon_,
                                                                                                  sc.alat_,
                                                                                                  sc.ahgt_,
                                                                                                  sc.aref_,
                                                                                                  sc.aphysical_timestamp,
                                                                                                  sc.a_roll,
                                                                                                  sc.a_pitch,
                                                                                                  sc.a_yaw,
                                                                                                  sc.a_speed,
                                                                                                  sc.asim_timestamp_,
                                                                                                  sc.blon_,
                                                                                                  sc.blat_,
                                                                                                  sc.bhgt_,
                                                                                                  sc.bref_,
                                                                                                  sc.bphysical_timestamp,
                                                                                                  sc.b_roll,
                                                                                                  sc.b_pitch,
                                                                                                  sc.b_yaw,
                                                                                                  sc.b_speed,
                                                                                                  sc.bsim_timestamp_,
                                                                                                  sc.distab_,
                                                                                                  sc.timestamp_);
#endif
                            }
                            else
                            {
                                append_lavic_ooda_chain_log(QStringLiteral("commphy_cleanup_sensing_remove_skip"),
                                                            QStringLiteral("aid=%1 bid=%2 modsig=%3 usage=%4 field=%5 event_ts=%6 asim=%7 bsim=%8 reason=%9")
                                                                .arg(sc.agnt_aid_)
                                                                .arg(sc.agnt_bid_)
                                                                .arg(sc.modsig_)
                                                                .arg(static_cast<int>(sc.frq_usg_))
                                                                .arg(sc.fldmd_id_)
                                                                .arg(sc.timestamp_)
                                                                .arg(sc.asim_timestamp_)
                                                                .arg(sc.bsim_timestamp_)
                                                                .arg(reason));
                            }
                        }
                        else
                        {
                            append_lavic_ooda_chain_log(QStringLiteral("commphy_cleanup_sensing_remove_skip"),
                                                        QStringLiteral("aid=%1 bid=%2 modsig=%3 cached_aid=%4 cached_bid=%5 cached_modsig=%6 cached_usage=%7 reason=%8")
                                                            .arg(aid)
                                                            .arg(bid)
                                                            .arg(modsigId)
                                                            .arg(sc.agnt_aid_)
                                                            .arg(sc.agnt_bid_)
                                                            .arg(sc.modsig_)
                                                            .arg(static_cast<int>(sc.frq_usg_))
                                                            .arg(reason + QStringLiteral("_cached_key_mismatch")));
                        }
                    }
                    else
                    {
                        append_lavic_ooda_chain_log(QStringLiteral("commphy_cleanup_sensing_remove_skip"),
                                                    QStringLiteral("aid=%1 bid=%2 modsig=%3 usage=%4 reason=%5")
                                                        .arg(aid)
                                                        .arg(bid)
                                                        .arg(modsigId)
                                                        .arg(static_cast<int>(statusInfo.frequseage))
                                                        .arg(reason + QStringLiteral("_no_cached_sensing_connection")));
                    }
                    if(!sensing_remove_published)
                    {
                        sensing_remove_suppressed_count++;
                    }
                    statusInfo.invalidcout++;
                    if(publish_edge_remove)
                    {
                        mit = modsigMap.erase(mit);
                        continue;
                    }
                }
                else
                {
                    invalid_retained_count++;
                    statusInfo.invalidcout++;
                }
                ++mit;
            } else {
                if(statusInfo.bValid && !statusInfo.observed_current)
                {
                    valid_not_ready_count++;
                }
                ++mit;
            }
        }
        
        if (modsigMap.empty()) {
            it = statusMap.erase(it);
        } else {
            ++it;
        }
    }
    append_lavic_ooda_chain_log(QStringLiteral("commphy_cleanup_summary"),
                                QStringLiteral("bid=%1 status_aids=%2 status_modsigs=%3 invalid_seen=%4 invalid_publish=%5 invalid_suppressed=%6 sensing_remove_publish=%7 sensing_remove_suppressed=%8 invalid_retained=%9 link_unmatched=%10 explicit_remove=%11 missing_current=%12 valid_not_ready=%13 remaining_aids=%14")
                                    .arg(bid)
                                    .arg(status_aid_count)
                                    .arg(status_modsig_count)
                                    .arg(invalid_seen_count)
                                    .arg(invalid_publish_count)
                                    .arg(invalid_suppressed_count)
                                    .arg(sensing_remove_publish_count)
                                    .arg(sensing_remove_suppressed_count)
                                    .arg(invalid_retained_count)
                                    .arg(link_unmatched_count)
                                    .arg(explicit_remove_count)
                                    .arg(missing_current_count)
                                    .arg(valid_not_ready_count)
                                    .arg(static_cast<qulonglong>(statusMap.size())));
}




}
