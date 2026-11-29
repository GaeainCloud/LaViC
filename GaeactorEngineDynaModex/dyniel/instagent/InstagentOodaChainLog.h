#ifndef INSTAGENT_OODA_CHAIN_LOG_H
#define INSTAGENT_OODA_CHAIN_LOG_H

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QMutexLocker>
#include <QTextStream>
#include <QString>

#include <cstdlib>
#include <unistd.h>

namespace iagnt {
namespace debug {

inline bool lavic_env_enabled(const char* name)
{
    const char* value = std::getenv(name);
    return value && value[0] != '\0' && !(value[0] == '0' && value[1] == '\0');
}

inline bool lavic_ooda_chain_log_enabled()
{
    const char* disabled = std::getenv("LAVIC_OODA_CHAIN_DISABLED");
    if(disabled && disabled[0] != '\0' && !(disabled[0] == '0' && disabled[1] == '\0'))
    {
        return false;
    }
    return lavic_env_enabled("LAVIC_OODA_CHAIN_FILE_LOG")
        || lavic_env_enabled("LAVIC_DEBUG_OODA_CHAIN")
        || lavic_env_enabled("LAVIC_DEBUG_COVERAGE_ECHO");
}

inline QString lavic_ooda_chain_log_path()
{
    const char* configured = std::getenv("LAVIC_OODA_CHAIN_LOG_FILE");
    if(configured && configured[0] != '\0')
    {
        return QString::fromLocal8Bit(configured);
    }
    const char* log_dir = std::getenv("GAEACTOR_LOG_DIR");
    if(log_dir && log_dir[0] != '\0')
    {
        return QDir(QString::fromLocal8Bit(log_dir)).filePath(QStringLiteral("lavic_ooda_chain.log"));
    }
    return QStringLiteral("lavic_ooda_chain.log");
}

inline void append_lavic_ooda_chain_log(const QString& stage, const QString& detail)
{
    if(!lavic_ooda_chain_log_enabled())
    {
        return;
    }

    static QMutex log_mutex;
    QMutexLocker locker(&log_mutex);

    const QString path = lavic_ooda_chain_log_path();
    const QFileInfo file_info(path);
    if(!file_info.absolutePath().isEmpty())
    {
        QDir().mkpath(file_info.absolutePath());
    }

    QFile file(path);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    {
        return;
    }

    QTextStream stream(&file);
    const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
    stream << now_ms
           << " pid=" << static_cast<qulonglong>(getpid())
           << " [lavic_ooda_chain] stage=" << stage
           << " " << detail
           << " utc_ms=" << now_ms << "\n";
    if(lavic_env_enabled("LAVIC_OODA_CHAIN_FLUSH_EACH_LINE"))
    {
        stream.flush();
        file.flush();
    }
}

} // namespace debug
} // namespace iagnt

#endif // INSTAGENT_OODA_CHAIN_LOG_H
