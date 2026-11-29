#pragma execution_character_set("utf-8")
#include "review_manager.h"

#include "loghelper.h"
#include "httpserver.h"
#ifdef Q_OS_WIN32
#include <winsock2.h>
#endif
#include "httpclientinstance.h"
#include "./src/OriginalThread.h"
#include "./src/OriginalDateTime.h"
#include "AosKernelCommon.h"
#include "runningmodeconfig.h"
#include "KlusterWebSocketServer.h"
#include <QJsonObject>
#include "gaeactor_comm_interface.h"
#include "GaeaComm.h"
#include "settingsconfig.h"
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
#include "StateEvaluatorSpaceManager.h"
#include "ExprtkScriptFunctionPool.h"
#endif
#include "src/storage/OriginalDataInputManager.h"
#include "src/storage/OriginalDataOutputManager.h"
#include "gaeactor_hub_manager.h"

#include <algorithm>
#include <sqlite_orm/sqlite_orm.h>

namespace geactorhubmanager {

using namespace sqlite_orm;


inline auto initStorage(const std::string& path) {
    using namespace sqlite_orm;
    auto storage_instance = make_storage(
        path,
        make_table("simrange",
                   make_column("id", &SiminfoLog::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("simname", &SiminfoLog::siname),
                   make_column("step_interval", &SiminfoLog::step_interval),
                   make_column("step_dt", &SiminfoLog::step_dt),
                   make_column("step_freq", &SiminfoLog::step_freq),
                   make_column("step_speed", &SiminfoLog::step_speed),
                   make_column("one_second_sim_step_second", &SiminfoLog::one_second_sim_step_second),
                   make_column("timestamp", &SiminfoLog::timestamp))
        );

    storage_instance.sync_schema();
    return storage_instance;
}
ReviewManager &ReviewManager::getInstance()
{
    static ReviewManager ReviewManager;
    return ReviewManager;
}

ReviewManager::ReviewManager(QObject *parent)
    :QObject(parent),
    m_binary_websocket_server_ex(nullptr),
    m_hSqliteRecordDataDealThread(nullptr)
{
    connect(this, &ReviewManager::sendDataSignal, this, &ReviewManager::sendDataSlot);

    QString localip = SettingsConfig::getInstance().gaeactor_hub_manager_localip();
    if(m_binary_websocket_server_ex == nullptr)
    {
        m_binary_websocket_server_ex = new KlusterWebSocketServer("review server",localip.toStdString().c_str(), SettingsConfig::getInstance().gaeactor_cfg().m_heartbeatwebsocketport+1,nullptr);
        m_binary_websocket_server_ex->listen();
    }

#ifdef _MSC_VER
    m_hSqliteRecordDataDealThread = new stdutils::OriThread(std::bind(&ReviewManager::data_deal_thread_func,this,std::placeholders::_1),\
                                                            nullptr,\
                                                            THREAD_PRIORITY_NORMAL);
#else
    m_hSqliteRecordDataDealThread = new stdutils::OriThread(std::bind(&ReviewManager::data_deal_thread_func,this,std::placeholders::_1),\
                                                            nullptr,\
                                                            2);
#endif
    m_hSqliteRecordDataDealThread->start();
}


ReviewManager::~ReviewManager()
{
    if(m_binary_websocket_server_ex)
    {
        delete m_binary_websocket_server_ex;
    }
    if(m_hSqliteRecordDataDealThread)
    {
        delete m_hSqliteRecordDataDealThread;
    }
}


bool ReviewManager::getDirFilesInfo_ex(int index,const QString& titledir,const QString &datedir,const QString &srcparetndir, const QString &srcdir, bool bRecv)
{
    QString prefixstr = (bRecv) ? "Recv" : "Send";

    //QString srcdir = QDir::currentPath() + srcobj.value("RecordFilePath" + prefixstr).toString();
    tagReplayItemInfo item;
    item.m_index = index;
    QStringList running_info = datedir.split("-");
    QString running_date;
    if(running_info.size()>=1)
    {
        running_date = running_info.at(0);
    }
    QString running_id;
    if(running_info.size()>=2)
    {
        running_id = running_info.at(1);
    }

    QString running_name;
    QString dir_path = QString("%1/siminfo.json").arg(titledir);
    QFileInfo siminfo(dir_path);
    if(siminfo.exists())
    {
        QJsonObject jsdata;
        jsdata = aos::AosKernelCommon::read_json_file_object(dir_path);
        running_name = jsdata.value("simname").toString();
    }

    QDateTime datetime = QDateTime::fromString(running_date, "yyyyMMddhhmm");

    datetime.setTimeSpec(Qt::UTC);
#if (defined(_WIN32)||defined(_WIN64)) /* WINDOWS */
    QDateTime localTime = datetime;
#else /* UNIX */
    //    // 获取本地时区
    //    //QTimeZone localTimeZone = QTimeZone::systemTimeZone();
    //    // 设置时区偏移量为+8:00
    //    QTimeZone localTimeZone = QTimeZone("Asia/Shanghai");

    //    // 将UTC时间转换为本地时间
    //    QDateTime localTime = datetime.toTimeZone(localTimeZone);
    QDateTime localTime = datetime.toOffsetFromUtc(8 * 60 * 60);
#endif

    item.m_date = localTime.toString("yyyy-MM-dd hh:mm:ss.zzz");
    item.m_absoluteFilePath = srcdir;
    item.m_titlename = srcparetndir+"_"+running_date+"_"+running_id+"_"+running_name;
    item.m_titledir = titledir;
    item.m_simid = running_id;
    item.m_simid_name = running_name;
    item.m_simname = datedir+"-"+item.m_titlename;
    //item.m_startPos = srcobj.value("RecordCountDataSize" + prefixstr).toString().toULongLong();
    //item.m_startFrames = srcobj.value("RecordCountFrameCount" + prefixstr).toString().toULongLong();

    QDir recv_dir(srcdir);
    recv_dir.setFilter(QDir::NoDotAndDotDot | QDir::AllEntries);
    QFileInfoList fileEntryListrecv = recv_dir.entryInfoList();
    bool bexist = false;
    for (auto fileinforecv : fileEntryListrecv)
    {
        if (fileinforecv.isFile() && fileinforecv.fileName().endsWith(FILE_SUFFIX) && fileinforecv.fileName().startsWith(prefixstr.toLower()))
        {
            item.m_size += fileinforecv.size();
            originaldatastoragestd::tagOriginalDataFileHeadRecordInfo recordInfo;
            if (originaldatastoragestd::OriginalDataInputManager::getFileTimeStamp(fileinforecv.absoluteFilePath().toStdString().c_str(), recordInfo))
            {
                item.m_iValidDataTotalLen += recordInfo.getCurrentFileValidDataMaxLen();
                item.m_iFrames += recordInfo.getCurrentFileFrames();
                if (0 == item.m_iTimeStampStart)
                {
                    item.m_iTimeStampStart = recordInfo.m_iallTimeStampStart;
                }
                item.m_iTimeStampEnd = recordInfo.m_iallTimeStampEnd;
                bexist = true;
            }
        }
    }
    if (bexist)
    {
        m_reviewdata.insert(std::make_pair(item.m_titlename,std::move(item)));
    }
    return bexist;
}

void ReviewManager::trans_review(BYTE *pData, UINT32 iDataLen)
{
    if(m_binary_websocket_server_ex)
    {
        m_binary_websocket_server_ex->SendBinaryMessage((const char *)pData, iDataLen);
    }
}

void ReviewManager::get_timer_Freq2(UINT64 xtime, double speed)
{
    if(xtime == 0)
    {
        xtime = 100;
    }

    double _outputFreq;
    double one_second_step = (xtime * 10);
    double xhz = one_second_step / (double)(xtime);
    if (speed <= MIN_SPEED_FREQ)
    {
        _outputFreq = xhz * speed;
    }
    else
    {
        // 高倍速优先提高外层 step 频率，超过上限后才增大单步 dt。
        _outputFreq = xhz * speed;
    }
    _outputFreq = std::max(1.0, std::min(_outputFreq, static_cast<double>(MAX_TIMER_FREQ)));

    INT32 _step_interval = (one_second_step / _outputFreq) / (xtime / 100.0);
    double _dt = 1 / _outputFreq * speed * (xtime / 100.0);
    INT32 _heartbeat_one_second_sim_step_second = _dt * _outputFreq;
    std::cout << "Input: " << speed << ", Output Frequency: " << _outputFreq << " Hz " << _step_interval << " ms " << " dt " << _dt << " s " << _heartbeat_one_second_sim_step_second << " s " << std::endl;

    update_SiminfoLog_to_db(SiminfoLog{0,
                                       _step_interval,
                                       _dt,
                                       _outputFreq,
                                       speed,
                                       _heartbeat_one_second_sim_step_second,
                                       GaeactorHubManager::getInstance().simname().toStdString(),
                                       stdutils::OriDateTime::getCurrentUTCTimeStampMSecs()});

}

void ReviewManager::calc_heartbeat_second(const double& speed)
{
    UINT64 xtime = SettingsConfig::getInstance().base_step_timeinterval();

    this->get_timer_Freq2(xtime, speed);
}

void ReviewManager::deal_review_to_send(BYTE *pData, UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp, INT64 iGlobeFileReadValidDataPos, TIMESTAMP_TYPE iDataSendTimeStamp)
{
    m_review_cur = iDataSendTimeStamp;
    trans_review(pData, iDataLen);
}

void ReviewManager::data_deal_thread_func(void *pParam)
{
    bool bEmpty = true;
    {
        stdutils::OriMutexLocker locker(&m_saveSiminfoLogsmutex);
        bEmpty &= m_saveSiminfoLogs.empty();
    }

    if(bEmpty)
    {
        m_dealfullCond.wait(&m_dealmutex);
    }

    using namespace sqlite_orm;

    auto log_dir_simname = SettingsConfig::getInstance().get_log_dir(SettingsConfig::E_LOG_DIR_TYPE_ROOT);
    auto storage_instance = initStorage(log_dir_simname.toStdString()+"/simparamdata.db");

    {
        stdutils::OriMutexLocker locker(&m_saveSiminfoLogsmutex);
        for(auto itor  = m_saveSiminfoLogs.begin(); itor != m_saveSiminfoLogs.end(); itor++)
        {
            auto &SiminfoLog = *itor;
            // make the insertion
            storage_instance.begin_transaction();
            storage_instance.insert(SiminfoLog);
            storage_instance.commit();
        }
        m_saveSiminfoLogs.clear();
    }
}

void ReviewManager::update_SiminfoLog_to_db(const SiminfoLog &simparamitem)
{
    auto log_dir_simname = SettingsConfig::getInstance().get_log_dir(SettingsConfig::E_LOG_DIR_TYPE_ROOT);
    QDir dir(log_dir_simname);
    if(dir.exists())
    {
        stdutils::OriMutexLocker locker(&m_saveSiminfoLogsmutex);
        m_saveSiminfoLogs.push_back(simparamitem);
        m_dealfullCond.wakeAll();
    }
}

std::map<UINT64, SiminfoLog> ReviewManager::get_SiminfoLog_from_dbs(const UINT64 &timestamp_start, const UINT64 &timestamp_end)
{
    std::map<UINT64, SiminfoLog> ret;
#if 0
    using namespace sqlite_orm;
    auto storage_instance = initStorage(m_currentreview.m_titledir.toStdString()+"/simparamdata.db");

    auto count = storage_instance.count<SiminfoLog>(where(c(&SiminfoLog::timestamp) >= timestamp_start
                                                       and c(&SiminfoLog::timestamp) <= timestamp_end));
    if (count != 0)
    {
        auto scids = storage_instance.get_all<SiminfoLog>(where(c(&SiminfoLog::timestamp) >= timestamp_start
                                                             and c(&SiminfoLog::timestamp) <= timestamp_end));
        if (scids.size() >= 0)
        {
            for(int index = 0; index < scids.size(); index++)
            {
                auto sc = scids.at(index);
                ret.insert(std::make_pair(sc.timestamp, sc));
            }
        }
    }
#else

    auto itor = m_recordsims.begin();
    while(itor != m_recordsims.end())
    {
        if(itor->second.timestamp >= timestamp_start && itor->second.timestamp <= timestamp_end)
        {
            ret.insert(std::make_pair(itor->first, itor->second));
            itor = m_recordsims.erase(itor);
            continue;
        }

        itor++;
    }

#endif
    return ret;
}

double ReviewManager::getReview_step_speed() const
{
    return m_reviewsimifo.step_speed;
}

INT32 ReviewManager::getReview_one_second_sim_step_second() const
{
    return m_reviewsimifo.one_second_sim_step_second;
}

double ReviewManager::getReview_step_freq() const
{
    return m_reviewsimifo.step_freq;
}

double ReviewManager::getReview_step_dt() const
{
    return m_reviewsimifo.step_dt;
}

INT32 ReviewManager::getReview_step_interval() const
{
    return m_reviewsimifo.step_interval;
}

QString ReviewManager::review_status() const
{
    return m_review_status;
}

double ReviewManager::getReview_speed() const
{
    return m_review_speed;
}

void ReviewManager::setRecordRunning(bool bRunning)
{
    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_REVIEW_DATA())
    {
        if (bRunning)
        {
            QStringList args;
            args<<SettingsConfig::getInstance().groupname();
            args<<SettingsConfig::getInstance().gaeactor_hub_localip();
            args<<QString::number(SettingsConfig::getInstance().gaeactor_hub_websocketport());
            args<<SettingsConfig::getInstance().get_log_dir(SettingsConfig::E_LOG_DIR_TYPE_RECORD_REVIEW_DATA);

            runningmode::RunningModeConfig::getInstance().restart_process("gaeactor-record",args);
        }
        else
        {
            runningmode::RunningModeConfig::getInstance().kill_process("gaeactor-record");
        }
    }
}

double ReviewManager::review_speed() const
{
    return m_review_speed;
}

std::unordered_map<QString, tagReplayItemInfo> &ReviewManager::reviewdata()
{
    return m_reviewdata;
}

void ReviewManager::setReviewdata(const std::unordered_map<QString, tagReplayItemInfo> &newReviewdata)
{
    m_reviewdata = newReviewdata;
}

QJsonObject ReviewManager::outputSimulationReviewRange()
{
    QDateTime review_dt_cur = QDateTime::fromMSecsSinceEpoch((m_review_cur));
    QDateTime review_dt_min = QDateTime::fromMSecsSinceEpoch((m_review_min));
    QDateTime review_dt_max = QDateTime::fromMSecsSinceEpoch((m_review_max));
    review_dt_cur.setTimeSpec(Qt::UTC);
    review_dt_min.setTimeSpec(Qt::UTC);
    review_dt_max.setTimeSpec(Qt::UTC);
#if (defined(_WIN32)||defined(_WIN64)) /* WINDOWS */
    QDateTime localTime_cur = review_dt_cur;
    QDateTime localTime_min = review_dt_min;
    QDateTime localTime_max = review_dt_max;
#else /* UNIX */
    //    // 获取本地时区
    //    //QTimeZone localTimeZone = QTimeZone::systemTimeZone();
    //    // 设置时区偏移量为+8:00
    //    QTimeZone localTimeZone = QTimeZone("Asia/Shanghai");
    //    QDateTime localTime_cur = review_dt_cur.toTimeZone(localTimeZone);
    //    QDateTime localTime_min = review_dt_min.toTimeZone(localTimeZone);
    //    QDateTime localTime_max = review_dt_max.toTimeZone(localTimeZone);
    QDateTime localTime_cur = review_dt_cur.toOffsetFromUtc(8 * 60 * 60);
    QDateTime localTime_min = review_dt_min.toOffsetFromUtc(8 * 60 * 60);
    QDateTime localTime_max = review_dt_max.toOffsetFromUtc(8 * 60 * 60);
#endif

    QString review_dt_st_cur = localTime_cur.toString("yyyy-MM-dd hh:mm:ss");
    QString review_dt_st_min = localTime_min.toString("yyyy-MM-dd hh:mm:ss");
    QString review_dt_st_max = localTime_max.toString("yyyy-MM-dd hh:mm:ss");

    QJsonObject resultObj;
    resultObj.insert("timestamp_review_min", review_dt_st_min);
    resultObj.insert("timestamp_review_max", review_dt_st_max);
    resultObj.insert("timestamp_review_cur", review_dt_st_cur);
    resultObj.insert("time_review_min", QString::number(m_review_min));
    resultObj.insert("time_review_max", QString::number(m_review_max));
    resultObj.insert("time_review_cur", QString::number(m_review_cur));

    resultObj.insert("simname", m_currentreview.m_simname);
    return resultObj;
}

void ReviewManager::loadreviews()
{
    m_reviewdata.clear();

    QString savedir = QCoreApplication::applicationDirPath() + "/OriginalData";


    bool bsend = false;
    QDir timedir(savedir);
    timedir.setFilter(QDir::NoDotAndDotDot | QDir::AllEntries);
    QFileInfoList fileEntryListtime = timedir.entryInfoList();
    QStringList ss = timedir.entryList();
    int index = 0;
    for (auto fileinfotimedate : fileEntryListtime)
    {
        if (fileinfotimedate.isDir())
        {
            //202411251341-xxxxx
            QString  reocrdsavedir = fileinfotimedate.absoluteFilePath();

            QDir rootdir(reocrdsavedir);
            rootdir.setFilter(QDir::NoDotAndDotDot | QDir::AllEntries);
            QFileInfoList fileEntryList = rootdir.entryInfoList();
            int index = 0;
            for (auto fileinfo : fileEntryList)
            {
                if (fileinfo.isDir())
                {
                    //default
                    QString titledir = fileinfo.absoluteFilePath();
                    QDir timedir(titledir);
                    timedir.setFilter(QDir::NoDotAndDotDot | QDir::AllEntries);
                    QFileInfoList fileEntryListtime = timedir.entryInfoList();
                    QStringList ss = timedir.entryList();
                    for (auto fileinfotime : fileEntryListtime)
                    {
                        if (fileinfotime.isDir() && fileinfotime.fileName().contains("reviewdata"))
                        {
                            QString recordname = fileinfo.fileName() + "_" + fileinfotime.fileName();
                            QString dir_send_str = fileinfotime.absoluteFilePath()+"/gaeactor_out";
                            QDir dir_send(dir_send_str);
                            if (!dir_send.exists())
                            {
                                fileinfotime.dir().rmdir(fileinfotime.absoluteFilePath());
                                continue;
                            }

                            if (dir_send.exists())
                            {
                                bsend = getDirFilesInfo_ex(++index, titledir,fileinfotimedate.fileName(),fileinfo.fileName(), dir_send_str, false);
                            }
                            if (!bsend)
                            {
                                clearDir(fileinfotime.absoluteFilePath());
                                fileinfotime.dir().rmdir(fileinfotime.absoluteFilePath());
                            }
                            else
                            {
                                index++;
                            }
                        }
                    }
                }
            }
        }
    }
}


void ReviewManager::deal_sim_review_ctrl_slot(const QJsonObject &obj)
{
    if(obj.contains("ctrltype") && obj.contains("ctrlparam") && obj.value("ctrltype").isString() && obj.value("ctrlparam").isString())
    {
        auto ctrltype = obj.value("ctrltype").toString();
        auto ctrlparam = obj.value("ctrlparam").toString();
        deal_review(ctrltype, ctrlparam);
    }
}

bool ReviewManager::clearDir(QString path)
{
    if (path.isEmpty())
    {
        return false;
    }

    QDir dir(path);
    if (!dir.exists())
    {
        return false;
    }
    dir.setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);
    QFileInfoList fileList = dir.entryInfoList();
    for (auto file : fileList)
    {
        if (file.isFile())
        {
            file.dir().remove(file.fileName());
        }
        else
        {
            clearDir(file.absoluteFilePath());
            file.dir().rmdir(file.absoluteFilePath());
        }
    }

