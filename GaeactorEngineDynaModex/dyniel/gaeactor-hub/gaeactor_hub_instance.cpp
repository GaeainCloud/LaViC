#pragma execution_character_set("utf-8")
#include "RouteGraph.h"
#include "gaeactor_hub_instance.h"

#include "gaeactor_transmit_interface.h"
#include "LocationHelper.h"
#include "ProjectionEPSG3857.h"

#include "src/OriginalThread.h"
#include "transmitmanager.h"
#include "transformdata_define.h"

#include "InstFieldMedia.h"
#include "Instagent.h"
#include "GengineCommon.h"

#include <QTimer>
#include <QJsonObject>
#include <QJsonArray>

#include "httpserver.h"
#include "transmittool.h"

#include "head_define.h"

#include "./datadriver/phosdatadriver.h"
#include "datadriver/driverpool.h"
#include "drivetimer/TimerDriver.h"
#include "configmanager.h"
#include "loghelper.h"

#include "./src/OriginalDateTime.h"
#include "runningmodeconfig.h"
#include "ConnectionGraph.h"
#include "settingsconfig.h"

#include "GaeaComm.h"
#include "./proto/protoc/ProcessTransInfo.pb.h"

namespace geactorhub {

GaeactorHubInstance::GaeactorHubInstance(QObject *parent)
    :QObject(parent),
    m_pTransTool(nullptr),
    m_pHttpServerRunningThread(nullptr)
{
    qRegisterMetaType<BaseDataDriver::E_DRIVER_TYPE>("BaseDataDriver::E_DRIVER_TYPE");
    m_pTransTool = new TransTool("",this);
    geactorhub::DriverPool::getInstance().setGaeactorHubManager(this);
    geactorhub::DriverPool::getInstance().setPTransTool(m_pTransTool);

    m_phttpserver = new HttpServer(this);
    m_phttpserver->setDataCallback(std::bind(&GaeactorHubInstance::httpdatareceive_callback,this, std::placeholders::_1, std::placeholders::_2));

    if(m_pTransTool)
    {
        m_pTransTool->setDataCallback(std::bind(&GaeactorHubInstance::transmitDataCallback, this, std::placeholders::_1, std::placeholders::_2));
    }
    
    m_pHttpServerRunningThread = new stdutils::OriThread(std::bind(&GaeactorHubInstance::thread_httpserver_callback_Loop, this, std::placeholders::_1),this);

    QString phosurl = geactorhub::ConfigManager::getInstance().phosurl();

    m_publish_channel_gaeactorhub_sets_changed = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_AGEACTORHUB_SETS_CHANGED_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
    m_subscribe_gaeactor_process_status_cluster = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
    m_subscribe_channel_custom_cmd_info = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_PUBLISH_CUSTOM_CMD_INFO_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_gaeactor_process_status_cluster,std::bind(&GaeactorHubInstance::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));
    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_channel_custom_cmd_info,std::bind(&GaeactorHubInstance::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));


    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
        m_publish_channel_gaeactorhub_agent_changed = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel<::msg::ProcessTransInfo::msg_Agent_Changed_array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTORHUB_AGENT_CHANGED_STR).c_str());

        m_publish_channel_agent_sensing_changed = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel<::msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTORHUB_AGENT_SENSING_CHANGED_STR).c_str());

        geactorhub::DriverPool::getInstance().init_sync_data_index();
    }


    m_subscribe_custom_msg_channel = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::CustomTransInfo::msg_Agent_Trans_Array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_PUBLISH_CUSTOM_INFO_STR).c_str());

    gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::CustomTransInfo::msg_Agent_Trans_Array>(m_subscribe_custom_msg_channel,
                                                                                                                        std::bind(&GaeactorHubInstance::subscribe_custom_info_callback,
                                                                                                                                  this,
                                                                                                                                  std::placeholders::_1,
                                                                                                                                  std::placeholders::_2));
    /////////////////////////////////////////////////////////////////////////////////
}

