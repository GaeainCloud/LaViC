#ifndef CONNECTIONREDIS_H
#define CONNECTIONREDIS_H

#include <QObject>
#include "gaeacomm_export_global.h"

#include <optional>
#include "head_define.h"

#include <QMutex>
#include <QJsonObject>


#define PLACEHOLDER_AGENT_FIELD_STR ("placeholders_agent")
#define PLACEHOLDER_PATTERN_FIELD_STR ("placeholders_pattern")
#define PLACEHOLDER_MODSIG_FIELD_STR ("placeholders_modsig")
#define PLACEHOLDER_COMMSTACKCFG_FIELD_STR ("placeholders_commstackconfig")
#define PLACEHOLDER_IFFCODE_FIELD_STR ("placeholders_iffcode")

#define LOCATION_STR ("placeholders_location")

#define DECLARE_SETTING_VARIABLE(VARNAME)\
private:\
    static std::string m_##VARNAME;\
    public:\
    inline static const std::string&  get_##VARNAME() {\
        return m_##VARNAME;\
};\

#define DECLARE_SETTING_VARIABLE_QS(VARNAME)\
private:\
    static QString m_##VARNAME;\
    public:\
    inline static const QString&  get_##VARNAME() {\
        return m_##VARNAME;\
};\
 \

typedef struct tagOODAKEY
{
    QString src;
    QString dst;
    QString ooda_type;
}OODA_KEY;

namespace threadpoolutils {
template <typename T>
class ThreadPoolProcessor;
};

namespace std {
template<> struct hash<OODA_KEY> {
    size_t operator()(const OODA_KEY& p)const {
        return hash<QString>()(p.src) ^ \
               hash<QString>()(p.dst) ^ \
               hash<QString>()(p.ooda_type);
    }
};
template <>
struct equal_to<OODA_KEY> {
    bool operator()(const OODA_KEY& left, const OODA_KEY& right) const {
        return ((left.src == right.src) && (left.dst == right.dst) && (left.ooda_type == right.ooda_type));
    }
};
};


namespace gaeacomm {

#pragma pack(1)

struct LocationInformationBase {
    double      rt_target_lon_;
    double      rt_target_lat_;
    double      rt_target_hgt_;
    int         rt_target_ref_;
    double      rt_target_sim_timestamp;
    double      speed;
    double      roll;
    double      pitch;
    double      azimuth;
    bool bvalid_;
};
#pragma pack()

enum E_AGENT_RELATIONSHIP
{
    E_AGENT_RELATIONSHIP_PARENT_ATTACH,
    E_AGENT_RELATIONSHIP_PARENT_DETACH,
    E_AGENT_RELATIONSHIP_CHILD_ATTACH,
    E_AGENT_RELATIONSHIP_CHILD_DETACH,
    E_AGENT_RELATIONSHIP_CHILD_COLLABORATE
};


class GAEACOMM_EXPORT ConnectionRedis
{
public:

    enum E_OODA_PROCESS_TYPE
    {
        E_OODA_PROCESS_TYPE_UPDATE,
        E_OODA_PROCESS_TYPE_TRIGGER,
        E_OODA_PROCESS_TYPE_PUBLISH,
        E_OODA_PROCESS_TYPE_RESET,
        E_OODA_PROCESS_TYPE_REMOVE,
    };

    struct tagOODAItem
    {
        E_OODA_PROCESS_TYPE m_process_type;
        /////////////////////////////////////////////////////
        QString m_status;
        QString m_status_content;

        QString src;
        QString dst;
        QString ooda_type;
        double src_lon;
        double src_lat;
        double src_hgt;
        int src_ref;
        double src_sim_timestamp;
        double dst_lon;
        double dst_lat;
        double dst_hgt;
        int dst_ref;
        double dst_sim_timestamp;
        bool bUpdatePeriod;
    };

    typedef std::function<void (const tagOODAItem &)> deal_ooda_data_callback;

    static ConnectionRedis& getInstance();
    ~ConnectionRedis();

    static QString get_iffcode_head_key(const QString &iffcode);
    static QString get_iffcode_field_head_key(const uint64_t &id);
    static QString get_agent_hash_head_key(const uint64_t& agentid);
    static QString get_modsig_hash_head_key(const uint64_t& modsigid);
    static QString get_attach_hash_head_key(const uint64_t& agentid);
    static QString get_attach_hash_field_head_key(const uint64_t& agentid);
    static QString get_ooda_head_key(const QString& src,const QString& dst);

    static QString get_tgtfsn_id_key(const quint64 &target_index, const uint64_t& handlehashkey);

    static std::optional<std::string> get_iffcode_fusion_id(const QString& iffcode);
    static std::optional<std::string> get_fusion_id_iffcode(const QString& fusion_id);


    static std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>> getAttachChildAgentids(const UINT64 & agentid, bool isAttached = false, bool bContainsParent = true);
    static std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>> getCollaborateAgentids(const UINT64 & agentid);


    static std::optional<LocationInformationBase> get_agent_location(const UINT64& agentid);
    static void update_agent_location(const UINT64& agentid, const LocationInformationBase& location);



