#ifndef MPARMAINSERVICE_H
#define MPARMAINSERVICE_H

#include "gaeactor_comm_define.h"
#include <QObject>
#include <QTimer>
#include <QHash>
#include <memory>

namespace mpar {

class MPARRuntime;
class MotionDataDriverService;

}

namespace msg {
namespace MPARMotionInfo {
class msg_MPARMotionInfo_Array;
};
};

class MPARMainService : public QObject
{
    Q_OBJECT
public:
    struct MotionCacheService
    {
        MotionCacheService() {}

        std::string motion_sig;

        double last_target_x = 0.0;
        double last_target_y = 0.0;
        double last_target_z = 0.0;

        double current_target_x = 0.0;
        double current_target_y = 0.0;
        double current_target_z = 0.0;

        double target_rcs = 0.0;

        bool current_motion_updated = false;

        int interp_cursor = 0;
    };

    explicit MPARMainService(QObject *parent = nullptr);

    void init_service();

    void start_service();
signals:

private:
    void deal_mpar_motion_update_service_callback(const COMM_CHANNEL_INFO &channelinfo, const ::msg::MPARMotionInfo::msg_MPARMotionInfo_Array *pdata);
    bool get_interp_motion_data(MotionCacheService& cache, double& tx, double& ty, double& tz, double& rcs);

    void feedback_ppi(int& frameindex);
    void feedback_target(int& frameindex);
    void feedback_target_fusion(int& frameindex);

private slots:
    void slot_service_status_bar_display(QString msg);

    void slot_service_motion_data_draw();

    void slot_global_timeout();

private:
    mpar::MotionDataDriverService* m_motion_data_driver_se = nullptr;
    COMM_CHANNEL_INFO m_subscribe_channel_mpar_motion_update_cluster_service;
    COMM_CHANNEL_INFO m_publish_channel_mpar_motion_update_cluster_service;
    COMM_CHANNEL_INFO m_publish_channel_mpar_custom_trans_cluster_service;
    COMM_CHANNEL_INFO m_publish_channel_mpar_custom_trans_ppi_cluster_service;
    COMM_CHANNEL_INFO m_publish_channel_mpar_custom_trans_target_cluster_service;

    std::shared_ptr<QTimer> m_global_timer;

    QHash<QString, MotionCacheService> m_motion_caches;

    // 需要发送的目标id
    int m_send_target_id;

    int m_current_select_route_id;
};

#endif // MPARMAINSERVICE_H
