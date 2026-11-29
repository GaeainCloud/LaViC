#ifndef MAINWINDOWMPARWORKBENCH_H
#define MAINWINDOWMPARWORKBENCH_H

#include <QMainWindow>
#include <QThread>
#include <QLabel>
#include <armadillo>
#include "qcustomplot.h"
#include "MPARGlobals.h"
#include "gaeactor_comm_define.h"
#include <QTimer>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindowMPARWorkbench; }
QT_END_NAMESPACE

namespace mpar {

class MPARRuntime;
class MotionDataDriver;

}

namespace msg {
namespace MPARMotionInfo {
class msg_MPARMotionInfo_Array;
class msg_MPARMotionInfo;
};
};

class DialogLog;
class MainWindowMPARWorkbench : public QMainWindow
{
    Q_OBJECT

    struct MotionCache
    {
        MotionCache() {}

        std::string motion_sig;

        double last_target_x;
        double last_target_y;
        double last_target_z;

        double current_target_x;
        double current_target_y;
        double current_target_z;

        double target_rcs;

        bool current_motion_updated = false;

        int interp_cursor;
    };

public:
    MainWindowMPARWorkbench(QWidget *parent = nullptr);
    ~MainWindowMPARWorkbench();

    void start();
    void pause();
    void stop();

    void test_init_ecal();

private:

    void show_beam_arrange();
    void show_beam_scanning();
    void show_ppi();
    void show_1st_2nd_radar_plots();
    void show_evaluation_plots();

private:

    int get_max_event_number();
    void deal_mpar_motion_update_service_callback(const COMM_CHANNEL_INFO &channelinfo, const ::msg::MPARMotionInfo::msg_MPARMotionInfo_Array *pdata);

    bool get_interp_motion_data(MotionCache& cache, double& tx, double& ty, double& tz, double& rcs);

signals:

    void sig_provoke_motion_data();

private slots:

    void slot_status_bar_display(QString msg);

    void slot_motion_data_draw();

    void on_actionOpen_MPAR_triggered();

    void on_actionQuit_triggered();

    void on_actionClose_MPAR_triggered();

    void on_actionStart_triggered();

    void on_actionStop_triggered();

    void on_actionPause_triggered();

    void on_actionLink_triggered();

    void slot_global_timeout();

private:
    Ui::MainWindowMPARWorkbench *ui;

    // new status bar label
    QLabel* status_label_ = new QLabel(this);
    DialogLog* DialogLog_;

    mpar::MotionDataDriver* motion_data_driver_ = nullptr;

    /**
     * @brief motion_status_
     * 0 - stopped
     * 1 - running
     */
    int motion_status_ = 0;

private:

    QCPGraph * graph_beam_arrange_ = nullptr;
    QCPGraph * graph_beam_scanning_ = nullptr;

    QCPGraph * graph_ppi_origin = nullptr;
    QCPGraph * graph_ppi_targets = nullptr;
    QCPGraph * graph_ppi_target_traces = nullptr;

private:

    QCPGraph * graph_1st2nd_echochart_331 = nullptr;
    QCPGraph * graph_1st2nd_wavechart_332 = nullptr;
    QCPGraph * graph_1st2nd_envochart_333 = nullptr;
    QCPGraph * graph_1st2nd_echochart_331x = nullptr;
    QCPGraph * graph_1st2nd_wavechart_332x = nullptr;
    QCPGraph * graph_1st2nd_envochart_333x = nullptr;

    QCPGraph * graph_1st2nd_Rerrchart_334 = nullptr;
    QCPGraph * graph_1st2nd_Aerrchart_335 = nullptr;
    QCPGraph * graph_1st2nd_Eerrchart_336 = nullptr;
    QCPGraph * graph_1st2nd_pscvchart_337 = nullptr;
    QCPGraph * graph_1st2nd_vlcvchart_338 = nullptr;
    QCPGraph * graph_1st2nd_usagchart_339 = nullptr;

private:

    QCPGraph * graph_evaluation_SNR_chart_231 = nullptr;
    QCPGraph * graph_evaluation_PD__chart_232 = nullptr;
    QCPGraph * graph_evaluation_RReschart_233 = nullptr;
    QCPGraph * graph_evaluation_AReschart_234 = nullptr;
    QCPGraph * graph_evaluation_RRP_chart_235 = nullptr;
    QCPGraph * graph_evaluation_Coefchart_236 = nullptr;



private:

    // temp tuple pool
    QVector<mpar::ScheduleEventTuple> eventTuplePool_;
    int real_event_num_ = 0;
    COMM_CHANNEL_INFO m_subscribe_channel_mpar_motion_update_cluster_service;

    std::shared_ptr<QTimer> m_global_timer;

    QHash<QString, MotionCache> m_motion_caches;

    // GeneralUUVFlocking* test=nullptr;

};
#endif // MAINWINDOWMPARWORKBENCH_H