GaeactorHubInstance::~GaeactorHubInstance()
{
    if(m_pHttpServerRunningThread)
    {
        delete m_pHttpServerRunningThread;
        m_pHttpServerRunningThread = nullptr;
    }

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
        deal_status_to_gaeactor_hub_manager(false);
        gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_gaeactorhub_agent_changed);
        gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_agent_sensing_changed);
    }
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_gaeactorhub_sets_changed);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_gaeactor_process_status_cluster);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_custom_msg_channel);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_channel_custom_cmd_info);
}


void GaeactorHubInstance::run()
{
    start_HttpServer();
    start_TransmitData();
    connect_return();
}

void GaeactorHubInstance::stop()
{
    stop_HttpServer();
    stop_TransmitData();
}

void GaeactorHubInstance::start_HttpServer()
{
    if(m_pHttpServerRunningThread)
    {
        m_pHttpServerRunningThread->start();
    }
}

void GaeactorHubInstance::stop_HttpServer()
{
    if(m_pHttpServerRunningThread)
    {
        m_pHttpServerRunningThread->stop();
    }
}


void GaeactorHubInstance::start_TransmitData()
{
    if(m_pTransTool)
    {
        m_pTransTool->start();
    }
}

void GaeactorHubInstance::stop_TransmitData()
{
    if(m_pTransTool)
    {
        m_pTransTool->stop();
    }
}

void GaeactorHubInstance::connect_return()
{
    if(SettingsConfig::getInstance().gaeactor_cfg().m_enable_gaector_hub_return)
    {
        std::stringstream ss;
        ss <<"connect return \n";
        TRACE_LOG_PRINT_EX2(ss);
        m_gaeactorhubmanager_connectTimer = new QTimer(this);
        connect(this, &GaeactorHubInstance::stop_gaeactorhubmanager_connectTimer_sig, m_gaeactorhubmanager_connectTimer,&QTimer::stop);

        auto connecting_gaeactor_hub_mangaer_func=[&](){

            QJsonObject jsonobj;
            jsonobj.insert("infotype","gaeactorhub_starting");
            jsonobj.insert("msg","environment_init");
            jsonobj.insert("operatetype",true);
            jsonobj.insert("gaeactorhubid",QString::number(geactorhub::DriverPool::getInstance().gaeactor_hub_id()));
            QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);

            std::stringstream ss1;
            ss1<<" gaeactor_hub_manager connecting----"<<val.toStdString()<<"\n";
            TRACE_LOG_PRINT_EX2(ss1);
            gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_gaeactorhub_sets_changed, val.toStdString());
        };
        connect(m_gaeactorhubmanager_connectTimer, &QTimer::timeout, this, connecting_gaeactor_hub_mangaer_func);
        m_gaeactorhubmanager_connectTimer->start(3000);
        connecting_gaeactor_hub_mangaer_func();
    }
}

bool GaeactorHubInstance::httpdatareceive_callback(E_DATA_TYPE eDataType, const QJsonObject & obj)
{
    return geactorhub::DriverPool::getInstance().http_data_input(eDataType, obj);
}


void GaeactorHubInstance::timeout_slot()
{
    //    geactorhub::DriverPool::getInstance().timer_driver();
}
void GaeactorHubInstance::thread_httpserver_callback_Loop(void* param)
{
    m_phttpserver->run();
    stdutils::OriDateTime::sleep(1);
}

