#ifndef CONNECTIONGRAPH_H
#define CONNECTIONGRAPH_H

#include <QObject>
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include <iostream>
#include <unordered_set>
#include <QHash>
#include <QMutex>
#include <QJsonObject>
#include <optional>
#include "gaeacomm_export_global.h"

#include "ConnectionRedis.h"
#include "head_define.h"
#define PLACEHOLDER_STR ("placeholders")

#define THREAT_STATUS_STR ("placeholders_threatstatus")
#define COGNITIVE_PLUGIN_STR ("placeholders_cognitive")
#define AGENTDETECT_STR ("placeholders_agentdetect")
#define VALID_STR ("placeholders_valid")

#define VAL_VALID   ("true")
#define VAL_INVALID ("false")



#include <unordered_map>
#include <tuple>



namespace gaeacomm {

enum E_THREAT_STATUS
{
    E_THREAT_STATUS_UNKNOWN,
    E_THREAT_STATUS_THREAT,
    E_THREAT_STATUS_NOTHREAT,
};
#pragma pack(1)
struct SensingConnection {
    quint64     id;
    quint64 agnt_aid_;
    quint64 agnt_bid_;
    quint64 modsig_;
    quint16 fldmd_id_;
    qint32  frq_mnv_;
    qint32  frq_sdv_;
    quint8  frq_dst_;
    quint8  frq_scl_;
    quint8  frq_usg_;
    double  pwr0_watts_;
    quint32 ppgt_mdl_;
    double direction_pitch_;
    double direction_azimuth_;
    quint8 emgwpty_;
    quint8 sndwpty_;
    quint8 gaingraph_;
    quint8 sndrcv_;
    double alon_;
    double alat_;
    double ahgt_;
    int    aref_;
    quint64 aphysical_timestamp;
    double a_roll;
    double a_pitch;
    double a_yaw;
    double a_speed;
    double asim_timestamp_;
    double blon_;
    double blat_;
    double bhgt_;
    int    bref_;
    quint64 bphysical_timestamp;
    double b_roll;
    double b_pitch;
    double b_yaw;
    double b_speed;
    double bsim_timestamp_;
    double distab_;
    quint64 timestamp_;
    INT32 bvalid_;
};

struct SensingConnectionKey {
    quint64 agnt_bid;
    quint64 modsig;
    quint64 agnt_aid;
    quint8 usage;

    bool operator==(const SensingConnectionKey& other) const
    {
        return agnt_bid == other.agnt_bid
            && modsig == other.modsig
            && agnt_aid == other.agnt_aid
            && usage == other.usage;
    }
};

struct SensingConnectionKeyHash {
    std::size_t operator()(const SensingConnectionKey& key) const
    {
        return std::hash<quint64>()(key.agnt_bid)
            ^ std::hash<quint64>()(key.modsig)
            ^ std::hash<quint64>()(key.agnt_aid)
            ^ std::hash<quint8>()(key.usage);
    }
};

inline SensingConnectionKey make_sensing_connection_key(const SensingConnection& sc)
{
    return SensingConnectionKey{sc.agnt_bid_, sc.modsig_, sc.agnt_aid_, sc.frq_usg_};
}

inline SensingConnectionKey make_sensing_connection_key(const quint64& agntbid,
                                                        const quint64& modsig,
                                                        const quint64& agntaid,
                                                        const quint8& usage)
{
    return SensingConnectionKey{agntbid, modsig, agntaid, usage};
}

struct TargetInformationBase {

    quint64     target_index_;
    quint64     sensor_modsig_id_;
    quint64     sensor_route_id_;
    quint64     agent_bid;
    double      rt_target_lon_;
    double      rt_target_lat_;
    double      rt_target_hgt_;
    int         rt_target_ref_;
    double      rt_target_sim_timestamp;
    quint64     handling_agnt_ids_hash_key;
    int32_t     lifespan_ms_;
    qint64      update_timestamp_;
    bool bvalid_;
};

struct tagPhysics
{
    quint8 emgwpty;
    quint8 sndwpty;
    double frqmean;
    double frqvarn;
    INT32 frqdist;
    double wavescale;
    UINT8 frqusage;
    UINT8 wavesndrcv;
    double pwr_watts;
    INT32 ppgt_mdl;
    quint8 gaingraph_;
};

struct tagSmd
{
    tagPhysics _tagPhysics;

