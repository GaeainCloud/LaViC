#include "sensorcluster_mpar_v1.h"
#include "GaeaComm.h"
#include "InstFieldMediaGlobals.h"
#include "gaeactor_comm_interface.h"
#include "CoordConverter/GeoToRadarCoordConverter.h"
#include "CoordConverter/RadarToGeoCoordConverter.h"
#include "GeoHash/GeoHashModule.h"
#include "proto/protoc/MPARMotionInfo.pb.h"
#include "proto/protoc/CustomTransInfo.pb.h"

#define ECAL_CHANNEL_MPAR_MOTION_UPDATE_STR_SRC ("mpar_motion_update_src")
#define ECAL_CHANNEL_MPAR_MOTION_UPDATE_STR_RES ("mpar_motion_update_res")
#define ECAL_CHANNEL_MPAR_MOTION_ECHO_STR_SRC ("mpar_motion_echo_src")

#define ECAL_CHANNEL_MPAR_MOTION_ECHO_PPI_STR_SRC ("mpar_motion_echo_ppi_src")
#define ECAL_CHANNEL_MPAR_MOTION_ECHO_TARTGET_STR_SRC ("mpar_motion_echo_target_src")

sensorcluster_mpar_v1::sensorcluster_mpar_v1(QObject *parent)
    : snscr::SensorClusterBase(parent)
{
}

sensorcluster_mpar_v1::~sensorcluster_mpar_v1()
{
}

snscr::SensorClusterBase *sensorcluster_mpar_v1::create_plugin(QObject *parent)
{
    sensorcluster_mpar_v1* t(new sensorcluster_mpar_v1(parent));
    return t;
}

void sensorcluster_mpar_v1::initialize(const quint64 &agnt_bid, const quint64 &sensor_modsig_id, const quint64 &m_sensorCoreId, snscr::SensorFusionUnitBase *_pSensorFusionUnitBase, const QJsonObject &sensorCorePluginSettings)
{
    snscr::SensorClusterBase::initialize(agnt_bid, sensor_modsig_id,m_sensorCoreId,_pSensorFusionUnitBase, sensorCorePluginSettings);

    // initialize mpar process to update mpar data
    m_subscribe_channel_mpar_motion_update_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::MPARMotionInfo::msg_MPARMotionInfo_Array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_MPAR_MOTION_UPDATE_STR_RES).c_str());

    gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::MPARMotionInfo::msg_MPARMotionInfo_Array>(m_subscribe_channel_mpar_motion_update_cluster,
                                                                                                                          std::bind(&sensorcluster_mpar_v1::deal_mpar_motion_update_callback,
                                                                                                                                    this,
                                                                                                                                    std::placeholders::_1,
                                                                                                                                    std::placeholders::_2));

    m_publish_channel_mpar_motion_update_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel<::msg::MPARMotionInfo::msg_MPARMotionInfo_Array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_MPAR_MOTION_UPDATE_STR_SRC).c_str());

    // 精度和频域信息接收
    m_subscribe_channel_mpar_motion_custom_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::CustomTransInfo::msg_Agent_Trans_Two_Dimensional_Array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_MPAR_MOTION_ECHO_STR_SRC).c_str());

    gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::CustomTransInfo::msg_Agent_Trans_Two_Dimensional_Array>(m_subscribe_channel_mpar_motion_custom_cluster,
                                                                                                                                        std::bind(&sensorcluster_mpar_v1::deal_mpar_motion_custom_callback,
                                                                                                                                                  this,
                                                                                                                                                  std::placeholders::_1,
                                                                                                                                                  std::placeholders::_2));
    // 目标信息接收
    m_subscribe_channel_mpar_motion_target_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::CustomTransInfo::msg_Agent_Trans_Array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_MPAR_MOTION_ECHO_TARTGET_STR_SRC).c_str());

    gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::CustomTransInfo::msg_Agent_Trans_Array>(m_subscribe_channel_mpar_motion_target_cluster,
                                                                                                                        std::bind(&sensorcluster_mpar_v1::deal_mpar_motion_custom_target_callback,
                                                                                                                                  this,
                                                                                                                                  std::placeholders::_1,
                                                                                                                                  std::placeholders::_2));
    // 目标ppi信息接收
    m_subscribe_channel_mpar_motion_ppi_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::CustomTransInfo::msg_Agent_Trans_Array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_MPAR_MOTION_ECHO_PPI_STR_SRC).c_str());

    gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::CustomTransInfo::msg_Agent_Trans_Array>(m_subscribe_channel_mpar_motion_ppi_cluster,
                                                                                                                        std::bind(&sensorcluster_mpar_v1::deal_mpar_motion_custom_ppi_callback,
                                                                                                                                  this,
                                                                                                                                  std::placeholders::_1,
                                                                                                                                  std::placeholders::_2));

    // 发送频域等信息
    m_publish_channel_mpar_motion_custom_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel<::msg::CustomTransInfo::msg_Agent_Trans_Array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_PUBLISH_CUSTOM_INFO_STR).c_str());

    // ToDo 同步启动mpar，并传入modsig，保证插件和进程匹配
