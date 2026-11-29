#ifndef CRASHHELPER_H
#define CRASHHELPER_H
#include <QTextStream>
#include <QDateTime>
#include <QFile>
#include <QDir>
#include "crashservice_global.h"


namespace google_breakpad {
class ExceptionHandler;
}

namespace gaeactor_dump {
class CRASHSERVICE_EXPORT CrashDumpHelper
{
public:
    static void setDump(QString filename = "common", bool bWriteToDumpFile = false);

private:
    CrashDumpHelper();
    ~CrashDumpHelper();

    static void TraceStack(QString crashFilePath);
#if defined (Q_OS_WIN)
private:
    static google_breakpad::ExceptionHandler *m_pExceptionHandler;
#elif defined (Q_OS_LINUX)
private:
//    static google_breakpad::ExceptionHandler *m_pExceptionHandler;
#endif
    public:
        const static int MaxNameLen = 256;
        static QString _fileName;
        static bool bWriteDumpFile;
};
}
#endif // CRASHHELPER_H
