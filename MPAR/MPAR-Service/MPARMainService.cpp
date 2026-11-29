#include "MPARMainService.h"
#include "MotionService/MotionDataDriverService.h"
#include "GaeaComm.h"
#include "gaeactor_comm_interface.h"
#include "RuntimeObjects/MPARRuntime.h"
#include "RuntimeObjects/RouteFusionSingleton.h"
#include "ParameterSettings/MPARParam.h"
#include "proto/protoc/MPARMotionInfo.pb.h"
#include "proto/protoc/CustomTransInfo.pb.h"
#include "RuntimeObjects/RadarExecutionResultSingleton.h"
#include "RDP/DouglasPeucker.h"

// #include <iosfwd>

#define MAX_INTERP_SERVICE 20
#define ECAL_CHANNEL_MPAR_MOTION_UPDATE_STR_SRC ("mpar_motion_update_src")
#define ECAL_CHANNEL_MPAR_MOTION_UPDATE_STR_RES ("mpar_motion_update_res")

#define ECAL_CHANNEL_MPAR_MOTION_ECHO_STR_SRC ("mpar_motion_echo_src")
#define ECAL_CHANNEL_MPAR_MOTION_ECHO_PPI_STR_SRC ("mpar_motion_echo_ppi_src")
#define ECAL_CHANNEL_MPAR_MOTION_ECHO_TARTGET_STR_SRC ("mpar_motion_echo_target_src")

MPARMainService::MPARMainService(QObject *parent)
    : QObject{parent}
    , m_motion_data_driver_se(new mpar::MotionDataDriverService(nullptr))
{
    {
        m_global_timer = std::make_shared<QTimer>();
        connect(m_global_timer.get(), &QTimer::timeout, this, &MPARMainService::slot_global_timeout);
        m_global_timer->start(100);
    }


    connect(m_motion_data_driver_se,
            &mpar::MotionDataDriverService::sig_motion_data_info,
            this,
            &MPARMainService::slot_service_status_bar_display);
    connect(this->m_motion_data_driver_se,
            &mpar::MotionDataDriverService::sig_motion_data_draw,
            this,
            &MPARMainService::slot_service_motion_data_draw);
}

void MPARMainService::init_service()
{
    // build ecal communication
    {
        // 接收原始信息并处理
        m_subscribe_channel_mpar_motion_update_cluster_service = gaeactorcomm::GaeactorComm::getInstance()
        .allocProtobufSubscribeTopicChannel<::msg::MPARMotionInfo::msg_MPARMotionInfo_Array>(
            SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_MPAR_MOTION_UPDATE_STR_SRC).c_str());

        gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::MPARMotionInfo::msg_MPARMotionInfo_Array>(m_subscribe_channel_mpar_motion_update_cluster_service,
                                                                                                                              std::bind(&MPARMainService::deal_mpar_motion_update_service_callback,
                                                                                                                                        this,
                                                                                                                                        std::placeholders::_1,
                                                                                                                                        std::placeholders::_2));
    }

    {
        // 回馈目标经纬度信息
        m_publish_channel_mpar_motion_update_cluster_service = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel
                                                               <::msg::MPARMotionInfo::msg_MPARMotionInfo_Array>
                                                               (SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_MPAR_MOTION_UPDATE_STR_RES).c_str());
    }
    {
        // 回馈单一目标精度信息
        m_publish_channel_mpar_custom_trans_cluster_service = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel
                                                              <::msg::CustomTransInfo::msg_Agent_Trans_Two_Dimensional_Array>
                                                              (SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_MPAR_MOTION_ECHO_STR_SRC).c_str());
    }
    {
        // 回馈全部目标ppi
        m_publish_channel_mpar_custom_trans_ppi_cluster_service = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel
                                                                  <::msg::CustomTransInfo::msg_Agent_Trans_Array>
                                                                  (SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_MPAR_MOTION_ECHO_PPI_STR_SRC).c_str());
        // 回馈全部目标target
        m_publish_channel_mpar_custom_trans_target_cluster_service = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel
                                                                     <::msg::CustomTransInfo::msg_Agent_Trans_Array>
                                                                     (SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_MPAR_MOTION_ECHO_TARTGET_STR_SRC).c_str());
    }

    m_current_select_route_id = -1;
}