void GaeactorHubInstance::slot_process_instance_book_data(const QString &txtmsg)
{
    auto jo = aos::AosKernelCommon::string_to_json_object(txtmsg);
    packet.from_json(jo);
    switch (packet.resp_status()) {
    case aos::IB_RESP_ALL_INST_LISTED: {
        // list instances
        //        qDebug() << packet.resp_status();
        auto payloadjo = packet.payload();
        auto instja = payloadjo.value(aos::instree_instances).toArray();
        QStringList existidsnlistold  = m_existidsnlist;
        m_existidsnlist.clear();
        for (auto i = 0, n = instja.size(); i < n; ++i) {
            auto instjo = instja.at(i).toObject();
            if (instjo.contains(aos::instree_kkey)) {
                auto kkey = instjo.value(aos::instree_kkey).toString();
                if (!this->instance_hashmap_.contains(kkey)) {
                    auto item = new aos::InstanceRootItem(this);
                    item->from_json(instjo);
                    this->instance_hashmap_.insert(kkey, item);
                } else {
                    // sensitive to item number
                    auto old_number = this->instance_hashmap_.value(kkey)->items().size();
                    auto new_number = instjo.value(aos::instree_items).toArray().size();
                    if (old_number != new_number) {
                        instance_hashmap_[kkey]->deleteLater();
                        instance_hashmap_.remove(kkey);
                        auto item = new aos::InstanceRootItem(this);
                        item->from_json(instjo);
                        this->instance_hashmap_.insert(kkey, item);
                    }
                }
            }
            decode_instance_info(instjo);
        }
        deal_remove_kernelinfo(existidsnlistold);
    }
    break;
    default:break;
    }
}

void GaeactorHubInstance::decode_instance_info(const QJsonObject &instjo)
{
    if(instjo.contains(aos::instree_items))
    {
        auto items = instjo.value(aos::instree_items).toArray();
        if(!items.isEmpty())
        {
            bool locatable = false;
            bool soloable = false;
            bool missionable = false;
            if(instjo.contains(aos::instree_kinfo))
            {
                auto kinfo = instjo.value(aos::instree_kinfo).toObject();
                locatable = kinfo.value(aos::kernel_general_locatable).toBool();
                soloable = kinfo.value(aos::kernel_general_soloable).toBool();
                missionable = kinfo.value(aos::kernel_general_missionable).toBool();
            }
            if(soloable && locatable && missionable)
            {
                for(auto item: items)
                {
                    QJsonObject itemjo = item.toObject();
                    QJsonArray urls = itemjo.value(aos::instree_urls).toArray();
                    if(urls.size() == 3)
                    {
                        deal_append_kernelinfo(itemjo);
                        m_existidsnlist.push_back(itemjo.value(aos::instree_idsn).toString());
                    }
                }
            }
        }
    }
}

bool GaeactorHubInstance::deal_append_kernelinfo(const QJsonObject &itemjo)
{
    return geactorhub::DriverPool::getInstance().deal_append_kernelinfo(itemjo);
}

void GaeactorHubInstance::deal_remove_kernelinfo(const QStringList &oldinstanceidsnlist)
{
    for(auto olditem : oldinstanceidsnlist)
    {
        if(m_existidsnlist.contains(olditem))
        {
            continue;
        }
        remove_kernelaos_idsn(olditem);
    }
}

void GaeactorHubInstance::remove_kernelaos_idsn(const QString &idsn)
{
    geactorhub::DriverPool::getInstance().remove_kernelaos_idsn(idsn);
}



void GaeactorHubInstance::dealredisdata(std::string &data)
{
    auto EquinoxServerjson = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(data));
    auto camps = EquinoxServerjson.value("camps").toArray();
    for(auto campsitem:camps)
    {
        auto actors = campsitem.toObject().value("actors").toArray();
        for(auto act:actors)
        {
            QString actsig = act.toObject().value("actorSig").toString();
            QString entitySig = act.toObject().value("entitySig").toString();
            QString idsn = act.toObject().value("idsn").toString();
            QString kernelKey = act.toObject().value("kernelKey").toString();
            QString displayName = act.toObject().value("displayName").toString();
            QString displayNametmp = displayName;
            displayNametmp.replace(" ","_");
            uint64_t ididsn = idsn.mid(1,idsn.size()-1).toInt();
            if(m_actors.find(ididsn) == m_actors.end())
            {
                if(m_pTransTool)
                {
                    m_pTransTool->appendActorTypes(ididsn,displayNametmp);
                }
                m_actors.insert(std::make_pair(ididsn,std::make_tuple(std::move(idsn), std::move(actsig), std::move(entitySig), std::move(kernelKey),std::move(displayName),std::move(displayNametmp))));
            }
        }
    }

    QJsonObject jsobj;

    QJsonArray array;
    auto itor = m_actors.begin();
    while(itor != m_actors.end())
    {
        QJsonObject jsobjact;
        jsobjact.insert("entitykey",(qint64)itor->first);
        jsobjact.insert("idsn",std::get<0>(itor->second));
        jsobjact.insert("actorSig",std::get<1>(itor->second));
        jsobjact.insert("entitySig",std::get<2>(itor->second));
        jsobjact.insert("kernelKey",std::get<3>(itor->second));
        jsobjact.insert("displayName",std::get<4>(itor->second));
        array.append(jsobjact);
        itor++;
    }
    jsobj.insert("actorinfo",array);
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
        QString tt = aos::AosKernelCommon::json_object_to_string(jsobj);
        tt.replace(" ","_");
        RedisManager::getInstance().set("actoriconinfo",tt.toStdString());
    }
}