#if 0
#if (defined(_WIN32)||defined(_WIN64)) /* WINDOWS */
    aos::AosKernelCommon::start_process_detached("MPAR-Service.exe", QString::number(this->sensor_modsig_id()));
#else /* UNIX */
    aos::AosKernelCommon::start_process_detached("MPAR-Service", QString::number(this->sensor_modsig_id()));
#endif
#endif
}

void sensorcluster_mpar_v1::inputCmd(const QString &cmdinfotype, const QJsonObject &cmdPluginSettings)
{
//    TO DO
//    {
//        "agentId":"xxxxxx",
//        "sensingmediamodsig":"xxxxxx",
//        "selecttargetid":1
//    }
    // std::cout<<" recv custom cmd "<<cmdinfotype.toStdString()<<" "<< aos::AosKernelCommon::json_object_to_string(cmdPluginSettings).toStdString()<<"\n";

    auto selecttargetid = cmdPluginSettings["selecttargetid"].toInt(-1);
    if(selecttargetid != -1 && !targetid_list.isEmpty()){
        QMutexLocker locker(&target_list_mutex);
        for(int i = 0, si = targetid_list.size(); i < si; i++){
            if(targetid_list[i] == selecttargetid){
                matched_idx = i;
            }
        }
    }
}

void sensorcluster_mpar_v1::sense_target_route()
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
    int package_num = 0;
    if(echosense_conn_list_valid.indices().isEmpty()) return;

    // qDebug() << "[DEBUG]: echo num: " << echosense_conn_list_valid.indices().size() << " ****************************************";
    ::msg::MPARMotionInfo::msg_MPARMotionInfo_Array mpar_motion_info_array;
    package_num = 0;
    for (auto idx : echosense_conn_list_valid.indices())
    {
        // 插值，并将目标信息传输到mpar中
        auto echosensesc = echosense_conn_list_valid.get_sensing_connection(idx);
        if(!echosensesc) continue;
        quint64 radarid     = echosensesc->agnt_bid_;
        quint64 targetid    = echosensesc->agnt_aid_;

        {
            // 获取探测波，通过探测波来决定目标位置
            std::list<quint8> usages;
            usages.push_back(ifldmd::WAVE_PTY_USAGE_DETECTION);
            usages.push_back(ifldmd::WAVE_PTY_USAGE__INFRARED);
            gaeacomm::GaeaComm::getInstance().conn_channel().getSensingConnectionHash(targetid, modsig, usages, detection_conn_list_valid,detection_conn_list_invalid);
            for (auto idx : detection_conn_list_valid.indices())
            {
                auto detcsc = detection_conn_list_valid.get_sensing_connection(idx);
                if(!detcsc) continue;
                double radar_lon    = detcsc->alon_;
                double radar_lat    = detcsc->alat_;
                double radar_alt    = detcsc->ahgt_;
                double radar_azh    = detcsc->direction_azimuth_;
                double radar_pth    = detcsc->direction_pitch_;

                double target_lon   = detcsc->blon_;
                double target_lat   = detcsc->blat_;
                double target_alt   = detcsc->bhgt_;
                vec radar_coor = geo_to_radar_output(radar_lat, radar_lon, radar_alt,
                                                     target_lat, target_lon, target_alt, 0, 0, 0, vec{0,0,0}
                                                     ,0, radar_pth, radar_azh);
                ::msg::MPARMotionInfo::msg_MPARMotionInfo* mpar_motion_info = mpar_motion_info_array.add_mparmotioninfos();
                QString combin_id = QString("%1-%2").arg(QString::number(radarid)).arg(QString::number(targetid));
                mpar_motion_info->set_targetid(combin_id.toStdString());
                mpar_motion_info->set_targetposx(radar_coor(1));
                mpar_motion_info->set_targetposy(radar_coor(2));
                mpar_motion_info->set_targetposz(radar_coor(0));
                mpar_motion_info->set_targetvelx(0);
                mpar_motion_info->set_targetvely(0);
                mpar_motion_info->set_targetvelz(0);
                mpar_motion_info->set_targetrcs(1);

                m_current_radar.alt = radar_alt;
                m_current_radar.lat = radar_lat;
                m_current_radar.lon = radar_lon;
                m_current_radar.roll = 0;
                m_current_radar.pitch = radar_pth;
                m_current_radar.azh = radar_azh;
                m_current_radar.target_id = radarid;
                m_current_radar.sim_time = detcsc->asim_timestamp_;

                package_num++;

                m_agentid_to_geohash[combin_id] = QString::fromStdString(GeoHashModule::geohash_encode(target_lat, target_lon, 8));
                // m_tmp_agent_cache[combin_id] = QVector<double>{radar_coor(0), radar_coor(1), radar_coor(2)};

                // {
                //     auto lla = radar_to_geo_output(radar_coor,
                //                                    m_current_radar.roll, m_current_radar.pitch, m_current_radar.azh,
                //                                    m_current_radar.lat, m_current_radar.lon, m_current_radar.alt);
                //     int i = 0;
                // }
            }
        }
    }
    mpar_motion_info_array.set_packagenum(package_num);
    if(targetid_list.size() > matched_idx){
        QMutexLocker locker(&target_list_mutex);
        mpar_motion_info_array.set_selectedrouteid(targetid_list[matched_idx]);
    } else {
        mpar_motion_info_array.set_selectedrouteid(0);
    }
    if(package_num == 0) return;
    gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_mpar_motion_update_cluster, mpar_motion_info_array);
    // gaeacomm::GaeaComm::getInstance().conn_channel().publish_proto_data_array(E_TRANS_MSG_TYPE_MPARMOTION_PUBLISH, mpar_motion_info_array);
}