void MPARMainService::start_service()
{

    // m_timer_test->start(100);

}

void MPARMainService::deal_mpar_motion_update_service_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::MPARMotionInfo::msg_MPARMotionInfo_Array *pdata)
{
    ::msg::MPARMotionInfo::msg_MPARMotionInfo_Array *pmsg = const_cast<::msg::MPARMotionInfo::msg_MPARMotionInfo_Array *>(pdata);
    int pnum = pmsg->packagenum();
    if(pnum == 0) return;
    int select_rt = pmsg->selectedrouteid();
    const google::protobuf::RepeatedPtrField<::msg::MPARMotionInfo::msg_MPARMotionInfo>& motion_infos = pmsg->mparmotioninfos();
    for(int r = 0; r < pnum; r++){
        ::msg::MPARMotionInfo::msg_MPARMotionInfo motion_info = motion_infos[r];
        QString motion_sig = QString::fromStdString(motion_info.targetid());
        if(!m_motion_caches.contains(motion_sig)){
            MotionCacheService cache;
            cache.last_target_x = motion_info.targetposx();
            cache.last_target_y = motion_info.targetposy();
            cache.last_target_z = motion_info.targetposz();
            cache.current_target_x = motion_info.targetposx();
            cache.current_target_y = motion_info.targetposy();
            cache.current_target_z = motion_info.targetposz();
            cache.target_rcs = motion_info.targetrcs();
            cache.current_motion_updated = true;
            cache.interp_cursor = 0;
            m_motion_caches[motion_sig] = cache;
        } else {
            m_motion_caches[motion_sig].last_target_x = m_motion_caches[motion_sig].current_target_x;
            m_motion_caches[motion_sig].last_target_y = m_motion_caches[motion_sig].current_target_y;
            m_motion_caches[motion_sig].last_target_z = m_motion_caches[motion_sig].current_target_z;

            m_motion_caches[motion_sig].current_target_x = motion_info.targetposx();
            m_motion_caches[motion_sig].current_target_y = motion_info.targetposy();
            m_motion_caches[motion_sig].current_target_z = motion_info.targetposz();
            m_motion_caches[motion_sig].target_rcs = motion_info.targetrcs();
            m_motion_caches[motion_sig].current_motion_updated = true;
            m_motion_caches[motion_sig].interp_cursor = 0;
        }
    }

    {
        // switch select route id
        auto& ConfirmRouteLst = mpar::RouteFusionSingleton::instance().getConfirmRouteLst();
        auto routes = ConfirmRouteLst.getRouteIDs();
        if(m_current_select_route_id != select_rt){
            m_current_select_route_id = select_rt;
            for(auto id: routes){
                if(id == select_rt){
                    auto route = ConfirmRouteLst.getRouteFusionOrNull(id);
                    if(!route) {
                        continue;
                    }
                    this->m_motion_data_driver_se->mparrt_->mparparam_->SimEnv.SelectTarID = route->TargetID_;
                }
            }
        }

    }
}

bool MPARMainService::get_interp_motion_data(MotionCacheService &cache, double &tx, double &ty, double &tz, double &rcs)
{
    if(cache.interp_cursor < MAX_INTERP_SERVICE){
        double t = static_cast<double>(cache.interp_cursor) / MAX_INTERP_SERVICE;
        tx = cache.last_target_x + t * (cache.current_target_x - cache.last_target_x);
        ty = cache.last_target_y + t * (cache.current_target_y - cache.last_target_y);
        tz = cache.last_target_z + t * (cache.current_target_z - cache.last_target_z);
        rcs = (double)cache.target_rcs;
        cache.interp_cursor++;
        return true;
    } else {
        cache.current_motion_updated = false;
        return false;
    }
}

