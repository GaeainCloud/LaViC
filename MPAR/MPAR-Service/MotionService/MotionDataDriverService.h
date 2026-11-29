#ifndef MOTIONDATADRIVER_H
#define MOTIONDATADRIVER_H

#include <QObject>
#include <armadillo>
#include <QThread>
#include <atomic>

namespace mpar {

class MPARRuntime;
class MotionDataDriverService : public QObject
{
    Q_OBJECT
public:
    explicit MotionDataDriverService(QObject *parent = nullptr);
    ~MotionDataDriverService();

    void load_motion_data(const QString& file_path);
    bool is_motion_data_empty();

    void start_motion();
    void step_motion(arma::mat midTargetPos, arma::mat midTargetVel, arma::vec targetrcs);

    double update_target_rcs();

signals:

    void sig_motion_data_info(QString info);
    void sig_motion_data_draw();

    void sig_step_mpar(QByteArray TargetPos,
                       QByteArray TargetVel,
                       QByteArray TargetRCS);
public slots:

    void slot_mpar_returned();

private:

    QThread working_thread_;

public:

    mpar::MPARRuntime* mparrt_ = nullptr;

    bool started() const;
    void setStarted(bool started);

private:

    arma::mat motion_data_;
    int ntargets = 0;
    int nframes = 0;

    /**
     * @brief data_frame_cursor_
     * 数据播放记录帧位置
     */
    int data_frame_cursor_ = 0;

    static std::default_random_engine rd_generator_;

    std::atomic_bool started_ = false;
    std::atomic_bool step_in_flight_ = false;


};


}



#endif // MOTIONDATADRIVER_H