    void set_deal_ooda_data_callback(deal_ooda_data_callback _deal_ooda_data_callback);

    void update_ooda_trigger();
    void update_status_trigger_publish(const QString& status, const QString& status_content);
    void update_ooda_content(const QString &src,
                                    const QString &dst,
                                    const QString &ooda_type,
                                    const double &src_lon,
                                    const double &src_lat,
                                    const double &src_hgt,
                                    const int &src_ref,
                                    const double &src_sim_timestamp,
                                    const double &dst_lon,
                                    const double &dst_lat,
                                    const double &dst_hgt,
                                    const int &dst_ref,
                                    const double &dst_sim_timestamp,
                                    bool bUpdatePeriod = true);
    void remove_ooda_content(const QString &src,
                             const QString &dst,
                             const QString &ooda_type);
    void reset_ooda_update_frames();


private:

    void deal_ooda_event_callback(const tagOODAItem& eventdata);

    void update_ooda_trigger_publish(const QString& hashkey,const QString& fieldkey,const QString& status);
    void deal_update_ooda_trigger();
    void deal_update_status_trigger_publish(const QString& status, const QString &status_content);
    void deal_update_ooda_content(const QString &src,
                                    const QString &dst,
                                    const QString &ooda_type,
                                    const double &src_lon,
                                    const double &src_lat,
                                    const double &src_hgt,
                                    const int &src_ref,
                                    const double &src_sim_timestamp,
                                    const double &dst_lon,
                                    const double &dst_lat,
                                    const double &dst_hgt,
                                    const int &dst_ref,
                                    const double &dst_sim_timestamp,
                                    bool bUpdatePeriod = true);
    void deal_remove_ooda_content(const QString &src,
                                  const QString &dst,
                                  const QString &ooda_type);
    void deal_reset_ooda_update_frames();
private:
    ConnectionRedis();

    /////////////////////////////////////////////////////////////////////////////////////////////////////

    DECLARE_SETTING_VARIABLE(base_log_dir);
    DECLARE_SETTING_VARIABLE(commclusterservice_sets);
    DECLARE_SETTING_VARIABLE(commphysicallayerservice_sets);
    DECLARE_SETTING_VARIABLE(sensorclusterservice_sets);
    DECLARE_SETTING_VARIABLE(cognitiveclusterservice_sets);
    DECLARE_SETTING_VARIABLE(doctrineclusterservice_sets);
    DECLARE_SETTING_VARIABLE(gaeactorhub_sets);
    DECLARE_SETTING_VARIABLE(gaeactorhub_);
    DECLARE_SETTING_VARIABLE(gaeactorhub_simparams_);
    DECLARE_SETTING_VARIABLE(iffcode_);
    DECLARE_SETTING_VARIABLE(iffcode_sensor_fusion_unit_id);
    DECLARE_SETTING_VARIABLE(ooda_);
    DECLARE_SETTING_VARIABLE(agent_);
    DECLARE_SETTING_VARIABLE(modsig_);
    DECLARE_SETTING_VARIABLE(parent_);
    DECLARE_SETTING_VARIABLE(child_);

    DECLARE_SETTING_VARIABLE_QS(tgtfsn_id_);

    DECLARE_SETTING_VARIABLE_QS(o1_senseby);
    DECLARE_SETTING_VARIABLE_QS(o1_sampledby);
    DECLARE_SETTING_VARIABLE_QS(o2_cgntvifftransponder_threat);
    DECLARE_SETTING_VARIABLE_QS(o2_cgntvifftransponder_nothreat);
    DECLARE_SETTING_VARIABLE_QS(o2_cgntvifftransponder_unkown);
    DECLARE_SETTING_VARIABLE_QS(o2_commstacktargeting);
    DECLARE_SETTING_VARIABLE_QS(o2_iffrequest);
    DECLARE_SETTING_VARIABLE_QS(o2_iffresponse);
    DECLARE_SETTING_VARIABLE_QS(o2_iffgeneral);
    DECLARE_SETTING_VARIABLE_QS(d_handletarget);
    DECLARE_SETTING_VARIABLE_QS(a_lifeend);
    DECLARE_SETTING_VARIABLE_QS(a_explode);
    DECLARE_SETTING_VARIABLE_QS(a_launch);
    DECLARE_SETTING_VARIABLE_QS(a_intercept);
    DECLARE_SETTING_VARIABLE_QS(a_suppress);
    DECLARE_SETTING_VARIABLE_QS(a_interfere);


//    static QMutex m_ooda_update_frames_mutex;
    struct tagUpdateParam
    {
        bool bUpdatePeriod;
        UINT64 updatetimeFrames;
        UINT64 updatetimestamp;
        bool bValid;
        QJsonObject content;
    };
    std::unordered_map<OODA_KEY, tagUpdateParam> m_ooda_update_frames;
    bool m_boodapub_locked;

    threadpoolutils::ThreadPoolProcessor<tagOODAItem> *m_ooda_processor;

    deal_ooda_data_callback m_deal_ooda_data_callback;
};
}

#endif // CONNECTIONGRAPH_H