void MPARMainService::feedback_target(int &frameindex)
{
    ::msg::CustomTransInfo::msg_Agent_Trans_Array mpar_agent_trans_array;
    ::msg::CustomTransInfo::msg_Trans_Element element;
    ::msg::CustomTransInfo::msg_Agent_Trans_Two_Dimensional_Array _msg_Agent_Trans_Two_Dimensional_Array_target;
    {
        ::msg::MPARMotionInfo::msg_MPARMotionInfo_Array mpar_motion_info_array; // 最新的确认点
        ::msg::CustomTransInfo::msg_Trans_TargetIds_array mpar_rids;
        auto& ConfirmRouteLst = mpar::RouteFusionSingleton::instance().getConfirmRouteLst();
        // int pack_num = 0;
        for (auto rid : ConfirmRouteLst.getRouteIDs()) {
            auto rf = ConfirmRouteLst.getRouteFusionOrNull(rid);
            if (!rf) {
                continue;
            }
            mpar_rids.add_msg_targets(rid);
        }
        {
            // 回馈目标ppi以及target信息
            if(mpar_rids.msg_targets_size() == 0) return;
            _msg_Agent_Trans_Two_Dimensional_Array_target.set_packindex(frameindex++);
            // *_msg_Agent_Trans_Two_Dimensional_Array_target.mutable_ppi_values() = std::move(mpar_ppi_array);
            *_msg_Agent_Trans_Two_Dimensional_Array_target.mutable_detect_target_ids() = std::move(mpar_rids);
            mpar_agent_trans_array.set_messagecode(::msg::CustomTransInfo::E_MESSAGE_CODE_DETECTED_TARGETLIST);
            element.set_datatype(::msg::CustomTransInfo::E_DATATYPE_DOUBLE_TWO_DIMENSINAL_ARRAY);
            element.set_dataname("targetlist");
            element.set_datacontent("");
            *element.mutable_arraycontent() = std::move(_msg_Agent_Trans_Two_Dimensional_Array_target);
            *mpar_agent_trans_array.add_elements() = std::move(element);
            gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_mpar_custom_trans_target_cluster_service, mpar_agent_trans_array);
        }
    }
}