    return true;
}

void ReviewManager::rmdirs(const QString &dirs)
{
    QDir olddir(dirs);
    if (olddir.exists())
    {
        std::cout << " rem dirs " << dirs.toStdString() << std::endl;
        clearDir(dirs);
        olddir.rmdir(dirs);
    }
}

void ReviewManager::deal_sim_review_slot(const QJsonObject &obj)
{
    if(obj.contains("reviewdata") && obj.value("reviewdata").isString())
    {
        auto reviewdata =  obj.value("reviewdata").toString();
        QString operate = "";
        if (obj.contains("operate") && obj.value("operate").isString())
        {
            operate = obj.value("operate").toString();
        }
        if (operate.isEmpty())
        {
            auto& reviewdatamap = m_reviewdata;
            auto itor = reviewdatamap.find(reviewdata);
            if (itor != reviewdatamap.end())
            {
                this->initializeReadFileSlot(&itor->second);
            }
        }
        else
        {
            if ("review" == operate)
            {
                auto& reviewdatamap = m_reviewdata;
                auto itor = reviewdatamap.find(reviewdata);
                if (itor != reviewdatamap.end())
                {
                    //回放 终止运行的
                    geactorhubmanager::GaeactorHubManager::getInstance().setRunningSim(false);
                    this->initializeReadFileSlot(&itor->second);
                }
            }
            else if ("delete" == operate)
            {
                auto& reviewdatamap = m_reviewdata;
                auto itor = reviewdatamap.find(reviewdata);
                if (itor != reviewdatamap.end())
                {
                    rmdirs(itor->second.m_titledir);
                }
            }
            else if ("delete_all" == operate)
            {
                auto& reviewdatamap = m_reviewdata;
                auto itor = reviewdatamap.begin();
                while (itor != reviewdatamap.end())
                {
                    rmdirs(itor->second.m_titledir);
                    itor++;
                }
                m_reviewdata.clear();
            }
        }
    }
}

