#pragma execution_character_set("utf-8")
#include "runningmodeconfig.h"
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QFileInfo>
#include <QProcessEnvironment>
#include <iostream>
#include <sstream>
#include <QProcess>
#include "loghelper.h"

#include "settingsconfig.h"

#ifdef Q_OS_WIN32
#include "ProcessHelper.h"
#elif defined(Q_OS_LINUX)
#include <cstdlib> // 包含 system 函数的头文件
#include <iostream>
#include <unistd.h>
#include <signal.h>


#include <iostream>
#include <unistd.h>
#include <sys/syscall.h>
#include <dirent.h>
#include <cstring>

#endif

namespace runningmode {

#if defined(Q_OS_LINUX)
namespace {

bool use_embedded_arm64_runtime(const QString &working_dir, const QString &app_path)
{
    QFileInfo app_info(app_path);
    QFileInfo loader_info(working_dir + "/ld-linux-aarch64.so.1");
    QFileInfo runtime_dir_info(working_dir + "/crt");

    return app_info.exists()
            && loader_info.exists()
            && loader_info.isExecutable()
            && runtime_dir_info.exists()
            && runtime_dir_info.isDir();
}

bool process_cmdline_contains_group(const QString &cmdline_path, const QString &groupname)
{
    QFile cmdline_file(cmdline_path);
    if(!cmdline_file.open(QIODevice::ReadOnly))
    {
        return false;
    }

    QByteArray cmdline = cmdline_file.readAll();
    if(cmdline.isEmpty())
    {
        return false;
    }

    cmdline.replace('\0', ' ');
    return QString::fromLocal8Bit(cmdline).contains(groupname);
}

void configure_embedded_arm64_runtime(QProcess &process,
                                      const QString &working_dir,
                                      const QString &app_path,
                                      const QStringList &app_arguments)
{
    const QString runtime_dir = working_dir + "/crt";
    const QString runtime_loader = working_dir + "/ld-linux-aarch64.so.1";

    QStringList launch_arguments;
    launch_arguments << "--library-path"
                     << QString("%1:%2").arg(runtime_dir, working_dir)
                     << app_path;
    launch_arguments << app_arguments;

    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.remove("LD_PRELOAD");
    env.remove("LD_AUDIT");

    const QString embedded_library_path = QString("%1:%2").arg(runtime_dir, working_dir);
    const QString existing_library_path = env.value("LD_LIBRARY_PATH");
    if (existing_library_path.isEmpty()) {
        env.insert("LD_LIBRARY_PATH", embedded_library_path);
    } else {
        env.insert("LD_LIBRARY_PATH", embedded_library_path + ":" + existing_library_path);
    }

    process.setProgram(runtime_loader);
    process.setArguments(launch_arguments);
    process.setProcessEnvironment(env);
}

} // namespace
#endif

void configure_process_launch(QProcess &process,
                              const QString &working_dir,
                              const QString &app_path,
                              const QStringList &arguments)
{
    process.setWorkingDirectory(working_dir);

#if defined(Q_OS_LINUX)
    if (use_embedded_arm64_runtime(working_dir, app_path)) {
        configure_embedded_arm64_runtime(process, working_dir, app_path, arguments);
        return;
    }
#endif

    process.setProgram(app_path);
    process.setArguments(arguments);
}

RunningModeConfig &RunningModeConfig::getInstance()
{
    static RunningModeConfig configmanager;
    return configmanager;
}

RunningModeConfig::~RunningModeConfig()
{

}

void RunningModeConfig::update(const tagRunningModeParam &_tagRunningModeParam)

{
    QString path = QCoreApplication::applicationDirPath()+"/cfg/runningmode.json";

    QJsonObject jsonobj;
    jsonobj.insert("USING_TRANS_MODE_POSDATA",_tagRunningModeParam._USING_TRANS_MODE_POSDATA);
    jsonobj.insert("USING_TRANS_MODE_POSDATA_POI",_tagRunningModeParam._USING_TRANS_MODE_POSDATA_POI);
    jsonobj.insert("USING_TRANS_MODE_SENSORDATA",_tagRunningModeParam._USING_TRANS_MODE_SENSORDATA);
    jsonobj.insert("USING_TRANS_MODE_EVENTDATA",_tagRunningModeParam._USING_TRANS_MODE_EVENTDATA);
    jsonobj.insert("USING_TRANS_MODE_SMDINFODATA",_tagRunningModeParam._USING_TRANS_MODE_SMDINFODATA);
    jsonobj.insert("USING_DEAL_UPDATE_EVENT",_tagRunningModeParam._USING_DEAL_UPDATE_EVENT);
    jsonobj.insert("USING_DEAL_SENSINGMEDIA_FILTER",_tagRunningModeParam._USING_DEAL_SENSINGMEDIA_FILTER);
    jsonobj.insert("USING_DEAL_ATTACHED_FILTER",_tagRunningModeParam._USING_DEAL_ATTACHED_FILTER);
    jsonobj.insert("USING_DEAL_ATTACHED_GENERATE",_tagRunningModeParam._USING_DEAL_ATTACHED_GENERATE);
    jsonobj.insert("USING_DEAL_EVENT_BY_TIMESTAMP_ORDER",_tagRunningModeParam._USING_DEAL_EVENT_BY_TIMESTAMP_ORDER);
    jsonobj.insert("USING_DEAL_GENERATE_SENSE_BY_SWEEP",_tagRunningModeParam._USING_DEAL_GENERATE_SENSE_BY_SWEEP);
    jsonobj.insert("USING_DEAL_HIGH_TRIPLE_SPEED", _tagRunningModeParam._USING_DEAL_HIGH_TRIPLE_SPEED);
    jsonobj.insert("USING_RECORD_RECEIVE_DATA",_tagRunningModeParam._USING_RECORD_RECEIVE_DATA);

    jsonobj.insert("USING_RECORD_REVIEW_DATA",_tagRunningModeParam._USING_RECORD_REVIEW_DATA);
    jsonobj.insert("USING_RECORD_HDF5_DATA",_tagRunningModeParam._USING_RECORD_HDF5_DATA);
    jsonobj.insert("USING_RECORD_HDF5_DATA_USERDEF",_tagRunningModeParam._USING_RECORD_HDF5_DATA_USERDEF);
    jsonobj.insert("USING_RECORD_HDF5_DATA_INERVALVAR",_tagRunningModeParam._USING_RECORD_HDF5_DATA_INERVALVAR);
    jsonobj.insert("USING_RECORD_HDF5_DATA_AGENTPOS",_tagRunningModeParam._USING_RECORD_HDF5_DATA_AGENTPOS);
    jsonobj.insert("USING_RECORD_SQLITE_DATA",_tagRunningModeParam._USING_RECORD_SQLITE_DATA);

    jsonobj.insert("USING_CREATE_BY_RUNTIMEDATA",_tagRunningModeParam._USING_CREATE_BY_RUNTIMEDATA);
    jsonobj.insert("USING_EXPERIMENT_AUTO_START",_tagRunningModeParam._USING_EXPERIMENT_AUTO_START);


    jsonobj.insert("MODE_USING_ECHO_GENERATE_DIRECT",_tagRunningModeParam._MODE_USING_ECHO_GENERATE_DIRECT);
    jsonobj.insert("MODE_USING_FILTER_TARGET",_tagRunningModeParam._MODE_USING_FILTER_TARGET);
    jsonobj.insert("MODE_USING_DEBUG_INFO",_tagRunningModeParam._MODE_USING_DEBUG_INFO);
    jsonobj.insert("MODE_USING_CLEAR_OLD_SENSOR_SENSINGMEDIA_FORCE_COVER_MODE",_tagRunningModeParam._MODE_USING_CLEAR_OLD_SENSOR_SENSINGMEDIA_FORCE_COVER_MODE);
    jsonobj.insert("MODE_USING_RUNNING_PARALLEL_MODE",_tagRunningModeParam._MODE_USING_RUNNING_PARALLEL_MODE);
    jsonobj.insert("MODE_USING_939_MODE",_tagRunningModeParam._MODE_USING_939_MODE);

    write_json_file_object(path,jsonobj);

    load();
}

void RunningModeConfig::set_refresh_event_by_thread(bool bRefresh)
{
    MODE_USING_GENERATE_DETECT_EVENT_INDEPENDENT_THREAD = bRefresh;
}

void RunningModeConfig::set_refresh_event_by_driver(bool bRefresh)
{
    MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_POS = bRefresh;
    MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_SENSOR = bRefresh;
}

qint64 RunningModeConfig::restart_process(const QString &exename, const QStringList &arguments)
{
    kill_process(exename);
    return start_process_detached(exename, arguments);
}

RunningModeConfig::RunningModeConfig(QObject *parent)
    :QObject(parent)
{
    load();
}

void RunningModeConfig::load()
{
    QString path = QCoreApplication::applicationDirPath();
    auto jsonobj = read_json_file_object(path+"/cfg/runningmode.json");

    USING_TRANS_MODE_POSDATA = jsonobj.value("USING_TRANS_MODE_POSDATA").toBool(true);
    USING_TRANS_MODE_POSDATA_POI = jsonobj.value("USING_TRANS_MODE_POSDATA_POI").toBool(true);
    USING_TRANS_MODE_SENSORDATA = jsonobj.value("USING_TRANS_MODE_SENSORDATA").toBool(true);
    USING_TRANS_MODE_EVENTDATA = jsonobj.value("USING_TRANS_MODE_EVENTDATA").toBool(false);
    USING_TRANS_MODE_SMDINFODATA = jsonobj.value("USING_TRANS_MODE_SMDINFODATA").toBool(false);
    USING_DEAL_UPDATE_EVENT = jsonobj.value("USING_DEAL_UPDATE_EVENT").toBool(true);
    USING_DEAL_SENSINGMEDIA_FILTER = jsonobj.value("USING_DEAL_SENSINGMEDIA_FILTER").toBool(true);
    USING_DEAL_ATTACHED_FILTER = jsonobj.value("USING_DEAL_ATTACHED_FILTER").toBool(true);
    USING_DEAL_ATTACHED_GENERATE = jsonobj.value("USING_DEAL_ATTACHED_GENERATE").toBool(true);
    USING_RECORD_RECEIVE_DATA = jsonobj.value("USING_RECORD_RECEIVE_DATA").toBool(false);

    USING_RECORD_REVIEW_DATA = jsonobj.value("USING_RECORD_REVIEW_DATA").toBool(false);
    USING_RECORD_HDF5_DATA = jsonobj.value("USING_RECORD_HDF5_DATA").toBool(false);
    USING_RECORD_HDF5_DATA_USERDEF = jsonobj.value("USING_RECORD_HDF5_DATA_USERDEF").toBool(false);
    USING_RECORD_HDF5_DATA_INERVALVAR = jsonobj.value("USING_RECORD_HDF5_DATA_INERVALVAR").toBool(false);
    USING_RECORD_HDF5_DATA_AGENTPOS = jsonobj.value("USING_RECORD_HDF5_DATA_AGENTPOS").toBool(false);
    USING_RECORD_SQLITE_DATA = jsonobj.value("USING_RECORD_SQLITE_DATA").toBool(false);

    USING_CREATE_BY_RUNTIMEDATA = jsonobj.value("USING_CREATE_BY_RUNTIMEDATA").toBool(false);
    USING_EXPERIMENT_AUTO_START = jsonobj.value("USING_EXPERIMENT_AUTO_START").toBool(false);

    USING_DEAL_EVENT_BY_TIMESTAMP_ORDER = jsonobj.value("USING_DEAL_EVENT_BY_TIMESTAMP_ORDER").toBool(true);
    USING_DEAL_GENERATE_SENSE_BY_SWEEP = jsonobj.value("USING_DEAL_GENERATE_SENSE_BY_SWEEP").toBool(true);
    USING_DEAL_HIGH_TRIPLE_SPEED = jsonobj.value("USING_DEAL_HIGH_TRIPLE_SPEED").toBool(true);

    MODE_USING_ECHO_GENERATE_DIRECT  = jsonobj.value("MODE_USING_ECHO_GENERATE_DIRECT").toBool(false);
    MODE_USING_FILTER_TARGET  = jsonobj.value("MODE_USING_FILTER_TARGET").toBool(false);
    MODE_USING_DEBUG_INFO  = jsonobj.value("MODE_USING_DEBUG_INFO").toBool(false);
    MODE_USING_CLEAR_OLD_SENSOR_SENSINGMEDIA_FORCE_COVER_MODE = jsonobj.value("MODE_USING_CLEAR_OLD_SENSOR_SENSINGMEDIA_FORCE_COVER_MODE").toBool(true);
    ///////////////////////////////////////////////////////////////
    //RUNNING_MODE
    MODE_USING_RUNNING_PARALLEL_MODE = jsonobj.value("MODE_USING_RUNNING_PARALLEL_MODE").toBool(false);
    MODE_USING_939_MODE = jsonobj.value("MODE_USING_939_MODE").toBool(false);

    ///////////////////////////////////////////////////////////////

    if(MODE_USING_RUNNING_PARALLEL_MODE)
    {
#if 1
        //所有的操作都并行【位置/场刷新， 事件生成 /事件处理均处于各自独立线程中机型】
#if 0
        MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_POS = true;
        MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_SENSOR = true;
        MODE_USING_GENERATE_DETECT_EVENT_INDEPENDENT_THREAD = false;
        MODE_USING_DEAL_DETECT_EVENT_BY_GENERATE_THREAD = true;
        MODE_USING_DEAL_DETECT_EVENT_QUEUE_TO_AGENT_ACTION_THREAD = false;
        MODE_USING_AGENT_STEP_UPDATE_PARALLEL = true;
        MODE_USING_AGENT_ACTION_UPDATE_PARALLEL = true;
        MODE_USING_DEAL_DETECT_EVENT_PARALLEL = false;
#else

        MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_POS = false;
        MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_SENSOR = false;
        MODE_USING_GENERATE_DETECT_EVENT_INDEPENDENT_THREAD = false;
        MODE_USING_DEAL_DETECT_EVENT_BY_GENERATE_THREAD = false;
        MODE_USING_DEAL_DETECT_EVENT_QUEUE_TO_AGENT_ACTION_THREAD = false;
        MODE_USING_AGENT_STEP_UPDATE_PARALLEL = true;
        MODE_USING_AGENT_ACTION_UPDATE_PARALLEL = true;
        MODE_USING_DEAL_DETECT_EVENT_PARALLEL = true;
#endif
#else

        //一个线程位置属性/场刷新 生成检测事件 并处理事件
        MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_POS = true;
        MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_SENSOR = true;
        MODE_USING_GENERATE_DETECT_EVENT_INDEPENDENT_THREAD = false;
        MODE_USING_DEAL_DETECT_EVENT_BY_GENERATE_THREAD = true;
        MODE_USING_DEAL_DETECT_EVENT_QUEUE_TO_AGENT_ACTION_THREAD = false;
        MODE_USING_AGENT_STEP_UPDATE_PARALLEL = true;
        MODE_USING_AGENT_ACTION_UPDATE_PARALLEL = true;
        MODE_USING_DEAL_DETECT_EVENT_PARALLEL = false;
#endif
    }
    else
    {
        MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_POS = true;
        MODE_USING_GENERATE_DETECT_EVENT_AFTER_AGENT_STEP_UPDATE_SENSOR = true;
        MODE_USING_GENERATE_DETECT_EVENT_INDEPENDENT_THREAD = false;
        MODE_USING_DEAL_DETECT_EVENT_BY_GENERATE_THREAD = true;
        MODE_USING_DEAL_DETECT_EVENT_QUEUE_TO_AGENT_ACTION_THREAD = false;
        MODE_USING_AGENT_STEP_UPDATE_PARALLEL = false;
        MODE_USING_AGENT_ACTION_UPDATE_PARALLEL = false;
        MODE_USING_DEAL_DETECT_EVENT_PARALLEL = false;
    }

    if(MODE_USING_939_MODE)
    {
        START_RUN_STEP = false;
        USING_TRANS_MODE_POSDATA = true;
        USING_TRANS_MODE_POSDATA_POI = false;
        USING_TRANS_MODE_SENSORDATA = false;
        USING_TRANS_MODE_EVENTDATA = false;
        USING_TRANS_MODE_SMDINFODATA = false;
        USING_DEAL_UPDATE_EVENT = false;
        USING_DEAL_EVENT_BY_TIMESTAMP_ORDER = false;
        USING_DEAL_GENERATE_SENSE_BY_SWEEP = false;
        USING_DEAL_HIGH_TRIPLE_SPEED = false;
        USING_DEAL_SENSINGMEDIA_FILTER = false;
        USING_DEAL_ATTACHED_FILTER = true;
        USING_DEAL_ATTACHED_GENERATE = false;
        USING_RECORD_RECEIVE_DATA = false;

        USING_RECORD_REVIEW_DATA = false;
        USING_RECORD_HDF5_DATA = false;
        USING_RECORD_HDF5_DATA_USERDEF = false;
        USING_RECORD_HDF5_DATA_INERVALVAR = false;
        USING_RECORD_HDF5_DATA_AGENTPOS = false;
        USING_RECORD_SQLITE_DATA = false;

        USING_CREATE_BY_RUNTIMEDATA = true;
        USING_EXPERIMENT_AUTO_START = false;
        MODE_USING_CLEAR_OLD_SENSOR_SENSINGMEDIA_FORCE_COVER_MODE = true;
        MODE_USING_ECHO_GENERATE_DIRECT = false;
        MODE_USING_DEBUG_INFO = false;
        MODE_USING_FILTER_TARGET = false;
        MODE_USING_ENABLE_UPDATE_REDIS = false;

    }
    else
    {
        START_RUN_STEP = true;
        //        USING_DEAL_UPDATE_EVENT = true;
        //        USING_DEAL_SENSINGMEDIA_FILTER = true;
        //        USING_DEAL_ATTACHED_FILTER = true;
        //        USING_DEAL_EVENT_BY_TIMESTAMP_ORDER = true;
        //      USING_TRANS_MODE_SENSORDATA = true;
        //      USING_TRANS_MODE_EVENTDATA = false;
        //USING_TRANS_MODE_SMDINFODATA = false;
        MODE_USING_ENABLE_UPDATE_REDIS = true;
    }
}



qint64 RunningModeConfig::start_process_detached(const QString& exename,const QStringList & arguments)
{
    QString working_dir = QCoreApplication::applicationDirPath();

    QString _app_path;
#if defined (Q_OS_WINDOWS)
    _app_path = working_dir + "/" + exename+".exe";
#elif defined (Q_OS_LINUX) || defined(Q_OS_MAC)
    _app_path = working_dir + "/" + exename;
#endif
    std::stringstream ss1;
    ss1 << "*****************start process " << _app_path.toStdString() << "\n";
    TRACE_LOG_PRINT_EX2(ss1);
    QFileInfo qfi(_app_path);
    if (qfi.exists()) {
        QProcess p;
        configure_process_launch(p, working_dir, _app_path, arguments);
        qint64 pid = 0;
        auto d = p.startDetached(&pid);
        if (!d) {
            return -1;
        }
        else {
            return pid;
        }
    }
    else {
        std::stringstream ss;
        ss << "*****************Failed to locate executable. @" << _app_path.toStdString() << "\n";
        TRACE_LOG_PRINT_EX2(ss);
        return false;
    }
}

qint64 RunningModeConfig::start_process(const QString& exename, const QStringList &arguments)
{
    QString working_dir = QCoreApplication::applicationDirPath();
    QString _app_path;
#if defined (Q_OS_WINDOWS)
    _app_path = working_dir + "/" + exename+".exe";
#elif defined (Q_OS_LINUX) || defined(Q_OS_MAC)
    _app_path = working_dir + "/" + exename;
#endif
    std::stringstream ss1;
    ss1 << "*****************start process " << _app_path.toStdString() << "\n";
    TRACE_LOG_PRINT_EX2(ss1);
    QFileInfo qfi(_app_path);
    if (qfi.exists())
    {
        QProcess p;
        configure_process_launch(p, working_dir, _app_path, arguments);
        p.start();
        p.waitForStarted();
        return true;
    }
    else {
        std::stringstream ss;
        ss << "*****************Failed to locate executable. @" << _app_path.toStdString() << "\n";
        TRACE_LOG_PRINT_EX2(ss);
        return false;
    }
}

#ifdef Q_OS_WIN32

#elif defined(Q_OS_LINUX)
int find_pid_by_name( const char* ProcName,const QString &groupname, int* foundpid)
{
    DIR             *dir;
    struct dirent   *d;
    int             pid, i;
    char            *s;
    int pnlen;

    i = 0;
    foundpid[0] = 0;
    pnlen = strlen(ProcName);

    /* Open the /proc directory. */
    dir = opendir("/proc");
    if (!dir)
    {
        printf("cannot open /proc");
        return -1;
    }

    /* Walk through the directory. */
    while ((d = readdir(dir)) != NULL) {

        char exe [PATH_MAX+1];
        char path[PATH_MAX+1];
        char cmdline[PATH_MAX + 1];
        int len;
        int namelen;

        /* See if this is a process */
        if ((pid = atoi(d->d_name)) == 0)       continue;

        snprintf(exe, sizeof(exe), "/proc/%s/exe", d->d_name);
        if ((len = readlink(exe, path, PATH_MAX)) < 0)
            continue;
        path[len] = '\0';

        /* Get the command line */
        snprintf(cmdline, sizeof(cmdline), "/proc/%s/cmdline", d->d_name);
        if(!process_cmdline_contains_group(QString::fromLocal8Bit(cmdline), groupname))
        {
            continue;
        }


        /* Find ProcName */
        s = strrchr(path, '/');
        if(s == NULL) continue;
        s++;

        /* we don't need small name len */
        namelen = strlen(s);
        if(namelen < pnlen)     continue;

        if(!strncmp(ProcName, s, pnlen)) {
            /* to avoid subname like search proc tao but proc taolinke matched */
            if(s[pnlen] == ' ' || s[pnlen] == '\0') {
                foundpid[i] = pid;
                i++;
            }
        }
    }

    foundpid[i] = 0;
    closedir(dir);
    return  0;
}
#endif

bool RunningModeConfig::is_process_running(const QString& exename) const
{
#ifdef Q_OS_WIN32
    Q_UNUSED(exename)
    return false;
#elif defined(Q_OS_LINUX)
    int pids_t[128];
    if(find_pid_by_name(exename.toStdString().c_str(), SettingsConfig::getInstance().groupname(), pids_t) != 0)
    {
        return false;
    }
    return pids_t[0] != 0;
#else
    Q_UNUSED(exename)
    return false;
#endif
}

void RunningModeConfig::kill_process(const QString& exename)
{

#ifdef Q_OS_WIN32
    QString _exename = exename+".exe";
    std::stringstream ss;
    ss << "***************** Process terminated successfully "<< exename.toStdString() << "\n";
    TRACE_LOG_PRINT_EX2(ss);
    ProcessHelper::KillProcess(_exename.toStdWString(),SettingsConfig::getInstance().groupname().toStdWString(), 0);
#elif defined(Q_OS_LINUX)
#if 0
//     // 构造 pkill 命令字符串
//     std::string command = "pkill ";
// //    std::string command = "killall ";
//     command += exename.toStdString();

//     // 执行 pkill 命令
//     int result = system(command.c_str());
//     // 检查命令执行结果
//     if (result == 0) {
//         // 命令执行成功
//         std::cout << "Process " << exename.toStdString() << " terminated successfully." << std::endl;
//     } else {
//         // 命令执行失败
//         std::cerr << "Failed to terminate process " << exename.toStdString() << "." << std::endl;
//     }
#else
    int i, rv, pids_t[128];
    rv = find_pid_by_name( exename.toStdString().c_str(),SettingsConfig::getInstance().groupname(), pids_t);
    if(!rv)
    {
        for(i=0; pids_t[i] != 0; i++)
        {
            printf("%d\n", pids_t[i]);
            pid_t pid =pids_t[i];
            int result = kill(pid, SIGKILL); // 发送 SIGKILL 信号强制终止进程

            std::stringstream ss;
            if (result == 0)
            {
                ss << "***************** Process terminated successfully."<< exename.toStdString() << pid << "\n";
            }
            else
            {
                ss << "***************** Failed to terminate process."<< exename.toStdString() << pid << "\n";
            }
            TRACE_LOG_PRINT_EX2(ss);
        }
    }
#endif
#endif
}

QJsonDocument RunningModeConfig::read_json_file(QIODevice *file)
{
    QByteArray qba = file->readAll();
    QJsonParseError error;
    QJsonDocument document = QJsonDocument::fromJson(qba, &error);
    if (error.error != QJsonParseError::NoError)
    {
        int char_offset = error.offset;
        QByteArray qba_left = qba.left(char_offset);
    }
    return document;
}

QJsonDocument RunningModeConfig::read_json_file(const QString &path)
{
    QFile file(path);
    if (!QFileInfo(path).exists()) {
    }
    if (!file.open(QIODevice::ReadOnly))
    {
    }
    QJsonDocument doc = read_json_file(&file);
    file.close();
    return doc;
}

QJsonObject RunningModeConfig::read_json_file_object(const QString &path)
{
    QJsonDocument doc = read_json_file(path);
    if (!doc.isObject())
    {
    }
    return doc.object();
}

void RunningModeConfig::write_json_file_object(const QString& path, const QJsonObject& obj)
{
    QJsonDocument doc;
    doc.setObject(obj);
    QFile file(path);
    if (file.open(QFile::WriteOnly))
    {
        file.write(doc.toJson());
        file.flush();
    }
}

QString RunningModeConfig::json_object_to_string(QJsonObject qjo, bool compact)
{
    QJsonDocument doc(qjo);
    if (compact) {
        return QString(doc.toJson(QJsonDocument::Compact));
    }
    else {
        return QString(doc.toJson(QJsonDocument::Indented));
    }
}

QJsonObject RunningModeConfig::string_to_json_object(QString in)
{
    QJsonObject obj;
    QJsonDocument doc = QJsonDocument::fromJson(in.toUtf8());

    // check validity of the document
    if (!doc.isNull())
    {
        if (doc.isObject())
        {
            obj = doc.object();
        }
        else
        {
            return obj;
        }
    }
    else
    {
        return obj;
    }
    return obj;
}


}