void MPARMainService::feedback_ppi(int &frameindex)
{
    ::msg::CustomTransInfo::msg_Agent_Trans_Array mpar_agent_trans_array;
    ::msg::CustomTransInfo::msg_Trans_Element element;
    ::msg::CustomTransInfo::msg_Agent_Trans_Two_Dimensional_Array _msg_Agent_Trans_Two_Dimensional_Array_target;
    {
        auto mparparam = this->m_motion_data_driver_se->mparrt_->mparparam_;

        ::msg::MPARMotionInfo::msg_MPARMotionInfo_Array mpar_motion_info_array; // 最新的确认点
        ::msg::CustomTransInfo::msg_Trans_ppi_array mpar_ppi_array;
        auto& ConfirmRouteLst = mpar::RouteFusionSingleton::instance().getConfirmRouteLst();
        int pack_num = 0;
        for (auto rid : ConfirmRouteLst.getRouteIDs()) {
            auto rf = ConfirmRouteLst.getRouteFusionOrNull(rid);
            if (!rf) {
                continue;
            }

            auto& points = rf->OriginalPointList_->getOriginalPoints();
            ::msg::CustomTransInfo::msg_Trans_Target target;
            std::vector<RDP::Point2d> vertices(points.size());
            int i = 0;
            for (auto& point : points)
            {
                // 填充全部ppi信息
                auto Theta = arma::datum::pi / 2.0 - (point->RadarAz - mparparam->AzCoverCenter);
                auto PtX = point->r * std::cos(Theta);
                auto PtY = point->r * std::sin(Theta);
                vertices[i++] = (RDP::Point2d(PtX, PtY));
            }
            if(vertices.size() > 30){
                float epsilon = (double)vertices.size() / 3;
                std::vector<RDP::Point2d> result = RDP::DouglasPeucker::Simplify(vertices, epsilon);
                for(auto& ver: result){
                    target.add_x_values(ver.x_);
                    target.add_y_values(ver.y_);
                }
            }
            *mpar_ppi_array.add_msg_targets() = std::move(target);


            if (!points.isEmpty()) {
                // 填充最新的站心确认信息
                auto& point = points.last();
                arma::vec3 real_pos = point->RealPolar;
                ::msg::MPARMotionInfo::msg_MPARMotionInfo* mpar_motion_info = mpar_motion_info_array.add_mparmotioninfos();
                QString combin_id = "not used";
                mpar_motion_info->set_targetid(combin_id.toStdString());
                mpar_motion_info->set_targetposx(real_pos(2));
                mpar_motion_info->set_targetposy(real_pos(0));
                mpar_motion_info->set_targetposz(real_pos(1));
                mpar_motion_info->set_targetvelx(0);
                mpar_motion_info->set_targetvely(0);
                mpar_motion_info->set_targetvelz(0);
                mpar_motion_info->set_targetrcs(1);
                pack_num ++;
            }

            // dump_confirm_routelist(points, std::to_string(rid));
        }
        {
            // 回馈目标ppi以及target信息
            if(mpar_ppi_array.msg_targets_size() == 0) return;
            _msg_Agent_Trans_Two_Dimensional_Array_target.set_packindex(frameindex++);
            *_msg_Agent_Trans_Two_Dimensional_Array_target.mutable_ppi_values() = std::move(mpar_ppi_array);
            // *_msg_Agent_Trans_Two_Dimensional_Array_target.mutable_detect_target_ids() = std::move(mpar_rids);
            mpar_agent_trans_array.set_messagecode(::msg::CustomTransInfo::E_MESSAGE_CODE_PPI);
            element.set_datatype(::msg::CustomTransInfo::E_DATATYPE_DOUBLE_TWO_DIMENSINAL_ARRAY);
            element.set_dataname("ppi");
            element.set_datacontent("");
            *element.mutable_arraycontent() = std::move(_msg_Agent_Trans_Two_Dimensional_Array_target);
            *mpar_agent_trans_array.add_elements() = std::move(element);
            gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_mpar_custom_trans_ppi_cluster_service, mpar_agent_trans_array);
        }

        if(pack_num == 0) return;
        mpar_motion_info_array.set_packagenum(pack_num);
        gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_mpar_motion_update_cluster_service, mpar_motion_info_array);
        // gaeacomm::GaeaComm::getInstance().conn_channel().publish_proto_data_array(E_TRANS_MSG_TYPE_MPARMOTION_PUBLISH, mpar_motion_info_array);
        // std::cout << "[DEBUG] Confirm Point Num: " << pack_num << " ***************************************************\n";
    }
}