void ReviewManager::deal_record_ctrl_slot(const QJsonObject &obj)
{
    if(obj.contains("ctrl") && obj.value("ctrl").isBool())
    {
        bool bEnable = obj.value("ctrl").toBool();
        this->updateRecordstatus(bEnable);
    }
}

void ReviewManager::trans_sim_review_end()
{
    QJsonObject json;
    json.insert("title", "sim_review_process");
    json.insert("flight","sim_review_process_finished");
    json.insert("reson", "sim_review_process_finished");
    json.insert("type", "review");
    json.insert("timestamp", QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
    GaeactorHubManager::getInstance().sendMessage(aos::AosKernelCommon::json_object_to_string(json));
}

void ReviewManager::trans_log(const QString &title, const std::stringstream &log, const std::stringstream &reson, bool bTrans)
{
    QString trimestampstr = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    if (bTrans)
    {
        QJsonObject json;
        json.insert("title", title);
        json.insert("flight", QString::fromStdString(log.str()));
        json.insert("reson", QString::fromStdString(reson.str()));
        json.insert("type", "runtime");
        json.insert("timestamp", trimestampstr);
        GaeactorHubManager::getInstance().sendMessage(aos::AosKernelCommon::json_object_to_string(json));
    }
    std::stringstream ss;
    ss <<trimestampstr.toStdString()<<" "<< title.toStdString() << log.str() << "【" << reson.str() << "】";
    //    TRACE_LOG_PRINT_EX2(ss)
    std::cout<<ss.str()<<std::endl;
}

void ReviewManager::getTimestampRange_reviewdata(const UINT64 &timestamp_start, const UINT64 &timestamp_end)
{
    auto siminfos = get_SiminfoLog_from_dbs(timestamp_start, timestamp_end);

    for(auto itor = siminfos.rbegin(); itor != siminfos.rend(); itor++)
    {
        m_reviewsimifo = itor->second;
        break;
    }
}

void ReviewManager::sendDataSlot(qint64 iGlobeFileReadValidDataPos, qint64 iDataSendTimeStamp)
{
    getTimestampRange_reviewdata(iPrePackDataSendTime, iDataSendTimeStamp);

    iPrePackDataSendTime = iDataSendTimeStamp;

    if(iGlobeFileReadValidDataPos == m_currentreview.m_iValidDataTotalLen)
    {
        if(m_pOriginalDataInputManager->getBRunning())
        {
            m_pOriginalDataInputManager->stop();
        }
        m_review_pausestatus = false;
        m_review_status = "stop";
        trans_log("操作：回放结束 ", std::stringstream(), std::stringstream());
        trans_sim_review_end();
    }
}

void ReviewManager::environment_init_succeed_slot()
{
    update_SiminfoLog_to_db(SiminfoLog{0,
                                       gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().step_interval,
                                       gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().step_dt,
                                       gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().step_freq,
                                       gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().step_speed,
                                       gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().one_second_sim_step_second,
                                       GaeactorHubManager::getInstance().simname().toStdString(),
                                       stdutils::OriDateTime::getCurrentUTCTimeStampMSecs()});
}


void ReviewManager::updateRecordstatus(bool bRedord)
{    
    SettingsConfig::getInstance().updateRecordstatus(bRedord);
    bool bStartRuning = false;
    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_REVIEW_DATA())
    {
        if(SettingsConfig::getInstance().lavic_desktop_cfg().m_recording)
        {
            bStartRuning = true;
        }
    }

    setRecordRunning(bStartRuning);
}