    UINT64 tmpl_modsig;
    UINT64 modsig_id;

    double direction_pitch_;
    double direction_azimuth_;
    double alon_;
    double alat_;
    double ahgt_;
    int    aref_;
    double asim_timestamp_;
    double blon_;
    double blat_;
    double bhgt_;
    int    bref_;
    double bsim_timestamp_;
    double distab_;
    quint64 timestamp_;
};


#pragma pack()

class GAEACOMM_EXPORT SensingConnectionHash {

public:
    SensingConnectionHash();
    void clear();
    bool has_index(quint64 index);
    void set_sensing_connections(std::unordered_map<quint64, std::tuple<SensingConnection,bool>> && sensingconnections);
    void reset_sensing_connection_status();
    std::unordered_map<quint64, std::tuple<SensingConnection,bool>> get_invalid_sensing_connections();
    void clear_invalid_sensing_connections();
    void update_sensing_connection(SensingConnection&& sc);
    void clear_sensing_connection(const quint64 &agnt_aid_);
    SensingConnection* get_sensing_connection(quint64 index);
    QList<quint64> indices();
private:
    std::unordered_map<quint64, std::tuple<SensingConnection,bool>> scs;
};



struct GAEACOMM_EXPORT CommConnection {

    int id_;                   // comm connection id as primary key

    std::string commsndaid_;   // comm sending agent A id
    std::string commrcvbid_;   // comm receiving agent B id
    std::string modsig_;       // comm modsig

    double frqmean_;
    double frqvarn_;
    int    frqdist_;
    double wavescale_;
    uint8_t frqusage_;  // usage enums as uint8_t
    uint8_t sndrcvtype_;

    std::vector<char> modulationblob_;  //  binary format

    CommConnection();

    CommConnection(const std::string& aid,
                   const std::string& bid,
                   const std::string modsig,
                   double frqmean,
                   double frqvarn,
                   int frqdist,
                   double wavescale,
                   uint8_t frqusage,
                   uint8_t sndrcvtype);

};


struct GAEACOMM_EXPORT TargetInformation {

    TargetInformationBase targetinfo_base;
    std::vector<quint64> handling_agnt_ids_;

    TargetInformation();

    TargetInformation(const quint64&     target_index,
                      const quint64&     sensor_modsig_id,
                      const quint64&     sensor_route_id,
                      const double&      rt_target_lon,
                      const double&      rt_target_lat,
                      const double&      rt_target_hgt,
                      const int&         rt_target_ref,
                      const int32_t&     lifespan_ms,
                      const qint64&      update_timestamp,
                      const bool&        bvalid);

};

struct GAEACOMM_EXPORT TargetInformationHash {


    bool has_target(quint64 target_id, quint64 modsigid);

    /**
     * @brief checkout_targetinfo
     * 如果存在就返回指针，否则新建后返回指针
     * @param target_id
     * @param modsigid
     * @return
     */
    TargetInformation* checkout_targetinfo(quint64 target_id, quint64 modsigid);

    /**
     * @brief targets_
     * <target id, modsig id> -> Target Information
     */
    QHash<QPair<quint64, quint64>, TargetInformation> targets_;


};


class GAEACOMM_EXPORT ConnectionGraph : public QObject
{
    Q_OBJECT
public:
    explicit ConnectionGraph(QObject *parent = nullptr);

    ~ConnectionGraph();
    /**
     * @brief updateSensingGraph
     * 更新A-alpha-B的数据到图
     * @param agntaid
     * @param agntbid
     * @param modsig
     * @param fldmdid
     * @param frq_mnv
     * @param frq_sdv
     * @param frq_dst
     * @param frq_scl
     * @param frq_usg
     * @param pwr0_watts
     * @param ppgt_mdl
     * @param alon
     * @param alat
     * @param ahgt
     * @param aref
     * @param blon
     * @param blat
     * @param bhgt
     * @param bref
     * @param distab
     */
    