void GaeactorHubInstance::transmitDataCallback(const BYTE *pData, UINT32 iLen)
{
//    if(m_pTransTool && !m_pTransTool->bTransBinary())
//    {
//        m_phttpserver->transmitData(pData,iLen);
//    }
    EASY_FUNCTION(profiler::colors::Navy)

    geactorhub::DriverPool::getInstance().transmitDataCallback(pData, iLen);
}


void GaeactorHubInstance::deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata)
{
    QString val = QString::fromStdString(pdata);
    QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);
    auto infotype = jsonobj.value("infotype").toString();
    auto operatetype = jsonobj.value("operatetype").toBool();
    if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR))
    {
        if(infotype == "gaeactorhub_starting")
        {
            auto msg = jsonobj.value("msg").toString();
            auto gaeactorhubid = jsonobj.value("gaeactorhubid").toString();
            if(msg == "environment_init" && gaeactorhubid == QString::number(geactorhub::DriverPool::getInstance().gaeactor_hub_id()))
            {
                std::cout<<" gaeactor_hub_manager connected "<<gaeactorhubid.toStdString()<<" stop connecting\n";
                emit stop_gaeactorhubmanager_connectTimer_sig();
            }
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
            if((infotype == "deal_evaluate_taskflow_finished") && src == "gaeactorprocessmonitor" && dst=="gaeactorhub")
            {
                geactorhub::DriverPool::getInstance().deal_evaluate_taskflow_finished(jsonobj.value("content").toString());
            }
            else if((infotype == "ooda_remove_echo_direct") && src == "sensorclusterservice" && dst == "gaeactorhub")
            {
                QJsonObject content = aos::AosKernelCommon::string_to_json_object(jsonobj.value("content").toString());
                gaeacomm::ConnectionRedis::tagOODAItem oodaitem;
                oodaitem.m_process_type = gaeacomm::ConnectionRedis::E_OODA_PROCESS_TYPE_REMOVE;
                oodaitem.src = content.value("src").toString();
                oodaitem.dst = content.value("dst").toString();
                oodaitem.ooda_type = content.value("ooda_type").toString();

                bool dispatched = geactorhub::DriverPool::getInstance().dispatch_ooda_remove_echo_direct(oodaitem);
                std::cout << "[GAEA-841][ooda_remove] hub_ooda_remove_echo_direct_command"
                          << " src=" << oodaitem.src.toStdString()
                          << " dst=" << oodaitem.dst.toStdString()
                          << " type=" << oodaitem.ooda_type.toStdString()
                          << " dispatched=" << (dispatched ? 1 : 0)
                          << std::endl;
            }
        }
    }
}

void GaeactorHubInstance::subscribe_custom_info_callback(const COMM_CHANNEL_INFO &channel_info, const msg::CustomTransInfo::msg_Agent_Trans_Array *pData)
{
    geactorhub::DriverPool::getInstance().trans_custom_info(pData);
}

