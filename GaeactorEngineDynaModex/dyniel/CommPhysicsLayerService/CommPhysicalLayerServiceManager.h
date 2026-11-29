#ifndef COMMPHYSICALLAYERSERVICEMANAGER_H
#define COMMPHYSICALLAYERSERVICEMANAGER_H
#include "eventdriverparamdefine.h"
#include <QObject>
#include "base_define.h"
#include "gaeactor_comm_interface.h"
#include <QReadWriteLock>
#include "ConnectionGraph.h"

#include <algorithm>
#include <unordered_map>
#include <tuple>
#include <list>
#include <memory>
#include <geos/geom/Geometry.h>
#include <geos/geom/GeometryFactory.h>
#include <geos/index/strtree/STRtree.h>
#include <geos/geom/prep/PreparedGeometry.h>

#include "TaskThreadPool.h"

namespace ggph {
class GainGraphBase;
}

namespace frqdst {
class FreqHoppingBase;
};

namespace msg {
namespace ProcessTransInfo {
class msg_Agent_Changed_array;
};
};

namespace phylyr {

struct tagEdgeInfo
{
    double snr;
    double sinr;
    double bandwidth;
};

struct tagEdge
{
    tagEdgeInfo edgeinfo;
    UINT64 n1;
    UINT64 n2;
    bool positive;
    tagEdge()
    {

    };


    tagEdge(const UINT64& _n1,
            const UINT64& _n2,
            const tagEdgeInfo& _edgeinfo,
            bool _positive)
        :edgeinfo(_edgeinfo),
        n1(_n1),
        n2(_n2),
        positive(_positive)
        {

        };
};



struct tagCommPhysics{
    std::unordered_map<QString,gaeacomm::tagPhysics> m_Physics;
    QString m_iffcode;
    QStringList m_clusterCodes;
};

struct tagCommModsigStatus{
    struct tagCommModsigInfo{
        int invalidcout = 0;
        bool bValid = false;
        bool linkValid = false;
        bool observed_current = false;
        bool explicit_remove = false;
        quint8 frequseage = 0;
        bool has_sensing_connection = false;
        gaeacomm::SensingConnection sensing_connection{};
    };

    std::unordered_map<UINT64,std::unordered_map<UINT64,tagCommModsigInfo>> m_status_aid_modsig;
    void reset_status_aid_modsig()
    {
        auto itor = m_status_aid_modsig.begin();
        while(itor != m_status_aid_modsig.end())
        {
            std::unordered_map<UINT64,tagCommModsigInfo> &modsig_status = itor->second;
            auto itor2 = modsig_status.begin();
            while(itor2 != modsig_status.end())
            {
                itor2->second.bValid = false;
                itor2->second.linkValid = false;
                itor2->second.observed_current = false;
                itor2->second.explicit_remove = false;
                itor2++;
            }
            itor++;
        }
    }

    void clear_status_aid_modsig()
    {
        auto itor = m_status_aid_modsig.begin();
        while(itor != m_status_aid_modsig.end())
        {
            std::unordered_map<UINT64,tagCommModsigInfo> &modsig_status = itor->second;
            auto itor2 = modsig_status.begin();
            while(itor2 != modsig_status.end())
            {
                if(!itor2->second.bValid)
                {
                    itor2 = modsig_status.erase(itor2);
                    continue;
                }
                itor2++;
            }

            if(modsig_status.empty())
            {
                itor = m_status_aid_modsig.erase(itor);
                continue;
            }
            itor++;
        }
    }

};

class CommPhysicalLayerServiceManager : public QObject
{
    Q_OBJECT
public:
#ifdef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
private:
    CommPhysicalLayerServiceManager(QObject *parent = nullptr);
public:
    static CommPhysicalLayerServiceManager & getInstance();
#else
    explicit CommPhysicalLayerServiceManager(QObject *parent = nullptr);
#endif
    ~CommPhysicalLayerServiceManager();

    void start();
    void stop();
    void deal_status_to_gaeactor_hub_manager(bool bStatus = true);

    void deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata);
private:
    void init();
    void append(const UINT64& bid);
    void remove(const UINT64& bid);

    void reset();

    void update_agent_(const QJsonObject&agentinfo);
    QString get_redis_commphysicallayerservice_key();
    QString get_redis_commphysicallayerservice_channel();


    void deal_agent_physicallayer(const uint64_t& agentbid, const tagCommPhysics& _tagCommPhysics);
#ifndef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
    void deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata);
    void publish_agent_update_index(const UINT64 &_agent_changed_sync_data_index);
#endif
    void eventdriver_callback(eventparam::event_param_base* pParam, const UINT64 &event_id, const E_EVENT_TYPE_ID &eventtype);

    void deal_physicallayer_event_callback(const tagPhysicallayerItem& eventdata);

