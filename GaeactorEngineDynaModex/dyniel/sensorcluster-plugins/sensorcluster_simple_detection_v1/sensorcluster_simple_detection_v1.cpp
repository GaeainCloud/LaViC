#include "sensorcluster_simple_detection_v1.h"
#include "gaeactor_comm_interface.h"
#include "GaeaComm.h"
#include "InstFieldMediaGlobals.h"
#include "FreqHoppingFactory.h"
#include <QRandomGenerator>

#include "proto/protoc/CustomTransInfo.pb.h"

sensorcluster_simple_detection_v1::sensorcluster_simple_detection_v1(QObject *parent)
    : snscr::SensorClusterBase(parent)
{
}

sensorcluster_simple_detection_v1::~sensorcluster_simple_detection_v1()
{
}

snscr::SensorClusterBase *sensorcluster_simple_detection_v1::create_plugin(QObject *parent)
{
    sensorcluster_simple_detection_v1* t(new sensorcluster_simple_detection_v1(parent));
    return t;
}

void sensorcluster_simple_detection_v1::initialize(const quint64 &agnt_bid, const quint64 &sensor_modsig_id, const quint64 &_sensorClusterId, snscr::SensorFusionUnitBase *_pSensorFusionUnitBase, const QJsonObject &sensorCorePluginSettings)
{
    snscr::SensorClusterBase::initialize(agnt_bid, sensor_modsig_id,_sensorClusterId,_pSensorFusionUnitBase,sensorCorePluginSettings);

    m_publish_channel_detection_custom_cluster = gaeactorcomm::GaeactorComm::getInstance()
                                                     .allocProtobufPublishTopicChannel
                                                 <::msg::CustomTransInfo::msg_Agent_Trans_Array>
                                                 (SettingsConfig::getInstance()
                                                 .getTopicChannelFormat(ECAL_CHANNEL_PUBLISH_CUSTOM_INFO_STR).c_str());

    m_frq_plugin = frqdst::FreqHoppingFactory::build_freqhopping_or_null("freqhopping_uniform_wide_distribution");

}

