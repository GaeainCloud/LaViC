#include "crashhelper.h"


#if defined (Q_OS_WIN)
#include <process.h>
#include <winsock2.h>
#include <Windows.h>
#include "DbgHelp.h"
#include "tchar.h"
#include "client/windows/handler/exception_handler.h"
#pragma comment(lib, "dbghelp.lib")
#elif defined (Q_OS_LINUX)
//#include "client/linux/handler/exception_handler.h"
//#include "client/linux/handler/minidump_descriptor.h"
#endif

#include <QCoreApplication>
namespace gaeactor_dump {

QString CrashDumpHelper::_fileName;
bool CrashDumpHelper::bWriteDumpFile = false;
#if defined (Q_OS_WIN)

google_breakpad::ExceptionHandler* CrashDumpHelper::m_pExceptionHandler = nullptr;
MINIDUMP_TYPE minidumptype = static_cast<MINIDUMP_TYPE>(MiniDumpWithFullMemory |
                                                        MiniDumpWithHandleData |
                                                        MiniDumpWithThreadInfo |
                                                        MiniDumpWithProcessThreadData |
                                                        MiniDumpWithFullMemoryInfo |
                                                        MiniDumpWithUnloadedModules |
                                                        MiniDumpWithFullAuxiliaryState |
                                                        MiniDumpIgnoreInaccessibleMemory |
                                                        MiniDumpWithTokenInformation);



void TraceStack(QString crashFilePath)
{
    QFile file(crashFilePath);
    if(!file.open(QIODevice::ReadWrite))
    {
        return;
    }
    QTextStream stream(&file);
    static const int MAX_STACK_FRAMES = 20;
    void *pStack[MAX_STACK_FRAMES];
    HANDLE process = GetCurrentProcess();
    SymInitialize(process, NULL, TRUE);
    WORD frames = CaptureStackBackTrace(0, MAX_STACK_FRAMES, pStack, NULL);

    stream << "stack traceback: " << Qt::endl;
    for (WORD i = 0; i < frames; ++i) {
        DWORD64 address = (DWORD64)(pStack[i]);
        DWORD64 displacementSym = 0;
        char buffer[sizeof(SYMBOL_INFO) + MAX_SYM_NAME * sizeof(TCHAR)];
        PSYMBOL_INFO pSymbol = (PSYMBOL_INFO)buffer;
        pSymbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        pSymbol->MaxNameLen = MAX_SYM_NAME;

        DWORD displacementLine = 0;
        IMAGEHLP_LINE64 line;
        //SymSetOptions(SYMOPT_LOAD_LINES);
        line.SizeOfStruct = sizeof(IMAGEHLP_LINE64);

        if (SymFromAddr(process, address, &displacementSym, pSymbol)
            && SymGetLineFromAddr64(process, address, &displacementLine, &line)) {
            stream << "\t" << pSymbol->Name << " file: " << line.FileName << " line: " << line.LineNumber/*<< QString::number(pSymbol->Address,16)*/<< Qt::endl;
        }
        else {
            stream << "\terror: " << GetLastError() << Qt::endl;
        }
    }
    file.close();
    return ;
}

long ExceptionCrashHandler(EXCEPTION_POINTERS * pExceptionInfo)
{
    auto dumpPath =QCoreApplication::applicationDirPath()+"/appdump/";
    QDir dir(dumpPath);
    if(!dir.exists())
    {
        dir.mkpath(dumpPath);
    }
    // 创建Dump文件 和堆栈信息文件
    QString dumpfilePath = dumpPath+CrashDumpHelper::_fileName+QDateTime::currentDateTime().toString("yyyy-MM-dd-HH-mm-ss")+".dmp";
    QString dumptextPath = dumpPath+CrashDumpHelper::_fileName+QDateTime::currentDateTime().toString("yyyy-MM-dd-HH-mm-ss")+".text";

    TraceStack(dumptextPath);
    if(CrashDumpHelper::bWriteDumpFile)
    {
        HANDLE hFile = CreateFile( dumpfilePath.toStdWString().c_str(),GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);  //创建dmp文件
        MINIDUMP_EXCEPTION_INFORMATION stExceptionParam;
        stExceptionParam.ThreadId    = GetCurrentThreadId();
        stExceptionParam.ExceptionPointers = pExceptionInfo;
        stExceptionParam.ClientPointers    = FALSE;
        MiniDumpWriteDump(GetCurrentProcess(),GetCurrentProcessId(),hFile,minidumptype,&stExceptionParam,NULL,NULL);  //写dmp文件
        CloseHandle(hFile);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}
#elif defined (Q_OS_LINUX)
long ExceptionCrashHandler(void *)
{
    ///TODO:Linux
    return 0;
}
#endif

CrashDumpHelper::CrashDumpHelper()
{

}

CrashDumpHelper::~CrashDumpHelper()
{
#if defined (Q_OS_WIN)
    if (m_pExceptionHandler != nullptr)
    {
        delete m_pExceptionHandler;
        m_pExceptionHandler = nullptr;
    }
#endif
}
#if defined (Q_OS_WIN)
bool callback(const wchar_t *dump_path, const wchar_t *id,
              void *context, EXCEPTION_POINTERS *exinfo,
              MDRawAssertionInfo *assertion,
              bool succeeded)
{
    if(assertion == nullptr)
    {
        return false;
    }
    QFile file("D:/dump.txt");
    file.open(QIODevice::WriteOnly | QIODevice::Text);
    QString dumpInfo = QString("expression: %1,\nfunction: %2,\nfile: %3,\nline: %4,\ntype: %5").arg(assertion->expression)
                           .arg(assertion->function)
                           .arg(assertion->file)
                           .arg(assertion->line)
                           .arg(assertion->type);
    file.write("hahahaha\n");
    file.write(dumpInfo.toUtf8());
    file.close();

    if (succeeded)
    {
//        SERVICE_LOG_DEBUG("dump succeed, guid: " + QString::fromWCharArray(id));
        printf("dump guid is %ws\n", id);
    }
    else
    {
//        SERVICE_LOG_DEBUG("dump failed.");
    }
    //    system("pause");
    return succeeded;
}
#elif defined (Q_OS_LINUX)
bool filterCallback(void* context)
{
    return true;
}
//bool minidumpCallback(const google_breakpad::MinidumpDescriptor& descriptor,
//                      void* context,
//                      bool succeeded)
//{
//    return true;
//}
#endif




void CrashDumpHelper::setDump(QString filename, bool bWriteToDumpFile)
{
    _fileName = filename;
    bWriteDumpFile = bWriteToDumpFile;
#if defined (Q_OS_WIN)
    // 使用windows dump
    ::SetUnhandledExceptionFilter((LPTOP_LEVEL_EXCEPTION_FILTER)ExceptionCrashHandler);
#elif defined (Q_OS_LINUX)
    ///TODO:Linux
#endif


    // 使用谷歌dump
    QString dumpPath = QCoreApplication::applicationDirPath() + "/appdump/" + filename + "/";
    QDir dir(dumpPath);
    if (dir.exists() == false)
    {
        dir.mkdir(dumpPath);
    }

#if defined (Q_OS_WIN)
    if (m_pExceptionHandler == nullptr)
    {
        m_pExceptionHandler = new google_breakpad::ExceptionHandler(dumpPath.toStdWString(),
                                                                    NULL,
                                                                    callback,
                                                                    (void*)NULL,
                                                                    google_breakpad::ExceptionHandler::HANDLER_ALL,
                                                                    minidumptype,
                                                                    (const wchar_t*)NULL,
                                                                    (const google_breakpad::CustomClientInfo*)NULL);
    }
#elif defined (Q_OS_LINUX)
//    if (m_pExceptionHandler == nullptr)
//    {
//        google_breakpad::MinidumpDescriptor descriptor;
//        m_pExceptionHandler = new google_breakpad::ExceptionHandler(descriptor,
//                                                                    filterCallback,
//                                                                    minidumpCallback,
//                                                                    NULL,
//                                                                    false,
//                                                                    0);
//}
#endif
}



}
