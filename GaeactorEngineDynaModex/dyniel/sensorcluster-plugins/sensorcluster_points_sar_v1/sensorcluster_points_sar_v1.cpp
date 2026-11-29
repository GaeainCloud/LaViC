#include "sensorcluster_points_sar_v1.h"
#include "GaeaComm.h"
#include "InstFieldMediaGlobals.h"

#include "proto/protoc/SARMotionInfo.pb.h"
#include "proto/protoc/CustomTransInfo.pb.h"

#define ECAL_CHANNEL_SAR_MOTION_UPDATE_STR_SRC ("sar_motion_update_src")
#define ECAL_CHANNEL_SAR_MOTION_UPDATE_STR_RES ("sar_motion_update_res")


sensorcluster_points_sar_v1::sensorcluster_points_sar_v1(QObject *parent)
    : snscr::SensorClusterBase(parent)
{
}

sensorcluster_points_sar_v1::~sensorcluster_points_sar_v1()
{
}

snscr::SensorClusterBase *sensorcluster_points_sar_v1::create_plugin(QObject *parent)
{
    sensorcluster_points_sar_v1* t(new sensorcluster_points_sar_v1(parent));
    return t;
}

void sensorcluster_points_sar_v1::initialize(const quint64 &agnt_bid, const quint64 &sensor_modsig_id, const quint64 &_sensorClusterId, snscr::SensorFusionUnitBase *_pSensorFusionUnitBase, const QJsonObject &sensorCorePluginSettings)
{
    snscr::SensorClusterBase::initialize(agnt_bid, sensor_modsig_id,_sensorClusterId,_pSensorFusionUnitBase,sensorCorePluginSettings);

    m_subscribe_channel_sar_motion_update_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::SARMotionInfo::msg_SARMotionResult>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_SAR_MOTION_UPDATE_STR_RES).c_str());

    gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::SARMotionInfo::msg_SARMotionResult>(m_subscribe_channel_sar_motion_update_cluster,
                                                                                                                          std::bind(&sensorcluster_points_sar_v1::deal_sar_motion_update_callback,
                                                                                                                                    this,
                                                                                                                                    std::placeholders::_1,
                                                                                                                                    std::placeholders::_2));

    m_publish_channel_sar_motion_update_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel<::msg::SARMotionInfo::msg_SARMotionInfo>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_SAR_MOTION_UPDATE_STR_SRC).c_str());

    m_publish_channel_sar_motion_custom_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel<::msg::CustomTransInfo::msg_Agent_Trans_Array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_PUBLISH_CUSTOM_INFO_STR).c_str());

#if 0
#if (defined(_WIN32)||defined(_WIN64)) /* WINDOWS */
    aos::AosKernelCommon::start_process_detached("sar_runtime.exe", QString::number(this->sensor_modsig_id()));
#else /* UNIX */
    aos::AosKernelCommon::start_process_detached("sar_runtime", QString::number(this->sensor_modsig_id()));
#endif
#endif
}

void sensorcluster_points_sar_v1::sense_target_route()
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
    // 提取回波信号的SensingConnections，获取A-alpha-B列表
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


    // qDebug() << "[DEBUG]: echo num: " << echosense_conn_list_valid.indices().size() << " ****************************************";
//    ::msg::MPARMotionInfo::msg_MPARMotionInfo_Array mpar_motion_info_array;
    // package_num = 0;
    for (auto idx : echosense_conn_list_valid.indices())
    {
        // 插值，并将目标信息传输到mpar中
        auto echosensesc = echosense_conn_list_valid.get_sensing_connection(idx);
        if(!echosensesc) continue;
        quint64 radarid     = echosensesc->agnt_bid_;
        quint64 targetid    = echosensesc->agnt_aid_;
        double radar_az     = echosensesc->b_yaw;
        double tgt_az       = echosensesc->a_yaw;

        ::msg::SARMotionInfo::msg_SARMotionInfo sar_motion;
        sar_motion.set_radarazimuth(radar_az);
        sar_motion.set_targetazimuth(tgt_az);
        QString t2r = QString("%1-%2").arg(targetid).arg(radarid);
        sar_motion.set_target2rardarid(t2r.toStdString());

        gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_sar_motion_update_cluster, sar_motion);

        {
            // 获取探测波，通过探测波来决定目标位置

//            std::list<quint8> usages;
//            usages.push_back(ifldmd::WAVE_PTY_USAGE_DETECTION);
//            usages.push_back(ifldmd::WAVE_PTY_USAGE__INFRARED);
//            gaeacomm::GaeaComm::getInstance().conn_channel().getSensingConnectionHash(targetid, modsig, usages, detection_conn_list_valid,detection_conn_list_invalid);
//            for (auto idx : detection_conn_list_valid.indices())
//            {
//                auto detcsc = detection_conn_list_valid.get_sensing_connection(idx);
//                if(!detcsc) continue;

////                double radar_lon    = detcsc->alon_;
////                double radar_lat    = detcsc->alat_;
////                double radar_alt    = detcsc->ahgt_;
////                double radar_azh    = -detcsc->direction_azimuth_;
////                double radar_pth    = detcsc->direction_pitch_;

////                double target_lon   = detcsc->blon_;
////                double target_lat   = detcsc->blat_;
////                double target_alt   = detcsc->bhgt_;
////                double target_azh   = detcsc->b_yaw;
////                double target_pth   = detcsc->b_pitch;

//                // TODO:
//                // SAR雷达接入
//                //将目标和雷达相关计算参数发送给sar_runtime进程
//                // 注意需要统一相对于当前景中心做偏移求解，计算量较大，可以使用低频率计算更新SAR结果


//            }
        }
    }

}

QList<quint64> sensorcluster_points_sar_v1::route_ids_ordered()
{
    return QList<quint64>();
}

const QList<arma::vec4>& sensorcluster_points_sar_v1::get_route(quint64 route_id)
{
    return rt_route_;
}

void sensorcluster_points_sar_v1::deal_sar_motion_update_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::SARMotionInfo::msg_SARMotionResult *pdata)
{
    ::msg::SARMotionInfo::msg_SARMotionResult *pmsg = const_cast<::msg::SARMotionInfo::msg_SARMotionResult *>(pdata);
    auto r2t = pmsg->targetid();
    auto path = pmsg->resultpath();
    QString tpath = QString::fromStdString(path);
    QString rpath = tpath.split("OriginalData/").last();

    ::msg::CustomTransInfo::msg_Agent_Trans_Array pmsg_tmp;
    pmsg_tmp.set_agentid(r2t);
    pmsg_tmp.set_messagecode(::msg::CustomTransInfo::E_MESSAGE_CODE_SAR_RESULT_PATH);
    ::msg::CustomTransInfo::msg_Trans_Element element;
    element.set_datatype(::msg::CustomTransInfo::E_DATATYPE_STRING);
    element.set_dataname("sar result");
    path = rpath.toStdString();
    element.set_resultinfo(path);

    *pmsg_tmp.add_elements() = std::move(element);

    gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_sar_motion_custom_cluster, pmsg_tmp);
}

