#include "SARRuntimeService.h"
#include "SARCore.h"

//#include "GaeaComm.h"
#include "settingsconfig.h"
#include "gaeactor_comm_interface.h"

#include "Context/ProjectorRuntime.h"

#include "proto/protoc/SARMotionInfo.pb.h"
// #include "proto/protoc/CustomTransInfo.pb.h"

#include "ConnectionChannels.h"

#include "SAR2Image.h"

#include <QImage>
#include <armadillo>
#include <QCoreApplication>
#include "loghelper.h"

#define ECAL_CHANNEL_SAR_MOTION_UPDATE_STR_SRC ("sar_motion_update_src")
#define ECAL_CHANNEL_SAR_MOTION_UPDATE_STR_RES ("sar_motion_update_res")

SARRuntimeService::SARRuntimeService(QObject *parent)
    : QObject{parent}
{}

void SARRuntimeService::init_service()
{
    m_triggered = false;
    {
        // 接收原始信息并处理
        m_subscribe_channel_sar_motion_update_cluster_service = gaeactorcomm::GaeactorComm::getInstance()
                                                                    .allocProtobufSubscribeTopicChannel<::msg::SARMotionInfo::msg_SARMotionInfo>(
                                                                        SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_SAR_MOTION_UPDATE_STR_SRC).c_str());

        gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::SARMotionInfo::msg_SARMotionInfo>(m_subscribe_channel_sar_motion_update_cluster_service,
                                                                                                                      std::bind(&SARRuntimeService::deal_sar_motion_update_service_callback,
                                                                                                                                this,
                                                                                                                                std::placeholders::_1,
                                                                                                                                std::placeholders::_2));

        m_publish_channel_sar_motion_update_cluster_service = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel
                                                              <::msg::SARMotionInfo::msg_SARMotionResult>
                                                              (SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_SAR_MOTION_UPDATE_STR_RES).c_str());


        m_subscribe_channel_custom_cmd_info = gaeactorcomm::GaeactorComm::getInstance()
                                                  .allocSubscribeTopicChannel(
                                                      SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_PUBLISH_CUSTOM_CMD_INFO_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

        m_subscribe_process_status = gaeactorcomm::GaeactorComm::getInstance()
                                         .allocSubscribeTopicChannel(
                                             SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

        gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_channel_custom_cmd_info,
                                                                           std::bind(&SARRuntimeService::deal_receive_data_callback,
                                                                                     this,
                                                                                     std::placeholders::_1,std::placeholders::_2));

        gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_process_status,
                                                                           std::bind(&SARRuntimeService::deal_receive_data_callback,
                                                                                     this,
                                                                                     std::placeholders::_1,std::placeholders::_2));

    }

    {
        // load mesh
        // m_ctx = std::make_shared<ContextDataRuntime>();

        auto dir = QString(R"(./)");
        QString filepath = QString("%1/%2").arg(dir).arg("ArleighBurkeClassDestroyer.stl");
        std::string stlfile = filepath.toStdString();
        stl_reader::StlMesh <double, unsigned int> mesh(stlfile);
        ProjectorRuntime::initialize(mesh, m_ctx);
    }

    {
        s2i = std::make_shared<SAR2Image>();
        s2i->init_turbo_lut();
    }

    {
        // connect sig
        // m_worker = new SARRuntimeServiceWorker();
        m_worker.moveToThread(&m_work_thread);
        qRegisterMetaType<std::vector<arma::vec3>>("std::vector<arma::vec3>");
        connect(&m_work_thread, &QThread::started, &m_worker, &SARRuntimeServiceWorker::slot_thread_start);
        connect(this, &SARRuntimeService::sig_service_data_update, &m_worker, &SARRuntimeServiceWorker::slot_update_sar_service);
        connect(&m_worker, &SARRuntimeServiceWorker::sig_finish_service, this, &SARRuntimeService::slot_service_work_finish);
        // connect(&m_worker, &SARRuntimeServiceWorker::sig_finish_service, &m_work_thread, &QThread::quit);

        m_work_thread.start();
    }
}

void SARRuntimeService::start_service()
{

}

