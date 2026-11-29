#ifndef REVIEW_MANAGER_H
#define REVIEW_MANAGER_H

#include <QObject>
#include <unordered_map>
#include <QMutex>
#include <QJsonArray>
#include "redismanager.h"
#include "./httpserver/dto/AgentDto.hpp"
#include "base_define.h"
#include "src/OriginalMutex.h"
#include "gaeactor_comm_define.h"

namespace stdutils
{
class OriThread;
};

namespace originaldatastoragestd {
class OriginalDataInputManager;
}

class KlusterWebSocketServer;
namespace geactorhubmanager {

struct tagReplayItemInfo
{
    int m_index;
    bool m_bSelected;
    quint64 m_size;
    QString m_date;
    QString m_filename;
    QString m_absoluteFilePath;
    QString m_titlename;
    QString m_titledir;
    QString m_simid;
    QString m_simid_name;
    QString m_simname;
    qint64 m_iTimeStampStart;
    qint64 m_iTimeStampEnd;
    quint64 m_iValidDataTotalLen;
    quint64 m_iFrames;

    quint64 m_startPos;
    quint64 m_startFrames;
    qint64 m_startPosMillseconds;
    tagReplayItemInfo()
    {
        m_size = 0;
        m_bSelected = false;
        m_date = "";
        m_filename = "";
        m_absoluteFilePath = "";
        m_titledir="";
        m_iTimeStampStart = 0;
        m_iTimeStampEnd = 0;
        m_iValidDataTotalLen = 0;
        m_iFrames = 0;
        m_startPos = 0;
        m_startFrames = 0;
        m_startPosMillseconds = 0;
    }

    qint64 getTotalMSecs() const
    {
        QDateTime startTime = QDateTime::fromMSecsSinceEpoch(m_iTimeStampStart);
        QDateTime endTime = QDateTime::fromMSecsSinceEpoch(m_iTimeStampEnd);
        qint64 msecs = startTime.msecsTo(endTime);
        return msecs;
    }
};


struct SiminfoLog
{
    uint64_t id;
    INT32 step_interval;
    double step_dt;
    double step_freq;
    double step_speed;
    INT32 one_second_sim_step_second;
    std::string siname;
    uint64_t timestamp;
};


class ReviewManager : public QObject
{
    Q_OBJECT
public:

    static ReviewManager& getInstance();
    ~ReviewManager();
    //////////////////////////////////////////////////////////////////////////////////////////
    //review
    void loadreviews();
    std::unordered_map<QString, tagReplayItemInfo> &reviewdata();
    void setReviewdata(const std::unordered_map<QString, tagReplayItemInfo> &newReviewdata);

    QJsonObject outputSimulationReviewRange();

    double review_speed() const;

    QString review_status() const;

    INT32 getReview_step_interval() const;

    double getReview_step_dt() const;

    double getReview_step_freq() const;

    INT32 getReview_one_second_sim_step_second() const;

    double getReview_speed() const;
    //////////////////////////////////////////////////////////////////////////////////////////

    void setRecordRunning(bool bRunning);
    double getReview_step_speed() const;

    void get_timer_Freq2(UINT64 xtime, double speed);
    void calc_heartbeat_second(const double &speed);

    static bool clearDir(QString path);
    static void rmdirs(const QString &dirs);
signals:
    //////////////////////////////////////////////////////////////////////////////////////////
    //review
    void sendDataSignal(qint64 iGlobeFileReadBeginValidDataPos, qint64 iDataSendTimeStamp);
    //////////////////////////////////////////////////////////////////////////////////////////
private:
    ReviewManager(QObject *parent = nullptr);

public slots:
    //////////////////////////////////////////////////////////////////////////////////////////
    //review
    void deal_sim_review_ctrl_slot(const QJsonObject &obj);
    void deal_sim_review_slot(const QJsonObject &obj);
    void deal_record_ctrl_slot(const QJsonObject &obj);
    void sendDataSlot(qint64 iGlobeFileReadValidDataPos, qint64 iDataSendTimeStamp);
    void environment_init_succeed_slot();
private:
    void updateRecordstatus(bool bRedord);

    //////////////////////////////////////////////////////////////////////////////////////////
    //review
    void deal_review(const QString& ctrltype,const QString& ctrlparam);

    quint64 jumpToDataMillisecondPosOffsetPercent(double percent);
    void setCurrentReviewItem(const tagReplayItemInfo &_currentreview);
    bool initializeReadFileSlot(tagReplayItemInfo* _currentitem);
    bool review_data_callback(BYTE *pData, UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp, INT64 iGlobeFileReadValidDataPos, TIMESTAMP_TYPE iDataSendTimeStamp);


    void trans_sim_review_end();
    void trans_log(const QString & title, const std::stringstream& log, const std::stringstream& reson, bool bTrans = true);
    bool getDirFilesInfo_ex(int index, const QString& titledir, const QString &datedir, const QString &srcparetndir, const QString &srcdir, bool bRecv);
    void trans_review(BYTE *pData, UINT32 iDataLen);
    void deal_review_to_send(BYTE *pData, UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp, INT64 iGlobeFileReadValidDataPos, TIMESTAMP_TYPE iDataSendTimeStamp);
    //////////////////////////////////////////////////////////////////////////////////////////
    void updatereviewsiminfo();
    void getTimestampRange_reviewdata(const UINT64 &timestamp_start, const UINT64 &timestamp_end);
    void data_deal_thread_func(void *pParam);
    void update_SiminfoLog_to_db(const SiminfoLog &simparamitem);
    std::map<UINT64, SiminfoLog> get_SiminfoLog_from_dbs(const UINT64 &timestamp_start, const UINT64 &timestamp_end);
private:
    //////////////////////////////////////////////////////////////////////////////////////////
    //review
    originaldatastoragestd::OriginalDataInputManager *m_pOriginalDataInputManager;

    qint64 iPrePackDataSendTime;

    qint64 m_iDataFrames;


    uint64_t m_review_min;
    uint64_t m_review_max;
    uint64_t m_review_range;
    uint64_t m_review_cur;
    SiminfoLog m_reviewsimifo;

    double m_review_speed;
    QString m_review_status;

    std::unordered_map<QString, tagReplayItemInfo> m_reviewdata;

    tagReplayItemInfo m_currentreview;
    bool m_review_playstatus;
    bool m_review_pausestatus;
    double m_pausespeed;


    KlusterWebSocketServer* m_binary_websocket_server_ex;
    //////////////////////////////////////////////////////////////////////////////////////////
    std::unordered_map<UINT64, SiminfoLog> m_recordsims;

    stdutils::OriMutexLock m_saveSiminfoLogsmutex;
    std::list<SiminfoLog> m_saveSiminfoLogs;

    stdutils::OriThread* m_hSqliteRecordDataDealThread;
    stdutils::OriMutexLock m_dealmutex;
    stdutils::OriWaitCondition m_dealfullCond;
};
}
#endif // GAEACTOR_HUB_MANAGER_H