private:

    void update_power_and_noise(const UINT64& aid,const UINT64 &bid, const QString& modsig, double power_after_loss, double noise_power);
    void reset_power_interference(const UINT64& bid);
    void reset_power_suppression(const UINT64& bid);
    void add_power_interference(const UINT64& bid, const double&  interference_power);
    void add_power_suppression(const UINT64& bid, const double& suppression_power);
    double get_SNR(const UINT64& aid, const UINT64& bid, const QString& modsig);
    double get_SINR(const UINT64& aid, const UINT64& bid, const QString& modsig);

    void update_agent_bid_Physics(const uint64_t &agentid);

private:
    // Refactored helper functions for deal_agent_physicallayer
    using AidsPhysicsMap = std::unordered_map<UINT64, std::tuple<QString, QStringList, std::list<gaeacomm::tagSmd>>>;

    void collectAidsPhysics(UINT64 agentbid, AidsPhysicsMap& aidsPhysics);

    bool calculateLinkPower(UINT64 bid, UINT64 aid,
                            const QString& aIff, const QString& bIff,
                            gaeacomm::tagSmd& smd, const gaeacomm::tagPhysics& bPhys,
                            double& pwrAfterLoss, double& pwrNoise, double& freqB);

    void updateAndPublishEdge(UINT64 aid, UINT64 bid,
                             const QString& modsig, const QString& aIff, const QString& bIff,
                             const QStringList& aClusters, const QStringList& bClusters,
                             double freqB, gaeacomm::tagSmd& smd, bool isFreqMatch, UINT8 usage);

    void cleanupInvalidConnections(UINT64 bid);

    // Weather impact calculation
    double calculateWeatherAttenuation(double freqHz,
                                      double lonA, double latA, double hgtA,
                                      double lonB, double latB, double hgtB);

    void updateWeatherPolygons(const QJsonArray& features);

public:
    struct WeatherPolygon {
        QString areaId;
        double rainRate; // mm/h
        std::shared_ptr<geos::geom::Geometry> footprint;
        std::shared_ptr<geos::geom::prep::PreparedGeometry> prepared;
    };

private:
    QReadWriteLock m_weatherMutex;
    std::vector<std::shared_ptr<WeatherPolygon>> m_weatherPolygons;
    std::unique_ptr<geos::index::strtree::STRtree> m_weatherTree;

private:
    uint64_t m_commphysicallayerservice_id;

    QReadWriteLock m_agent_bids_mutex;
    std::unordered_map<UINT64,UINT64> agent_bids_;

    /**
     * @brief modsig_gaingraphs_
     * each modsig may possess a gaigraph
     */
    QReadWriteLock m_modsig_gaingraphs_mutex;
    QHash<UINT64, ggph::GainGraphBase*> modsig_gaingraphs_;

    /**
     * @brief modsig_freqhoppings_
     * 频率提取映射
     * each modsig may possess a frequency hoppings
     */
    QReadWriteLock m_modsig_freqhoppings_mutex;
    QHash<QString, frqdst::FreqHoppingBase*> modsig_freqhoppings_;

    /**
     * @brief bid_modsig_pwr_noise_mappings
     * aid -> <modsig -> <aid, power after loss, noise power>>
     */
    QReadWriteLock m_bid_modsig_aid_pwr_noise_mappings_mutex;
    QHash<UINT64, QHash<QString, std::tuple<UINT64, double, double>>> bid_modsig_aid_pwr_noise_mappings;

    // bid -> interference power
    QReadWriteLock m_bid_interference_power_mappings_mutex;
    std::unordered_map<UINT64, double> bid_interference_power_mappings;
    // bid -> suppression power
    QReadWriteLock m_bid_suppression_power_mappings_mutex;
    std::unordered_map<UINT64, double> bid_suppression_power_mappings;


    COMM_CHANNEL_INFO m_publish_channel_commphysicallayerservice_sets_changed;
#ifndef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
    COMM_CHANNEL_INFO m_subscribe_channel_agent_update_cluster;
    COMM_CHANNEL_INFO m_publish_channel_agent_update_cluster_recv;
    COMM_CHANNEL_INFO m_subscribe_process_status;
    COMM_CHANNEL_INFO m_subscribe_weather_geojson;
#endif


    QReadWriteLock m_commPhysics_mutex;
    std::unordered_map<UINT64, tagCommPhysics> m_commPhysics;
    QReadWriteLock m_commModsigStatus_mutex;
    std::unordered_map<UINT64, tagCommModsigStatus> m_commModsigStatus;
    
    threadpoolutils::ThreadPoolProcessor<tagPhysicallayerItem> *m_comm_physical_layer_processor;
    eventutils::UVEventDriver *m_pStepEventDriver;

    UINT64 m_agent_changed_sync_data_index;
};

}



#endif // COMMPHYSICALLAYERSERVICEMANAGER_H
