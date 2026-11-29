#include "loghelper.h"
#include <QCoreApplication>
#include <QDir>
#include "easylogging++.h"

#include "easy/profiler.h"
INITIALIZE_EASYLOGGINGPP
namespace log_service
{

#define TRACE_DEBUG(_line,_funcname,DEBUG_INFO)  (LOG(INFO)<<_line<<" | "<<_funcname<<" | "<<DEBUG_INFO)

LogHelper *LogHelper::instance(const QString &moduleName)
{
    static auto inst = new LogHelper();
    if(!inst->m_binit)
    {
        inst->m_binit = true;
        inst->initLog(moduleName);
    }
    return inst;
}
void LogHelper::easyLoggingInital(std::string logFileName)
{
    el::Configurations defaultConf;
    defaultConf.setToDefault();
    //必须设置标记 LoggingFlag::StrictLogFileSizeCheck
    //否则,配置文件中MAX_LOG_FILE_SIZE = 1048576不生效
    el::Loggers::addFlag(el::LoggingFlag::StrictLogFileSizeCheck);
    //设置最大文件大小
//    defaultConf.setGlobally(el::ConfigurationType::MaxLogFileSize, "2097152");
    uint64_t max_size = 500*1024*1024;
    defaultConf.setGlobally(el::ConfigurationType::MaxLogFileSize, QString::number(max_size).toStdString());

    //是否写入文件
    defaultConf.setGlobally(el::ConfigurationType::ToFile, "true");
    defaultConf.setGlobally(el::ConfigurationType::Filename, logFileName);
    //是否输出控制台
    defaultConf.setGlobally(el::ConfigurationType::ToStandardOutput, "true");
    //defaultConf.set(el::Level::Info, el::ConfigurationType::ToStandardOutput, "true");
    /// 重新设置INFO级别的配置项FORMAT的值
    defaultConf.set(el::Level::Info,el::ConfigurationType::Format, "[%datetime] | %msg");
    //设置配置文件
    //el::Loggers::reconfigureLogger("default", defaultConf);
    el::Loggers::reconfigureAllLoggers(defaultConf);

    /// 防止Fatal级别日志中断程序
    el::Loggers::addFlag(el::LoggingFlag::DisableApplicationAbortOnFatalLog);

    // 移除终端输出标志
    el::Loggers::reconfigureAllLoggers(el::ConfigurationType::Enabled, "false");
    el::Loggers::reconfigureAllLoggers(el::ConfigurationType::ToStandardOutput, "false");

    /// 选择划分级别的日志
    el::Loggers::addFlag(el::LoggingFlag::HierarchicalLogging);

    /// 设置级别门阀值，修改参数可以控制日志输出
    el::Loggers::setLoggingLevel(el::Level::Global);

    el::Helpers::installPreRollOutCallback(rolloutHandler);
}

void LogHelper::rolloutHandler(const char *filename, size_t)
{
    /// 备份日志
//    std::stringstream ss;
//    auto r = QDate::currentDate();
//    ss << "move " << filename << " ./log_backup_" << r.toString("yyyyMMdd").toStdString() << ".txt";
//    system(ss.str().c_str());
}


LogHelper::LogHelper()
{
}

void LogHelper::initLog(const QString &moduleName)
{
    QString strName = QCoreApplication::applicationDirPath() + "/logs/";
    QDir dir(strName);
    if(!dir.exists())
    {
        dir.mkpath(strName);
    }
    QDateTime dateTime = QDateTime::currentDateTime();
//    QString fileName = QString("%1BirthLake_log_%2.txt").arg(strName).arg(dateTime.toString("yyyyMMddhhmmsszzz"));
//    QString fileName = QString("%1%2_log_%3.txt").arg(strName).arg(moduleName).arg(dateTime.toString("yyyyMMdd"));
    QString fileName = QString("%1%2_log.txt").arg(strName).arg(moduleName);
    easyLoggingInital(fileName.toStdString());
}


void LogHelper::printLog(int nLine, const QString &functionName, const QString &traceStr)
{
    TRACE_DEBUG(nLine,functionName,qApp ->applicationName()+" "+traceStr);
}

void LogHelper::traceLog(int nLine, const QString &functionName, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    LOG(TRACE) << functionName.toStdString() << " (Line: " << nLine << ") - " << buffer;
    LOG(TRACE)<<nLine<<" | "<<functionName<<" | "<<buffer;
    LOG(INFO)<<nLine<<" | "<<functionName<<" | "<<buffer;

}

void LogHelper::traceLog(int nLine, const QString &functionName, std::stringstream &ss)
{
    EASY_FUNCTION(profiler::colors::Yellow)
//    LOG(INFO)<<nLine<<" | "<<functionName<<" | "<<ss.str();
    LOG(INFO)<<" | "<<ss.str();
}
}   // End of `birthlake`