QList<quint64> sensorcluster_mpar_v1::route_ids_ordered()
{
    return QList<quint64>();
}

const QList<arma::vec4>& sensorcluster_mpar_v1::get_route(quint64 route_id)
{
    return rt_route_;
}

void sensorcluster_mpar_v1::deal_mpar_motion_update_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::MPARMotionInfo::msg_MPARMotionInfo_Array *pdata)
{
    ::msg::MPARMotionInfo::msg_MPARMotionInfo_Array *pmsg = const_cast<::msg::MPARMotionInfo::msg_MPARMotionInfo_Array *>(pdata);
    int pnum = pmsg->packagenum();
    if(pnum == 0) return;
    const google::protobuf::RepeatedPtrField<::msg::MPARMotionInfo::msg_MPARMotionInfo>& motion_infos = pmsg->mparmotioninfos();
    for(int r = 0; r < pnum; r++){
        ::msg::MPARMotionInfo::msg_MPARMotionInfo motion_info = motion_infos[r];
        double confirm_target_y = motion_info.targetposx();
        double confirm_target_z = motion_info.targetposy();
        double confirm_target_x = motion_info.targetposz();
        vec radar_coor = vec{confirm_target_x, confirm_target_y, confirm_target_z};

        vec target_coor = radar_to_geo_output(radar_coor,
                                              0, m_current_radar.pitch, m_current_radar.azh,
                                              m_current_radar.lat, m_current_radar.lon, m_current_radar.alt);
        QString matchid;
        double cur_lat = round(target_coor(0)*1e7)/1e7;
        double cur_lon = round(target_coor(1)*1e7)/1e7;
        bool matched = GeoHashModule::query_max_match_locations(m_agentid_to_geohash, cur_lat, cur_lon, 10, matchid);
        if(matched){
            QString target_agentid = matchid.split('-').last();
            QString radar_agentid = matchid.split('-').first();
            const auto& modsig = this->sensor_modsig_id();

            QString target_fusion_id;
            if(m_pSensorFusionUnitBase)
            {
                target_fusion_id = m_pSensorFusionUnitBase->register_target(sensorCoreId(),
                                                                            target_agentid.toULongLong(),
                                                                            modsig,
                                                                            target_agentid.toULongLong(),
                                                                            target_coor(1),
                                                                            target_coor(0),
                                                                            target_coor(2),
                                                                            0);
            }

            gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetInfoList(target_fusion_id,
                                                                                          sensorCoreId(),
                                                                                          target_agentid.toULongLong(),
                                                                                          modsig,
                                                                                          target_agentid.toULongLong(),
                                                                                          radar_agentid.toULongLong(),
                                                                                          target_coor(1),
                                                                                          target_coor(0),
                                                                                          target_coor(2),
                                                                                          0,
                                                                                          0,
                                                                                          m_current_radar.lon,
                                                                                          m_current_radar.lat,
                                                                                          m_current_radar.alt,
                                                                                          0,
                                                                                          m_current_radar.sim_time,
                                                                                          2000, // target residence lifespan
                                                                                          QDateTime::currentMSecsSinceEpoch(),
                                                                                          true);
        }
    }


}