void sensorcluster_simple_detection_v1::sense_target_route()
{
    QMutexLocker locker(&sensing_conns_mtx_);

    const auto& bid = this->agnt_bid();
    const auto& modsig = this->sensor_modsig_id();
    std::list<quint8> usages1;
    usages1.push_back(ifldmd::WAVE_PTY_USAGE_INTFERNCE);

    std::list<quint8> usages2;
    usages2.push_back(ifldmd::WAVE_PTY_USAGE_SUPRESSOR);

    std::list<quint8> usages3;
    usages3.push_back(ifldmd::WAVE_PTY_USAGE_ECHOSENSE);
#ifdef USING_TRANS_BY_ECAL
    // 提取干扰压制信号的SensingConnections，获取A-alpha-B列表
    gaeacomm::GaeaComm::getInstance().conn_channel().getSensingConnectionHash(bid, modsig, usages1, interference_conn_list_valid,interference_conn_list_invalid);
    gaeacomm::GaeaComm::getInstance().conn_channel().getSensingConnectionHash(bid, modsig, usages2, suppression_conn_list_valid,suppression_conn_list_invalid);
    // 提取回波信号的SensingConnections，获取A-alpha-B列
    gaeacomm::GaeaComm::getInstance().conn_channel().getSensingConnectionHash(bid, modsig, usages3, echosense_conn_list_valid,echosense_conn_list_invalid);
#else
    // 提取干扰压制信号的SensingConnections，获取A-alpha-B列表
    gaeacomm::GaeaComm::getInstance().conn_graph().getSensingConnectionHash(bid, modsig, usages1, interference_conn_list_valid,interference_conn_list_invalid);
    gaeacomm::GaeaComm::getInstance().conn_graph().getSensingConnectionHash(bid, modsig, usages2, suppression_conn_list_valid,suppression_conn_list_invalid);

    // 提取回波信号的SensingConnections，获取A-alpha-B列表
    gaeacomm::GaeaComm::getInstance().conn_graph().getSensingConnectionHash(bid, modsig, usages3, echosense_conn_list_valid,echosense_conn_list_invalid);
#endif
    // 一般压制要求的功率较低但频率重叠度要求较高
    if(echosense_conn_list_valid.indices().isEmpty()) return;

    ::msg::CustomTransInfo::msg_Agent_Trans_Array pmsg_tmp;
    pmsg_tmp.set_messagecode(::msg::CustomTransInfo::E_MESSAGE_CODE_DETECTION_ECHO);
    pmsg_tmp.set_agentid(std::to_string(this->agnt_bid()));
    ::msg::CustomTransInfo::msg_Trans_Element element;
    element.set_datatype(::msg::CustomTransInfo::E_DATATYPE_NUMBER);
    element.set_dataname("detection echo");
    ::msg::CustomTransInfo::msg_Detection_TargetList target_list;
    for (auto idx : echosense_conn_list_valid.indices())
    {
        auto echosensesc = echosense_conn_list_valid.get_sensing_connection(idx);
        if(!echosensesc) continue;
        quint64 radarid     = echosensesc->agnt_bid_;
        quint64 targetid    = echosensesc->agnt_aid_;
        std::string targetid_str = QString::number(targetid).toStdString();

        {
            // 获取探测波，通过探测波来决定目标位置
            static qint32 pulse = 0;

            std::list<quint8> usages;
            usages.push_back(ifldmd::WAVE_PTY_USAGE_DETECTION);
            usages.push_back(ifldmd::WAVE_PTY_USAGE__INFRARED);
            gaeacomm::GaeaComm::getInstance().conn_channel().getSensingConnectionHash(targetid, modsig, usages, detection_conn_list_valid,detection_conn_list_invalid);
            for (auto idx : detection_conn_list_valid.indices())
            {
                auto detcsc = detection_conn_list_valid.get_sensing_connection(idx);
                if(!detcsc) continue;

                ::msg::CustomTransInfo::msg_Detection_Target target;
                double radar_lon    = detcsc->alon_;
                double radar_lat    = detcsc->alat_;
                double radar_alt    = detcsc->ahgt_;
                double radar_azh    = detcsc->direction_azimuth_;
                double radar_pth    = detcsc->direction_pitch_;

                double target_lon   = detcsc->blon_;
                double target_lat   = detcsc->blat_;
                double target_alt   = detcsc->bhgt_;

                double freqmean = 0;
                // quint8 frq_dst = detcsc->frq_dst_;
                // if(!m_frq_plugin_map.contains(frq_dst)){
                //     auto frq_plugin = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(detcsc->frq_dst_);
                //     if(frq_plugin){
                //         m_frq_plugin_map.insert(frq_dst, frq_plugin);
                //     }
                // }
                // auto freq = m_frq_plugin_map[frq_dst]->probe_frequency(QDateTime::currentMSecsSinceEpoch());
                if(m_frq_plugin){
                    qint64 time_seed = QDateTime::currentMSecsSinceEpoch() + QRandomGenerator::global()->bounded(10);
                    auto freq = m_frq_plugin->probe_frequency(time_seed);
                    const auto freqHzA = std::get<frqdst::FSI_FREQUENCY>(freq);
                    freqmean = freqHzA;
                }

                if(freqmean > 0){
                    pulse++;
                }

                target.set_direction_azh(radar_azh);
                target.set_direction_pth(radar_pth);
                target.set_freq_mean(freqmean);
                target.set_pulse_num(pulse);
                target.set_azh_trun(QString::number(radar_azh, 'f', 1).toDouble());
                target.set_freq_trun(QString::number((double)freqmean/1e7, 'f', 1).toDouble());
                target.set_target_id(targetid_str);

                *target_list.add_targets() = std::move(target);

            }
            // pulse++;
        }
    }

    *element.mutable_detection_target_list() = std::move(target_list);
    *pmsg_tmp.add_elements() = std::move(element);

    gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_detection_custom_cluster, pmsg_tmp);

}

QList<quint64> sensorcluster_simple_detection_v1::route_ids_ordered()
{
    return QList<quint64>();
}

const QList<arma::vec4>& sensorcluster_simple_detection_v1::get_route(quint64 route_id)
{
    return rt_route_;
}