void MPARMainService::feedback_target_fusion(int &frameindex)
{
    {
        // 反馈雷达精度信息以及时域频域等信息,一般只会有一个，暂时不管吧
        // ::msg::CustomTransInfo::msg_Agent_Trans_Array pData_tmp;

        ::msg::CustomTransInfo::msg_Agent_Trans_Two_Dimensional_Array _msg_Agent_Trans_Two_Dimensional_Array;
        _msg_Agent_Trans_Two_Dimensional_Array.set_agentid("1223");
        _msg_Agent_Trans_Two_Dimensional_Array.set_sensingmod_sig("1223");
        _msg_Agent_Trans_Two_Dimensional_Array.set_packindex(frameindex++);
        auto sigSize = mpar::RadarExecutionResultSingleton::instance().queueSize();
        if (sigSize == 0) {
            return;
        }
        for (auto iSig = 0; iSig < sigSize; ++iSig) {
            arma::mat Sig;
            auto ok = mpar::RadarExecutionResultSingleton::instance().tryDequeueSigEnvelope(Sig);
            if (!ok || Sig.n_elem == 0 || iSig != sigSize - 1) {
                continue;
            }
            arma::vec tres = Sig.row(0).t();
            arma::vec rres = 0.5 * arma::datum::c_0 * tres / 1.0e3;
            // todo 提取时域以及频域精度信息
            ::msg::CustomTransInfo::msg_Trans_Two_Dimensional_Array _msg_Trans_Two_Dimensional_Array_part1;
            _msg_Trans_Two_Dimensional_Array_part1.add_msg_trans_one_dimensional_array_values_desc("ExecutionResult1");
            _msg_Trans_Two_Dimensional_Array_part1.add_msg_trans_one_dimensional_array_values_desc("ExecutionResult2");
            _msg_Trans_Two_Dimensional_Array_part1.add_msg_trans_one_dimensional_array_values_desc("ExecutionResult3");
            _msg_Trans_Two_Dimensional_Array_part1.add_msg_trans_one_dimensional_array_values_desc("ExecutionResult4");
            for (int i = 0; i < Sig.n_cols; ++i) {
                ////////////////////////////////////////////////////////////////////////////////////////////////////////
                ::msg::CustomTransInfo::msg_Trans_One_Dimensional_Array _msg_Trans_One_Dimensional_Array;
                _msg_Trans_One_Dimensional_Array.set_key(rres(i));
                _msg_Trans_One_Dimensional_Array.add_values(Sig(1, i));
                _msg_Trans_One_Dimensional_Array.add_values(Sig(2, i));
                _msg_Trans_One_Dimensional_Array.add_values(Sig(3, i));
                _msg_Trans_One_Dimensional_Array.add_values(Sig(5, i));
                *_msg_Trans_Two_Dimensional_Array_part1.add_values() = std::move(_msg_Trans_One_Dimensional_Array);
                ////////////////////////////////////////////////////////////////////////////////////////////////////////
            }
            if(_msg_Trans_Two_Dimensional_Array_part1.values_size() != 0)
            {
                *_msg_Agent_Trans_Two_Dimensional_Array.mutable_two_dimensional_array()->add_two_dimensional_array() = std::move(_msg_Trans_Two_Dimensional_Array_part1);
            }
        }

        auto& routes = mpar::RouteFusionSingleton::instance();
        auto qsz = routes.queueSize();
        if(qsz != 0){
            ::msg::CustomTransInfo::msg_Trans_Two_Dimensional_Array _msg_Trans_Two_Dimensional_Array_part2;
            _msg_Trans_Two_Dimensional_Array_part2.add_msg_trans_one_dimensional_array_values_desc("RouteFusion1");
            _msg_Trans_Two_Dimensional_Array_part2.add_msg_trans_one_dimensional_array_values_desc("RouteFusion2");
            _msg_Trans_Two_Dimensional_Array_part2.add_msg_trans_one_dimensional_array_values_desc("RouteFusion3");
            _msg_Trans_Two_Dimensional_Array_part2.add_msg_trans_one_dimensional_array_values_desc("RouteFusion4");
            _msg_Trans_Two_Dimensional_Array_part2.add_msg_trans_one_dimensional_array_values_desc("RouteFusion5");
            _msg_Trans_Two_Dimensional_Array_part2.add_msg_trans_one_dimensional_array_values_desc("RouteFusion6");
            //    std::cout << "routes queue size: " << qsz << std::endl;
            for (auto i = 0; i < qsz; ++i) {
                mpar::Radar1st2ndImageParameters params;
                auto ok = routes.tryDequeueRadarEvent(params);
                if (ok) {
                    auto time = std::get<mpar::RADAR12IMG_TIME>(params);

                    // todo 提取时域以及频域精度信息
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                    ::msg::CustomTransInfo::msg_Trans_One_Dimensional_Array _msg_Trans_One_Dimensional_Array;
                    _msg_Trans_One_Dimensional_Array.set_key(time);

                    _msg_Trans_One_Dimensional_Array.add_values(std::get<mpar::RADAR12IMG_RERR>(params));
                    _msg_Trans_One_Dimensional_Array.add_values(std::get<mpar::RADAR12IMG_AERR>(params));
                    _msg_Trans_One_Dimensional_Array.add_values(std::get<mpar::RADAR12IMG_EERR>(params));
                    _msg_Trans_One_Dimensional_Array.add_values(std::get<mpar::RADAR12IMG_ESTCVPS>(params));
                    _msg_Trans_One_Dimensional_Array.add_values(std::get<mpar::RADAR12IMG_ESTCVVL>(params));
                    _msg_Trans_One_Dimensional_Array.add_values(std::get<mpar::RADAR12IMG_USAGE>(params));
                    *_msg_Trans_Two_Dimensional_Array_part2.add_values() = std::move(_msg_Trans_One_Dimensional_Array);
                    ////////////////////////////////////////////////////////////////////////////////////////////////////////
                }
            }
            if(_msg_Trans_Two_Dimensional_Array_part2.values_size() != 0)
            {
                *_msg_Agent_Trans_Two_Dimensional_Array.mutable_two_dimensional_array()->add_two_dimensional_array() = std::move(_msg_Trans_Two_Dimensional_Array_part2);
            }
        }
        gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_mpar_custom_trans_cluster_service, _msg_Agent_Trans_Two_Dimensional_Array);
    }
}