quint64 ReviewManager::jumpToDataMillisecondPosOffsetPercent(double percent)
{
    if (m_pOriginalDataInputManager)
    {
        m_pOriginalDataInputManager->stop();

        qint64 totalMSecs = m_currentreview.getTotalMSecs();
        quint64 iJumpDataMillisecondPos = totalMSecs *percent;
        m_iDataFrames = m_pOriginalDataInputManager->jumpToDataMillisecondPos(iJumpDataMillisecondPos) - 1;
        m_pOriginalDataInputManager->start();

        /////////////////////////////////////////////////////////////
        auto formatTimeStr=[](qint64 msecs)->std::string{
            qint64 dd =  msecs / (3600 * 1000 * 24);
            qint64 hh = (msecs - dd * (3600 * 1000 * 24)) / (3600 * 1000);
            qint64 mm = (msecs - hh * (3600 * 1000)) / (60 * 1000);
            qint64 ss = (msecs - hh * (3600 * 1000) - mm * (60 * 1000)) / 1000;
            qint64 ms = (msecs - hh * (3600 * 1000) - mm * (60 * 1000) - ss * 1000) % 1000;
            QString timestr = QString("%1 %2:%3:%4.%5").arg(QString::number(dd), 2, '0').arg(QString::number(hh), 2, '0').arg(QString::number(mm), 2, '0').arg(QString::number(ss), 2, '0').arg(QString::number(ms), 3, '0');
            return timestr.toStdString();
        };
        std::cout<<"trigger jump to "<<percent<<" "<<iJumpDataMillisecondPos<<"-->"<<formatTimeStr(iJumpDataMillisecondPos)<<" / "<<totalMSecs<<"-->"<<formatTimeStr(totalMSecs)<<"\n";

        /////////////////////////////////////////////////////////////
    }
    return m_iDataFrames;

}


