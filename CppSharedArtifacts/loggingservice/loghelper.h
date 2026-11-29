/*
 * @Author: lj 765030749@qq.com
 * @Date: 2024-04-10 20:27:25
 * @LastEditors: lj 765030749@qq.com
 * @LastEditTime: 2024-04-17 23:35:42
 * @FilePath: \gaeactor-displayh:\work\gaeactor-builder\WorkProject_20240402001152\gaeactor\loggingservice\loghelper.h
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#ifndef LOGGINGSERVICE_LOGHELPER_H
#define LOGGINGSERVICE_LOGHELPER_H
#include <QThread>

#include "loggingservice_global.h"
#include <sstream>
//#define ENABLE_TRACE_LOG
//#define ENABLE_TRACE_LOG_LEVEL_1

//#define ENABLE_TRACE_LOG_LEVEL_UNNORMAL

//#define ENABLE_TRACE_LOG_LEVEL_EVENT_DETECT

//#define ENABLE_TRACE_LOG_LEVEL_STEP

//#define ENABLE_TRACE_LOG_LEVEL_STEP_UPDATE

//#define ENABLE_TRACE_LOG_LEVEL_POI_RES

#define TRACE_LOG_PRINT_EX(TRACE_CONTEXT) {log_service::LogHelper::instance()->traceLog(__LINE__,__FUNCTION__,TRACE_CONTEXT);}

#define TRACE_LOG_PRINT_EX2(TRACE_CONTEXT) {log_service::LogHelper::instance()->traceLog(__LINE__,__FUNCTION__,TRACE_CONTEXT);}

#define LOG_PRINT_STR_EX(TRACE_CONTEXT) {log_service::LogHelper::instance()->printLog(__LINE__,__FUNCTION__,TRACE_CONTEXT);}

namespace log_service
{
class LOGGINGSERVICE_EXPORT LogHelper
{
public:
    static LogHelper *instance(const QString& moduleName ="common");

    // Kernel settings
    static void easyLoggingInital(std::string logFileName);
    static void rolloutHandler(const char* filename, std::size_t);

    void initLog(const QString& moduleName ="common");


    void printLog(int nLine,const QString &functionName, const QString& traceStr);


    void traceLog(int nLine,const QString &functionName, const char *format, ...);

    void traceLog(int nLine,const QString &functionName,std::stringstream &ss);

private:
    LogHelper();
    bool m_binit = false;

};

}   // End of `log_service`


#endif // LOGHELPER_H
