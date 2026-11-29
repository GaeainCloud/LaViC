#ifndef GAEACTOR_HUB_INSTANCE_H
#define GAEACTOR_HUB_INSTANCE_H

#include <QObject>
#include <unordered_map>
#include <QMutex>
#include "./httpserver/dto/AgentDto.hpp"
#include "InsbookCtrlPacket.h"
#include "InstanceListItem.h"
#include "base_define.h"
#include "./datadriver/basedatadriver.h"

#include "redismanager.h"

#include "./proto/protoc/CustomTransInfo.pb.h"
#include "gaeactor_comm_interface.h"
#include "GaeaComm.h"
class HttpServer;
class TransTool;

namespace stdutils
{
class OriThread;
};

namespace msg {
namespace ProcessTransInfo {
class msg_EdgeInformation;
class msg_EdgeInformation_array;

};
};
class Snowflake;
#include <QJsonArray>
namespace geactorhub {

class TimerDriver;
class GaeactorHubInstance : public QObject
{
    Q_OBJECT
public:
    GaeactorHubInstance(QObject *parent = nullptr);
    ~GaeactorHubInstance();

    void run();
    void stop();
    void start_HttpServer();
    void stop_HttpServer();

    void start_TransmitData();
    void stop_TransmitData();
    void update_step_update_timer_interval();

    void connect_return();

    const COMM_CHANNEL_INFO& publish_channel_gaeactorhub_sets_changed() const;

    const COMM_CHANNEL_INFO& publish_channel_gaeactorhub_agent_changed() const;

    const COMM_CHANNEL_INFO& publish_channel_agent_sensing_changed() const;

    const COMM_CHANNEL_INFO& publish_channel_debug_info() const;

    void deal_status_to_gaeactor_hub_manager(bool bStatus = true);

    QString get_redis_gaeactorhub_channel();
private:
    bool httpdatareceive_callback(E_DATA_TYPE eDataType, const QJsonObject & obj);

    void start_step_update_timer();
    void stop_step_update_timer();
signals:
    void stop_gaeactorhubmanager_connectTimer_sig();
private slots:
    void timeout_slot();
private:
    void thread_httpserver_callback_Loop(void* param);

    void slot_process_instance_book_data(const QString& txtmsg);
    void decode_instance_info(const QJsonObject &instjo);


    bool deal_append_kernelinfo(const QJsonObject& itemjo);
    void deal_remove_kernelinfo(const QStringList &oldinstanceidsnlist);
    void remove_kernelaos_idsn(const QString &idsn);


    void dealredisdata(std::string& data);

    void transmitDataCallback(const BYTE *pData, UINT32 iLen);
private:
    void deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata);
    void subscribe_custom_info_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::CustomTransInfo::msg_Agent_Trans_Array *pData);


//#ifdef USING_PROTO_ARRAY
//    void subscribe_updateEdgeInfoList_Array_callback(const COMM_CHANNEL_INFO &channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation_array *pData);
//#endif
//    void subscribe_updateEdgeInfoList_callback(const COMM_CHANNEL_INFO &channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation *pData);
private:
    HttpServer* m_phttpserver;

    TransTool * m_pTransTool;

    stdutils::OriThread *m_pHttpServerRunningThread;

    aos::InsbookCtrlPacket packet;
    QHash<QString, aos::InstanceRootItem*> instance_hashmap_;
    QStringList m_existidsnlist;

    std::unordered_map<uint64_t,std::tuple<QString,QString,QString,QString,QString,QString>> m_actors;

    COMM_CHANNEL_INFO m_publish_channel_gaeactorhub_sets_changed;
    COMM_CHANNEL_INFO m_subscribe_gaeactor_process_status_cluster;

    COMM_CHANNEL_INFO m_publish_channel_gaeactorhub_agent_changed;
    COMM_CHANNEL_INFO m_publish_channel_agent_sensing_changed;



    COMM_CHANNEL_INFO m_subscribe_custom_msg_channel;
    COMM_CHANNEL_INFO m_subscribe_channel_custom_cmd_info;



    QTimer *m_gaeactorhubmanager_connectTimer;
};
}
#endif // GAEACTOR_HUB_MANAGER_H
