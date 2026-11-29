#ifndef GAEACTOR_HUB_MANAGER_H
#define GAEACTOR_HUB_MANAGER_H

#include <QObject>
#include <unordered_map>
#include <QMutex>
#include <QJsonArray>
#include "redismanager.h"
#include "./httpserver/dto/AgentDto.hpp"
#include "base_define.h"

#include "gaeactor_comm_define.h"

namespace stdutils
{
class OriThread;
};


namespace iagnt
{
class InstagentScriptBase;
class InstagentAxnScript;
class InstagentOODAScript;
class StateEvaluatorSpaceManager;
class ExprtkScriptFunctionPool;
};

class HttpServer;
class KlusterWebSocketServer;
namespace geactorhubmanager {

enum E_GROUP_STATUS
{
    E_GROUP_STATUS_UNREADY = 0x00,
    E_GROUP_STATUS_GAEACTOR_HUB_MANAGER_READY = 0x01,
    E_GROUP_STATUS_SENSORCLUSTERSERVICE_READY = 0x02,
    E_GROUP_STATUS_COMMCLUSTERSERVICE_READY = 0x04,
    E_GROUP_STATUS_COMMPHYSICSLAYERSERVICE_READY = 0x08,
    E_GROUP_STATUS_COGNITIVECLUSTERSERVICE_READY = 0x10,
    E_GROUP_STATUS_DOCTRINECLUSTERSERVICE_READY = 0x20,
    E_GROUP_STATUS_GAEACTORHUB_READY = 0x40,
    E_GROUP_STATUS_GAEACTORHUB_OK = E_GROUP_STATUS_GAEACTOR_HUB_MANAGER_READY | \
                                    E_GROUP_STATUS_SENSORCLUSTERSERVICE_READY | \
                                    E_GROUP_STATUS_COMMCLUSTERSERVICE_READY | \
                                    E_GROUP_STATUS_COMMPHYSICSLAYERSERVICE_READY | \
                                    E_GROUP_STATUS_COGNITIVECLUSTERSERVICE_READY | \
                                    E_GROUP_STATUS_DOCTRINECLUSTERSERVICE_READY | \
                                    E_GROUP_STATUS_GAEACTORHUB_READY,

    E_GROUP_STATUS_GAEACTORHUB_FINISHED = ~E_GROUP_STATUS_GAEACTORHUB_OK,
};



class GaeactorHubManager : public QObject
{
    Q_OBJECT
public:

    static GaeactorHubManager& getInstance();
    ~GaeactorHubManager();

    void start_HttpServer();
    void stop_HttpServer();
    void run();
    void stop();

    double speed() const;

    QString ctrlparam() const;

    UINT32 group_status() const;

    void setGroup_status(UINT32 newGroup_status, bool bAdd = true);

    UINT64 stepinterval() const;

    bool ___prepare_axns___(const QJsonObject &scriptjsobj, QStringList& errors);
    bool ___prepare_oodas___(const QJsonObject &scriptjsobj, QStringList& errors);

    void sendMessage(const QString&msg);
    void setGaeactorRunning(bool bRunning);
    void setRunningSim(bool bRunning);
    void enqueue_runtime_ctrl(const QJsonObject &obj);

    QString simname() const;

private:
    GaeactorHubManager(QObject *parent = nullptr);
    void check_rebuild_gaeactorhub_sensorclusterservice(const QString& sensorclusterservice_channel = "");
    void websocket_receive_callback(const BYTE *pOriginData, const UINT32 &userPayloadSize);

    void thread_httpserver_callback_Loop(void* param);
    bool httpdatareceive_callback(E_DATA_TYPE eDataType, const QJsonObject & obj);

    void reset_process(bool bstart, const QString &simid);

    void clear_script_componments();
    void init_script_componments();
    void ___script_init_share_variable__(iagnt::InstagentScriptBase *pScript);
    void ___script_init_share_function__(iagnt::InstagentScriptBase *pScript);

    void init_share_variable();
    void reset_share_variable();
private:
    std::unordered_map<QString,std::string> m_gaeactorhub_sets_hashmap_val;
    std::unordered_map<QString,std::string> m_sensorclusterservice_sets_hashmap_val;
    std::unordered_map<QString,std::string> m_commclusterservice_sets_hashmap_val;

signals:
    void deal_sim_ctrl_sig(const QJsonObject &obj);
    //////////////////////////////////////////////////////////////////////////////////////////
    //review
    void deal_sim_review_ctrl_sig(const QJsonObject &obj);
    void deal_sim_review_sig(const QJsonObject &obj);
    void deal_record_ctrl_sig(const QJsonObject &obj);
    void environment_init_succeed_sig();
    //////////////////////////////////////////////////////////////////////////////////////////

public slots:
    void deal_sim_ctrl_slot(const QJsonObject &obj);
    //////////////////////////////////////////////////////////////////////////////////////////
    //review
    void deal_sim_review_ctrl_slot(const QJsonObject &obj);
    void deal_sim_review_slot(const QJsonObject &obj);
    void deal_record_ctrl_slot(const QJsonObject &obj);
    void environment_init_succeed_slot();
public:
    QString deal_runtime(const QString& ctrltype,const QString& ctrlparam,const QString& simid);
    void deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata);
private:
    HttpServer* m_phttpserver;
    stdutils::OriThread *m_pHttpServerRunningThread;

    COMM_CHANNEL_INFO m_publish_process_status;
    COMM_CHANNEL_INFO m_subscribe_sensorclusterervice_status;
    COMM_CHANNEL_INFO m_subscribe_commclusterservice_status;
    COMM_CHANNEL_INFO m_subscribe_commphysicslayerservice_status;
    COMM_CHANNEL_INFO m_subscribe_cognitiveclusterservice_status;
    COMM_CHANNEL_INFO m_subscribe_gaeactorhub_status;

    KlusterWebSocketServer* m_logWbs;

    UINT32 m_group_status;
    double m_speed;
    UINT64 m_stepinterval;
    QString m_ctrlparam;
    QString m_simname;

    bool m_bGaeactor_connected;

    iagnt::InstagentAxnScript * m_pActionScript = nullptr;
    iagnt::InstagentOODAScript * m_pOODAScript = nullptr;
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    iagnt::StateEvaluatorSpaceManager * m_pStateEvaluatorSpaceManager = nullptr;
    iagnt::ExprtkScriptFunctionPool *m_pExprtkScriptFunctionPool = nullptr;
#endif
    bool m_first_start = true;
};
}
#endif // GAEACTOR_HUB_MANAGER_H