void MPARMainService::slot_service_status_bar_display(QString msg)
{
    Q_UNUSED(msg)
}

void MPARMainService::slot_service_motion_data_draw()
{
    // auto dump_confirm_routelist = [](QList<mpar::OriginalPoint*> points, std::string name){
    //     std::ofstream ofs("route_" + name + ".txt");
    //     for(auto point: points){
    //         ofs << point->RealPolar.at(0) << " " << point->RealPolar.at(1) << " " <<  point->RealPolar.at(2) << "\n";
    //     }
    //     // ofs << points;
    //     ofs.close();
    // };

    static int32_t frameindex = 0;
    feedback_ppi(frameindex);
    feedback_target(frameindex);
    feedback_target_fusion(frameindex);
}

void MPARMainService::slot_global_timeout()
{
    // 定时触发雷达扫描，从缓存数据中提取插值结果
    int vaild_num = 0;
    QVector<double> vaild_x, vaild_y, vaild_z, vaild_rcs;
    for(auto key : m_motion_caches.keys()){
        double x,y,z,rcs;
        if(get_interp_motion_data(m_motion_caches[key], x, y, z, rcs)){
            vaild_num++;
            vaild_x.append(x);
            vaild_y.append(y);
            vaild_z.append(z);
            vaild_rcs.append(rcs);
        }
    }
    if(vaild_num == 0) return;
    arma::mat mid_target_pos(vaild_num, 3), mid_target_vel(vaild_num, 3);
    arma::vec target_rcs(vaild_num);
    for(int r = 0; r < vaild_num; r++){
        {
            mid_target_pos(r, 2) = vaild_x[r];
            mid_target_pos(r, 0) = vaild_y[r];
            mid_target_pos(r, 1) = vaild_z[r];
        }
        {
            mid_target_vel(r, 0) = 0;
            mid_target_vel(r, 1) = 0;
            mid_target_vel(r, 2) = 0;
        }
        {
            target_rcs(r) = vaild_rcs[r];
        }
    }
    m_motion_data_driver_se->step_motion(mid_target_pos, mid_target_vel, target_rcs);
}