void sensorcluster_mpar_v1::deal_mpar_motion_custom_callback(const COMM_CHANNEL_INFO &channelinfo, const::msg::CustomTransInfo::msg_Agent_Trans_Two_Dimensional_Array *pdata)
{
    ::msg::CustomTransInfo::msg_Agent_Trans_Two_Dimensional_Array *pmsg = const_cast<::msg::CustomTransInfo::msg_Agent_Trans_Two_Dimensional_Array *>(pdata);
    // 反馈数据
    ::msg::CustomTransInfo::msg_Agent_Trans_Array pData_tmp;
    pData_tmp.set_messagecode(::msg::CustomTransInfo::E_MESSAGE_CODE_TARGET_INFO);

    {
        // 过滤数据
        bool build = false;
        QJsonObject settings = this->sensorCorePluginSettings();
        if(settings.contains("pluginDefaultSettings") && settings.value("pluginDefaultSettings").isObject())
        {
            auto pluginDefaultSettings = settings.value("pluginDefaultSettings").toObject();
            if(pluginDefaultSettings.contains("paramsfilter"))
            {
                QStringList filter = aos::AosKernelCommon::json_array_to_stringlist(pluginDefaultSettings.value("paramsfilter").toArray());
                // QStringList filter = {"ExecutionResult1", "RouteFusion1", "RouteFusion2", "RouteFusion3"};
                ::msg::CustomTransInfo::msg_Agent_Trans_Two_Dimensional_Array custom_data;
                custom_data.set_agentid(std::to_string(this->agnt_bid()));
                custom_data.set_sensingmod_sig(std::to_string(this->sensor_modsig_id()));
                QMutexLocker locker(&target_list_mutex);
                if(matched_idx != -1 && targetid_list.size() > matched_idx){
                    custom_data.set_transtargetid(targetid_list[matched_idx]);
                }
                int size = pmsg->two_dimensional_array().two_dimensional_array_size();
                for(int i = 0; i < size; i++){
                    auto two_dimensional_array_part = pmsg->two_dimensional_array().two_dimensional_array().at(i);
                    auto desc_size = two_dimensional_array_part.msg_trans_one_dimensional_array_values_desc_size();
                    QList<int> founded_idx;
                    // 查找需要的索引
                    ::msg::CustomTransInfo::msg_Trans_Two_Dimensional_Array custom_part;
                    bool is_exection_result = false;
                    for(int j = 0; j < desc_size; j++){
                        auto desc = two_dimensional_array_part.msg_trans_one_dimensional_array_values_desc().at(j);
                        if(filter.contains(QString::fromStdString(desc))){
                            founded_idx.append(j);
                            custom_part.add_msg_trans_one_dimensional_array_values_desc(desc);
                            if(QString::fromStdString(desc).contains("ExecutionResult")){
                                is_exection_result = true;
                            }
                        }
                    }
                    // 把值填入到新的回馈数据中
                    ::msg::CustomTransInfo::msg_Trans_One_Dimensional_Array custom_value;
                    // 反馈当前需要的target信息
                    // ExecutionResult需要全部反馈，而RouteFusion需要根据targetidx来二次过滤
                    if(is_exection_result && matched_idx != -1){
                        for(int o = 0, so = two_dimensional_array_part.values_size(); o < so; o++){
                            auto value = two_dimensional_array_part.values(o);
                            auto key = value.key();
                            custom_value.set_key(key);
                            for(int m = 0, nm = founded_idx.size(); m < nm; m++){

                                custom_value.add_values(value.values(founded_idx[m]));
                            }
                            if(custom_value.values_size() != 0){
                                *custom_part.add_values() = std::move(custom_value);
                            }
                        }
                    } else {
                        if(matched_idx == -1){
                            // 全部反馈
                            // for(int o = 0, so = two_dimensional_array_part.values_size(); o < so; o++){
                            //     auto value = two_dimensional_array_part.values(o);
                            //     auto key = value.key();
                            //     custom_value.set_key(key);
                            //     for(int m = 0, nm = founded_idx.size(); m < nm; m++){

                            //         custom_value.add_values(value.values(founded_idx[m]));
                            //     }
                            //     if(custom_value.values_size() != 0){
                            //         *custom_part.add_values() = std::move(custom_value);
                            //     }
                            // }
                        } else if(two_dimensional_array_part.values_size() > matched_idx){
                            auto value = two_dimensional_array_part.values(matched_idx);
                            auto key = value.key();
                            custom_value.set_key(key);
                            for(int m = 0, nm = founded_idx.size(); m < nm; m++){

                                custom_value.add_values(value.values(founded_idx[m]));
                            }
                            if(custom_value.values_size() != 0){
                                *custom_part.add_values() = std::move(custom_value);
                            }
                        }
                    }

                    // 将填充好的值给到data中
                    if(custom_part.values_size() != 0){
                        *custom_data.mutable_two_dimensional_array()->add_two_dimensional_array() = std::move(custom_part);
                        custom_data.set_packindex(pmsg->packindex());
                        build = true;
                    }
                }
                if(build){
                    ::msg::CustomTransInfo::msg_Trans_Element element;
                    element.set_datatype(::msg::CustomTransInfo::E_DATATYPE_DOUBLE_TWO_DIMENSINAL_ARRAY);
                    element.set_dataname("");
                    element.set_datacontent("");
                    *element.mutable_arraycontent() = std::move(custom_data);

                    *pData_tmp.add_elements() = std::move(element);
                    pData_tmp.set_agentid(std::to_string(this->agnt_bid()));
                }
            }
        }
        if(build){
            gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_mpar_motion_custom_cluster, pData_tmp);
        }
    }
}