    //--/
    void updateSensingGraph(E_EVENT_MODE bValid,
                            const quint64 &agntaid,
                            const quint64 &agntbid,
                            const quint64 &modsig,
                            const quint16 &fldmdid,
                            const qint32 &frq_mnv,
                            const qint32 &frq_sdv,
                            const quint8 &frq_dst,
                            const quint8 &frq_scl,
                            const quint8 &frq_usg,
                            const double &pwr0_watts,
                            const quint32 &ppgt_mdl,
                            const double &direction_pitch,
                            const double &direction_azimuth,
                            const quint8 &emgwpty,
                            const quint8 &sndwpty,
                            const quint8 &gaingraph,
                            const quint8 &sndrcv,
                            const double &alon,
                            const double &alat,
                            const double &ahgt,
                            const int &aref,
                            const double &asim_timestamp,
                            const double &blon,
                            const double &blat,
                            const double &bhgt,
                            const int &bref,
                            const double &bsim_timestamp,
                            const double &distab,
                            const quint64& timestamp);

    //--/
    void purgeSensingGraph();

    /**
     * @brief getSensingConnectionHash
     * 如果获取失败，返回false，成功返回true
     * @param agntbid
     * @param modsig
     * @param usage
     * @param scs
     * @return
     */
    
//--/
    bool getSensingConnectionHash(const quint64&  agntbid,
                                  const quint64&  modsig,
                                  const quint8& usage,
                                  SensingConnectionHash& scs,
                                  SensingConnectionHash &scs_invalid);

    /**
     * @brief updateTargetInfoList
     * 更新目标相关位置和生命周期时间
     * @param target_index
     * @param sensor_modsig_id
     * @param sensor_route_id
     * @param rt_target_lon
     * @param rt_target_lat
     * @param rt_target_hgt
     * @param rt_target_ref
     * @param lifespan_ms
     * @param update_timestamp
     */
    //--/

    void updateTargetInfoList(const QString &target_fusion_id,
                              const quint64 &_sensorCoreId,
                              const quint64 &target_index,
                              const quint64 &sensor_modsig_id,
                              const quint64 &sensor_route_id,
                              const quint64 &agent_bid,
                              const double  &rt_target_lon,
                              const double  &rt_target_lat,
                              const double  &rt_target_hgt,
                              const int     &rt_target_ref,
                              const double  &rt_target_sim_timestamp,
                              const double  &rt_sense_lon,
                              const double  &rt_sense_lat,
                              const double  &rt_sense_hgt,
                              const int     &rt_sense_ref,
                              const double  &rt_sense_sim_timestamp,
                              const int32_t &lifespan_ms,
                              const qint64  &update_timestamp,
                              const bool    &bsensingvalid);
    //--/
    void purgeTargetInfoList();

    /**
     * @brief updateTargetInfoMajorHandlingAgentIds
     * 提取目标后更新处理agentId列表
     * @param target_index
     * @param sensor_modsig_id
     * @param handling_agent_ids
     */
    //--/
    void updateTargetInfoMajorHandlingAgentIds(const quint64 &_sensorCoreId,
                                               const quint64&     target_index,
                                               const quint64&     sensor_modsig_id,
                                               const quint64 &agent_bid, const QString &iffcode,
                                               const std::vector<quint64>&     handling_agent_ids);

    /**
     * @brief getTargetInfoMajorHandlingAgentIds
     * 获得某个感知域下某个目标的处理agent id列表
     * @param target_index
     * @param sensor_modsig_id
     * @param handling_agent_ids
     */
    //--/
    void getTargetInfoMajorHandlingAgentIds(const quint64 &_sensorCoreId,
                                            const quint64&     target_index,
                                            const quint64&     sensor_modsig_id,
                                            const quint64 &agent_bid,
                                            const QString &iffcode,
                                            std::vector<quint64>&     handling_agent_ids);

    /**
     * @brief getTargetInfoTargetIndices
     * 获得某个感知域所有相关感知到的目标
     * @param sensor_modsig_id
     * @param target_indices
     */
    //--/
    void getTargetInfoTargetIndices(const quint64&     sensor_modsig_id,
                                    std::vector<quint64>&     target_indices);



    /**
     * @brief is_freq_overlapping
     * 判断两个频率是否有重叠
     * @param sc1
     * @param sc2
     * @return
     * true: 有重叠
     * false: 无重叠
    */
    static bool is_freq_overlapping(const SensingConnection& sc1,
                                    const SensingConnection& sc2,
                                    double offset = 0.5);

    static bool is_physics_overlapping(const tagPhysics& phc1,
                                       const tagPhysics& phc2);