//void GaeactorHubInstance::subscribe_updateEdgeInfoList_Array_callback(const COMM_CHANNEL_INFO &channel_info, const msg::ProcessTransInfo::msg_EdgeInformation_array *pData)
//{
//    EASY_FUNCTION(profiler::colors::Navy)
//    ::msg::ProcessTransInfo::msg_EdgeInformation_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_EdgeInformation_array *>(pData);
//    if(pmsg)
//    {
//        for(int i = 0; i < pmsg->edgeinformations_size(); i++)
//        {
//            this->subscribe_updateEdgeInfoList_callback(channel_info, pmsg->mutable_edgeinformations(i));
//        }
//    }
//}

//void GaeactorHubInstance::subscribe_updateEdgeInfoList_callback(const COMM_CHANNEL_INFO &channel_info, const msg::ProcessTransInfo::msg_EdgeInformation *pData)
//{

//    ::msg::ProcessTransInfo::msg_EdgeInformation *pmsg = const_cast<::msg::ProcessTransInfo::msg_EdgeInformation *>(pData);

//    if(pmsg)
//    {
//        gaeacomm::EdgeInformation edgeInfo{pmsg->id(),
//            pmsg->n1(),
//            pmsg->n2(),
//            pmsg->bpositive(),
//            pmsg->n1status(),
//            pmsg->n2status(),
//            pmsg->tmplmodsig(),
//            pmsg->modsig_id(),
//            pmsg->snr(),
//            pmsg->sinr(),
//            (UINT8)pmsg->frqusage(),
//            pmsg->b_iffcode(),
//            pmsg->a_iffcode(),
//            pmsg->b_clustercodes(),
//            pmsg->a_clustercodes(),
//            pmsg->bandwidth(),
//            pmsg->transfreqhzbtmp(),
//            pmsg->vardefs(),
//            pmsg->varpools(),
//            pmsg->bvalid()
//        };

//#if 1
//        iagnt::RouteGraph::getInstance().update_edge_info(edgeInfo.n1, edgeInfo.n2, edgeInfo.modsig_id, edgeInfo);
//        iagnt::RouteGraph::getInstance().refresh_edge_info();
//#endif
//        gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_updateEdgeInfoList(&edgeInfo);
//    }
//}

void GaeactorHubInstance::deal_status_to_gaeactor_hub_manager(bool bStatus)
{
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
        QJsonObject jsonobj;
        jsonobj.insert("infotype","gaeactorhub_update");
        jsonobj.insert("operatetype",bStatus);
        jsonobj.insert("gaeactorhubid",SettingsConfig::getInstance().gaeactor_hub_http_url());
        jsonobj.insert("gaeactor_hub_http_url",SettingsConfig::getInstance().gaeactor_hub_http_url());
        jsonobj.insert("gaeactor_hub_websocket_url",SettingsConfig::getInstance().gaeactor_hub_websocket_url());
        QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);

        RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_gaeactorhub_sets(),get_redis_gaeactorhub_channel().toStdString(),val.toStdString());
        gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_gaeactorhub_sets_changed, val.toStdString());
    }
}

QString GaeactorHubInstance::get_redis_gaeactorhub_channel()
{
    return QString::fromStdString(gaeacomm::ConnectionRedis::get_gaeactorhub_()+SettingsConfig::getInstance().getHostName()+"_"+SettingsConfig::getInstance().gaeactor_hub_http_url().toStdString());
}

const COMM_CHANNEL_INFO& GaeactorHubInstance::publish_channel_gaeactorhub_agent_changed() const
{
    return m_publish_channel_gaeactorhub_agent_changed;
}

const COMM_CHANNEL_INFO &GaeactorHubInstance::publish_channel_gaeactorhub_sets_changed() const
{
    return m_publish_channel_gaeactorhub_sets_changed;
}

const COMM_CHANNEL_INFO& GaeactorHubInstance::publish_channel_agent_sensing_changed() const
{
    return m_publish_channel_agent_sensing_changed;
}

}