void ReviewManager::updatereviewsiminfo()
{
    m_recordsims.clear();

    using namespace sqlite_orm;
    auto storage_instance = initStorage(m_currentreview.m_titledir.toStdString()+"/simparamdata.db");

    auto _recordsimss = storage_instance.get_all<SiminfoLog>();
    if (_recordsimss.size() > 0)
    {
        for(int index = 0; index < _recordsimss.size(); index++)
        {
            auto sc = _recordsimss.at(index);
            m_recordsims.insert(std::make_pair(sc.timestamp, sc));
        }
    }

    for(auto itor = m_recordsims.begin(); itor != m_recordsims.end(); itor++)
    {
        m_reviewsimifo = itor->second;
        break;
    }
}
void ReviewManager::setCurrentReviewItem(const tagReplayItemInfo &_currentreview)
{
    m_currentreview = _currentreview;
    updatereviewsiminfo();
    m_review_min = _currentreview.m_iTimeStampStart;
    m_review_max = _currentreview.m_iTimeStampEnd;
    m_review_range  = _currentreview.getTotalMSecs();
    m_review_cur = _currentreview.m_iTimeStampStart;
}


bool ReviewManager::initializeReadFileSlot(tagReplayItemInfo* _currentitem)
{
    if (nullptr == _currentitem)
    {
        return false;
    }

    setCurrentReviewItem(*_currentitem);
    //    m_bInitialize = false;

    if (m_pOriginalDataInputManager != nullptr)
    {
        m_pOriginalDataInputManager->clear();
        delete m_pOriginalDataInputManager;
        m_pOriginalDataInputManager = nullptr;
    }

    try
    {
        m_pOriginalDataInputManager = new originaldatastoragestd::OriginalDataInputManager();
    }
    catch (...)
    {
        m_pOriginalDataInputManager = nullptr;

        return false;
    }


    if (!m_pOriginalDataInputManager->initialize(m_currentreview.m_absoluteFilePath.toStdString().c_str(), nullptr, std::bind(&ReviewManager::review_data_callback, this,
                                                                                                                                                         std::placeholders::_1,
                                                                                                                                                         std::placeholders::_2,
                                                                                                                                                         std::placeholders::_3,
                                                                                                                                                         std::placeholders::_4,
                                                                                                                                                         std::placeholders::_5)))
    {
        return false;
    }
    m_review_playstatus = false;
    m_review_pausestatus = false;
    m_review_speed = m_pOriginalDataInputManager->getReadSpeed();
    return true;
}