    /**
     * @brief apply_propagation_model
     * @param pwr0_watts
     * @param ppgt_mdl
     * @return
     */
    static double apply_propagation_model(const SensingConnection& sc,
                                          const double& pwr0_watts,
                                          const quint32& ppgt_mdl);




//--/
    static const QString& get_sensing_hash_bid_head();
//--/
    static const QString& get_edge_hash_head();
//--/
    static const QString& get_sensing_pattern_head();
//--/
    static const QString& get_sensing_hash_field_modsig_head();
//--/
    static const QString& get_sensing_hash_field_b_msig_to_a_head();
//--/
    static const QString& get_target_pattern_head();
//--/
    static const QString& get_target_hashkey_head();
//--/
    static const QString& get_iff_agent_hashkey_head();
//--/
    static const QString& get_target_hash_field_modsig_head();
    /////////////////////////////////////////////////////////////////////////////////////////////////////


//--/
    static QString get_sensing_hash_bid_head_key(const uint64_t& agentid);
//--/
    static QString get_edge_hash_head_key(const uint64_t& agentaid, const uint64_t& agentbid, bool isagentabSensor, bool isagentbbSensor, UINT8 frqusage);



//--/
    static QString get_sensing_hash_field_modsig_key(const uint64_t& id);
//--/
    static QString get_sensing_hash_field_b_msig_to_a_key(const uint64_t& bid,const uint64_t& modsigid);

//--/
    static QString get_target_hashkey(const uint64_t& id,const quint64 &_sensorCoreId,const quint64 &agent_bid,const QString &iffcode);
//--/
    static QString get_iff_agent_hashkey(const QString &iffcode,const quint64 &agent_bid);

//--/
    static QString get_target_hash_field_modsig_key(const uint64_t& id);

//--/
    static std::vector<double> target_mean_location(const UINT64 & agentid,const QString& agent_iffcode, const QString& targetidstr, const QString& filterparam="agentid_iffcode");
//--/
    static std::unordered_map<QString, std::tuple<LocationInformationBase,std::unordered_set<UINT64>>> get_all_target_handling_id_location(const UINT64 & agentid,const QString& agent_iffcode, const QString& filterparam="agentid_iffcode");
//--/
    static bool update_handing_id_key_threat_status(const QString& handing_id_key, bool bThreat);
//--/

    static bool update_handing_id_threat_status(const UINT64& handing_id, const UINT64 &target_index, bool bThreat);
//--/
    std::optional<gaeacomm::E_THREAT_STATUS> get_handing_id_key_threat_status(const QString& handing_id_key);
//--/
    std::optional<gaeacomm::E_THREAT_STATUS> get_handing_id_threat_status(const UINT64& handing_id, const UINT64 &target_index);

//--/
    static std::optional<LocationInformationBase> get_handing_id_location(const UINT64& handing_id, const UINT64 &target_index);
//--/
    static std::optional<LocationInformationBase> get_handing_id_key_location(const QString& handing_id_key);

//--/
    static bool update_handing_agents(const QString& _hash_handling_agnt_ids_hash_key, const std::vector<quint64>& handling_agent_ids,bool bClearOld = true);
//--/
    static bool get_handing_agents(const QString& _hash_handling_agnt_ids_hash_key, std::vector<quint64>& handling_agent_ids);

//--/
    static std::optional<QString> get_target_fusion_id(const UINT64 & agentid,const QString &targetidstr, const QString &agent_iffcode);


    static QJsonObject SensingConnection_to_json(const SensingConnection& sc);
    static QJsonObject TargetInformationBase_to_json(const TargetInformationBase& sc);

private:
    QMutex m_sensingGraphData_mutex;
    std::unordered_map<SensingConnectionKey, gaeacomm::SensingConnection, SensingConnectionKeyHash> m_sensingGraphData;

    QMutex m_targetinformationData_mutex;
    std::unordered_map<EVENT_KEY_TYPE, gaeacomm::TargetInformationBase> m_targetinformationData;



    /////////////////////////////////////////////////////////////////////////////////////////////////////
    static QString m_sns_bid_;
    static QString m_sns_;
    static QString m_edge_;
    static QString m_sns_msig_;
    static QString m_sns_b_m_to_a_;
    static QString m_trt_;
    static QString m_trt_id_;
    static QString m_iff_agent_id_;
    static QString m_trt_msig_;

};
}

#endif // CONNECTIONGRAPH_H