void sensorcluster_mpar_v1::deal_mpar_motion_custom_target_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::CustomTransInfo::msg_Agent_Trans_Array *pdata)
{
    ::msg::CustomTransInfo::msg_Agent_Trans_Array *pmsg = const_cast<::msg::CustomTransInfo::msg_Agent_Trans_Array *>(pdata);
    pmsg->set_agentid(std::to_string(this->agnt_bid()));
    // pmsg->set
    if(pmsg->elements_size() == 0) return;
    auto element = pmsg->elements(0);

    if(element.arraycontent().has_detect_target_ids()){
        QMutexLocker locker(&target_list_mutex);
        targetid_list.clear();
        auto targetids = element.arraycontent().detect_target_ids().msg_targets();
        for(auto targetid: targetids){
            targetid_list.append(targetid);
        }
    }
    ::msg::CustomTransInfo::msg_Agent_Trans_Array pmsg_tmp = *pmsg;
    QMutexLocker locker(&target_list_mutex);
    for(int j = 0; j < pmsg_tmp.elements_size();j++)
    {
        auto element_tmp = pmsg_tmp.mutable_elements(j);
        element_tmp->mutable_arraycontent()->set_agentid(std::to_string(this->agnt_bid()));
        element_tmp->mutable_arraycontent()->set_sensingmod_sig(std::to_string(this->sensor_modsig_id()));
        if(matched_idx != -1 && targetid_list.size() > matched_idx){
            int32_t selected_target = targetid_list[matched_idx];
            element_tmp->mutable_arraycontent()->set_transtargetid(selected_target);
        }
    }

    gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_mpar_motion_custom_cluster, pmsg_tmp);
}

void sensorcluster_mpar_v1::deal_mpar_motion_custom_ppi_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::CustomTransInfo::msg_Agent_Trans_Array *pdata)
{
    ::msg::CustomTransInfo::msg_Agent_Trans_Array *pmsg = const_cast<::msg::CustomTransInfo::msg_Agent_Trans_Array *>(pdata);
    pmsg->set_agentid(std::to_string(this->agnt_bid()));
    ::msg::CustomTransInfo::msg_Agent_Trans_Array pmsg_tmp = *pmsg;
    QMutexLocker locker(&target_list_mutex);
    for(int j = 0; j < pmsg_tmp.elements_size();j++)
    {
        auto element_tmp = pmsg_tmp.mutable_elements(j);
        element_tmp->mutable_arraycontent()->set_agentid(std::to_string(this->agnt_bid()));
        element_tmp->mutable_arraycontent()->set_sensingmod_sig(std::to_string(this->sensor_modsig_id()));
        if(matched_idx != -1 && targetid_list.size() > matched_idx){
            int32_t selected_target = targetid_list[matched_idx];
            element_tmp->mutable_arraycontent()->set_transtargetid(selected_target);
        }
    }
    gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_mpar_motion_custom_cluster, pmsg_tmp);
}

