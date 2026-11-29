#ifndef BASEDRIVER_H
#define BASEDRIVER_H
#include <QObject>
#include "base_define.h"
#include "head_define.h"



class BaseDataDriver:public QObject
{
    Q_OBJECT
public:
    enum E_AGENT_TYPE
    {
        E_AGENT_TYPE_INSTAGENT,
        E_AGENT_TYPE_SCENE,
    };

    enum E_DRIVER_TYPE:int
    {
        E_DRIVER_TYPE_UNKOWN,
        E_DRIVER_TYPE_AGENT,
        E_DRIVER_TYPE_PHOS
    };

    enum E_ULID_TYPE
    {
        E_ULID_TYPE_AGENT,
        E_ULID_TYPE_SENSINGMEDIA,
        E_ULID_TYPE_POI_SCENE,
        E_ULID_TYPE_POI_AGENT,
        E_ULID_TYPE_POI_SCENE_RES,
        E_ULID_TYPE_POI_AGENT_RES,
    };

    enum E_EVENT_DEAL_OBJECT_TYPE
    {
        E_EVENT_DEAL_OBJECT_TYPE_SENSOR,
        E_EVENT_DEAL_OBJECT_TYPE_ENTITY
    };

    struct tagEventItem{
        E_EVENT_MODE m_eventType;
        EVENT_INFO m_eventinfo;
        E_EVENT_DEAL_OBJECT_TYPE m_eDealType;
        UINT64 m_sensor_instagent_id;
        UINT64 m_entity_instagent_id;
        UINT64 m_counterpart_instagent_id;
        UINT64 m_event_sensor_id;
        BaseDataDriver::E_ULID_TYPE m_sensorulidType;
        BaseDataDriver::E_ULID_TYPE m_entityulidType;
        TYPE_ULID m_sensingmediaid;
        char m_sensor_iffcode[64];
        char m_entity_iffcode[64];
//        QString m_sensor_iffcode;
//        QString m_entity_iffcode;
    };

    BaseDataDriver(E_DRIVER_TYPE _driver_type, uint64_t _id, const QString& agentkey, const QJsonObject &pagentjson, QObject *parent = nullptr);
    virtual ~BaseDataDriver();
    E_DRIVER_TYPE driver_type() const;

    uint64_t id() const;
    QString getIdStr() const;
    void setId(uint64_t newId);

    virtual quint64 get_instagent_id() const;

    virtual bool is_need_step();

    virtual void eventDataDealCallback(const EVENT_KEY_TYPE &eventtitle,
                                       const tagEventItem &tagEventItm) = 0;


    virtual void slot_comm_sent_string_params(const QString& agentIdSnd,
                                              const QString& agentIdRcv,
                                              const QString& topic,
                                              const QString& subtopic,
                                              const QString& params){};

    virtual void slot_comm_sent_double_params(const QString& agentIdSnd,
                                              const QString& agentIdRcv,
                                              const QString& topic,
                                              const QString& subtopic,
                                              const double& params){};

    virtual void slot_comm_sent_position_params(const QString& agentIdSnd,
                                                const QString& agentIdRcv,
                                                const QString& topic,
                                                const QString& subtopic,
                                                const double& x,
                                                const double& y,
                                                const double& z,
                                                const double& sim_timestamp){};

    virtual void slot_comm_sent_location_params(const QString& agentIdSnd,
                                                const QString& agentIdRcv,
                                                const QString& topic,
                                                const QString& subtopic,
                                                const double& lon,
                                                const double& lat,
                                                const double& hgt,
                                                const int& ref,
                                                const double& sim_timestamp){};

    virtual void slot_comm_stack_sent_frame_params(const QString& agentIdSnd,
                                                   const QString& agentIdRcv,
                                                   const QString& cmmstkUsage,
                                                   const QString& engineKeyedName,
                                                   const QString& frameHexTxt,
                                                   const uint64_t &i_frame_timestamp){};


    QStringList AgentUsageLabelstr() const;

    QString getAgentName() const;

    QString getAgentDesc() const;

    virtual QString agentkey() const;
    virtual void setagentkey(const QString &agentkey);

    virtual QString iffcode() const;
    virtual void setIffcode(const QString &newIffcode);

    virtual QStringList clusterCodesjsa() const;
    virtual void setClusterCodesjsa(const QStringList &newClusterCodesjsa);

    virtual QString agentLabel() const;
    virtual void setagentLabel(const QString &agentLabel);

signals:
    void removeSig(E_DRIVER_TYPE drivertype);
protected:
    E_DRIVER_TYPE m_driver_type;
    uint64_t m_id;
    QString m_agentkey;
    QStringList m_AgentUsageLabelstr;

    QString agentName;
    QString agentDesc;
};
#endif // BASEDRIVER_H
