#ifndef SARRUNTIMESERVICE_H
#define SARRUNTIMESERVICE_H

#include "gaeactor_comm_define.h"

#include <QObject>
#include <QHash>
#include <memory>
#include <armadillo>
#include <QThread>

#include "Context/ContextDataRuntime.h"

namespace sar {
class SARCore;
}

namespace msg {
namespace SARMotionInfo {
class msg_SARMotionInfo;
class msg_SARMotionResult;
}
}

class SAR2Image;

class SARRuntimeServiceWorker : public QObject
{
    Q_OBJECT
public:
    explicit SARRuntimeServiceWorker(QObject *parent = nullptr);

    arma::mat get_current_Smag() const;
public slots:
    void slot_update_sar_service(const std::vector<arma::vec3>& target_mat);
    void slot_thread_start();
signals:
    void sig_finish_service();

private:
    arma::mat m_target_mat_placehoder;
    std::shared_ptr<sar::SARCore> m_sar_core;
    double m_sar_hgt;
    arma::mat m_Smag;
};

class SARRuntimeService : public QObject
{
    Q_OBJECT
public:
    struct SARRuntimeData
    {
        SARRuntimeData() {}

        std::string target_id;
        double target_azh;
    };

    explicit SARRuntimeService(QObject *parent = nullptr);

    void init_service();
    void start_service();

    void sar_service_update(const arma::mat& target);

    void set_base_dir(const QString& dir);

signals:
    void sig_service_data_update(const std::vector<arma::vec3>& target_mat);

private slots:
    void slot_service_work_finish();

private:
    void deal_sar_motion_update_service_callback(const COMM_CHANNEL_INFO &channelinfo, const ::msg::SARMotionInfo::msg_SARMotionInfo *pdata);
    void deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata);
private:
    ContextDataRuntime m_ctx;
    SARRuntimeServiceWorker m_worker;
    QThread m_work_thread;

    std::shared_ptr<SAR2Image> s2i;

    std::vector<arma::vec3> m_target_placehoder;


    COMM_CHANNEL_INFO m_subscribe_channel_sar_motion_update_cluster_service;
    COMM_CHANNEL_INFO m_publish_channel_sar_motion_update_cluster_service;
    COMM_CHANNEL_INFO m_subscribe_channel_custom_cmd_info;
    COMM_CHANNEL_INFO m_subscribe_process_status;

    SARRuntimeData radar_data;
    QHash<QString, SARRuntimeData> targets_data;

    QString m_selected_target;

    bool m_triggered;
};

#endif // SARRUNTIMESERVICE_H