bool ReviewManager::review_data_callback(BYTE *pData, UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp, INT64 iGlobeFileReadValidDataPos, TIMESTAMP_TYPE iDataSendTimeStamp)
{
    auto inputstorageType = m_pOriginalDataInputManager->getInputStorageType();
    //    inputstorageType = originaldatastoragestd::OriginalDataInputManager::ENUM_INPUTSTORAGE_TYPE_RECV_COMPRESS;
    switch (inputstorageType)
    {
    case originaldatastoragestd::OriginalDataInputManager::ENUM_INPUTSTORAGE_TYPE_SEND:
    case originaldatastoragestd::OriginalDataInputManager::ENUM_INPUTSTORAGE_TYPE_RECV:
    {
        //        QDateTime datetime = QDateTime::fromMSecsSinceEpoch(iTimeStamp);
        //        QDateTime currentDateTime = QDateTime::currentDateTime().toUTC();;
        //        qDebug() << formatTimeStr(iDataSendTimeStamp - m_pCurrentitem->m_iTimeStampStart) << "_" << formatTimeStr(m_payStart.msecsTo(currentDateTime)) << "_" << formatTimeStr(m_payStart.msecsTo(datetime));
        //        qDebug() << datetime.toString("yyyy-MM-dd hh:mm:ss.zzz") << "len " << iDataLen /*<< ":" << array.toHex(' ')*/;
        emit this->sendDataSignal(iGlobeFileReadValidDataPos, iDataSendTimeStamp);

        deal_review_to_send(pData, iDataLen, iTimeStamp, iGlobeFileReadValidDataPos, iDataSendTimeStamp);
    }
    break;
    case originaldatastoragestd::OriginalDataInputManager::ENUM_INPUTSTORAGE_TYPE_SEND_COMPRESS:
    case originaldatastoragestd::OriginalDataInputManager::ENUM_INPUTSTORAGE_TYPE_RECV_COMPRESS:
    {
        //        this->decodestateData(pData,iDataLen,iTimeStamp,iGlobeFileReadBeginValidDataPos,iDataSendTimeStamp, true);
    }
    break;
    default:
        break;
    }
    return true;
}