void SARRuntimeService::sar_service_update(const arma::mat& target_mat)
{
    if(!targets_data.contains(m_selected_target)) return;
    {
        // now only first
        auto target = targets_data.value(m_selected_target);
        auto rot_corr  = ProjectorRuntime::get_rotate_corr(target.target_azh, radar_data.target_azh);
        ProjectorRuntime::project2sightplane({0, 0, 1}, m_ctx, true, rot_corr);
        emit sig_service_data_update(m_ctx.projection_points);
    }
}


void SARRuntimeService::set_base_dir(const QString& dir)
{
    if(s2i)
    {
        s2i->set_base_dir(dir);
    }
}

void SARRuntimeService::slot_service_work_finish()
{
    arma::mat tmp;
    sar_service_update(tmp);

    // to image
    {
        std::string r2t = radar_data.target_id + "-" + targets_data[m_selected_target].target_id;
        auto path = s2i->to_iamge(m_worker.get_current_Smag(), r2t);
        // QString result = QString("%1%2").arg(QCoreApplication::applicationDirPath()).arg(path);

        ::msg::SARMotionInfo::msg_SARMotionResult sar_result;
        sar_result.set_targetid(r2t);
        sar_result.set_resultpath(path.toStdString());

        gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_sar_motion_update_cluster_service, sar_result);
    }
}

void SARRuntimeService::deal_sar_motion_update_service_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::SARMotionInfo::msg_SARMotionInfo *pdata)
{
    ::msg::SARMotionInfo::msg_SARMotionInfo *pmsg = const_cast<::msg::SARMotionInfo::msg_SARMotionInfo *>(pdata);

    QString r2t = QString::fromStdString(pmsg->target2rardarid());
    double r_azh = pmsg->radarazimuth();
    double t_azh = pmsg->targetazimuth();

    radar_data.target_id = r2t.split('-').first().toStdString();
    radar_data.target_azh = r_azh;

    QString target_id = r2t.split('-').last();
    if(targets_data.contains(target_id)){
        targets_data[target_id].target_azh = t_azh;
    } else {
        SARRuntimeData target;
        target.target_id = target_id.toStdString();
        target.target_azh = t_azh;
        targets_data.insert(target_id, target);
    }

    m_selected_target = target_id;

    if(!m_triggered){
        arma::mat tmp;
        sar_service_update(tmp);
        m_triggered = true;
    }
}

void SARRuntimeService::deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata)
{
    QString val = QString::fromStdString(pdata);
    QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);
    if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR))
    {
        auto infotype = jsonobj.value("infotype").toString();
        auto status = jsonobj.value("status").toString();
        //        std::cout<<"deal gaectorhub_agent_sensing_changed reset"<< std::endl;
        if((infotype == "sensingmedia_update") && (status == "reset"))
        {
            if(jsonobj.contains("base_log_dir") && jsonobj.value("base_log_dir").isString())
            {
                auto base_log_dir = jsonobj.value("base_log_dir").toString();
                std::stringstream ss;
                ss<<SettingsConfig::getInstance().getCommserviceName()<<" reset update base_log_dir "<<base_log_dir.toStdString()<<"\n";
                TRACE_LOG_PRINT_EX2(ss);
                std::cout<<ss.str();
                s2i->set_base_dir(base_log_dir);
            }
        }
    }
}


SARRuntimeServiceWorker::SARRuntimeServiceWorker(QObject *parent)
{
    m_sar_core = std::make_shared<sar::SARCore>();
    m_sar_core->init();
    m_sar_hgt = 600000.0; // km
}

arma::mat SARRuntimeServiceWorker::get_current_Smag() const
{
    return m_Smag;
}

void SARRuntimeServiceWorker::slot_update_sar_service(const std::vector<arma::vec3> &target_mat)
{
    // qDebug() << "Worker started in thread:" << QThread::currentThreadId();
    m_Smag = m_sar_core->update(m_sar_hgt, target_mat, m_target_mat_placehoder);
    // qDebug() << "Worker finished in thread:" << QThread::currentThreadId();
    emit sig_finish_service();
}

void SARRuntimeServiceWorker::slot_thread_start()
{
}