void ReviewManager::deal_review(const QString &ctrltype, const QString &ctrlparam)
{
    if(m_pOriginalDataInputManager)
    {
        if(ctrltype == "prgctrl")
        {
            double speed = ctrlparam.toDouble();

            if(m_pOriginalDataInputManager->getBRunning())
            {
                if(fabs(m_pOriginalDataInputManager->getReadSpeed() - 0.0) < EPSILON_7)
                {
                    //暂停状态
                    m_pausespeed = speed;
                    m_review_speed = speed;
                }
                else
                {
                    //非暂停状态
                    m_review_speed = speed;
                    m_pOriginalDataInputManager->setReadSpeed(speed);
                }

                std::stringstream ss;
                ss<<QString::number(speed).toStdString();
                trans_log("操作：回放速度调整",ss,std::stringstream());
            }
            else
            {

                std::stringstream ss;
                ss<<QString::number(speed).toStdString();
                trans_log("操作：回放未启动，回放速度调整无效",ss,std::stringstream());
            }

        }
        else if(ctrltype == "processctrl")
        {
            if("start" == ctrlparam)
            {
                m_review_playstatus = true;
                if (!m_pOriginalDataInputManager->getBRunning())
                {
                    m_pOriginalDataInputManager->start();
                }
                m_review_status = "start";
                trans_log("操作：回放启动",std::stringstream(),std::stringstream());
            }
            if("pause" == ctrlparam)
            {
                m_review_pausestatus = true;
                if (m_pOriginalDataInputManager->getBRunning())
                {
                    m_pausespeed = m_pOriginalDataInputManager->getReadSpeed();
                    m_review_speed = 0.0;
                    m_pOriginalDataInputManager->setReadSpeed(0.0);
                }
                m_review_status = "pause";
                trans_log("操作：回放暂停",std::stringstream(),std::stringstream());
            }

            if("resume" == ctrlparam)
            {
                m_review_pausestatus = false;
                if (m_pOriginalDataInputManager->getBRunning())
                {
                    m_review_speed = m_pausespeed;
                    m_pOriginalDataInputManager->setReadSpeed(m_pausespeed);
                }
                m_review_status = "resume";
                trans_log("操作：回放继续",std::stringstream(),std::stringstream());
            }

            if("stop" == ctrlparam)
            {
                m_review_playstatus = false;
                if (m_pOriginalDataInputManager->getBRunning())
                {
                    m_pOriginalDataInputManager->stop();
                }
                m_review_status = "stop";
                trans_log("操作：回放终止",std::stringstream(),std::stringstream());
            }
        }
        else if(ctrltype == "processjumpctrl")
        {
            double percent = ctrlparam.toDouble();

            m_iDataFrames = this->jumpToDataMillisecondPosOffsetPercent(percent);
        }
    }
}

}
