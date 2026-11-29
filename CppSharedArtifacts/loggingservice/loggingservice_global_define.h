#ifndef LOGGINGSERVICE_GLOBAL_DEFINE_H
#define LOGGINGSERVICE_GLOBAL_DEFINE_H

#include <QCoreApplication>
#include "loghelper.h"
// build module name
#ifdef WIN32
#define __MODULENAME__ (log_service::LoggingService::getInstance()->getModuleName())
#define __MODULENAME_SIMPLE__ (strrchr(__MODULENAME__.toStdString().c_str(), '\\') ? strrchr(__MODULENAME__.toStdString().c_str(), '\\') + 1 : __MODULENAME__.toStdString().c_str())
#else
#define __MODULENAME__ ("[n|a]")
#define __MODULENAME_SIMPLE__ ("[n|a]")
#endif

// build file name
#ifdef WIN32
#define __FILENAME__ (strrchr(__FILE__, '\\') ? strrchr(__FILE__, '\\') + 1 : __FILE__)
#else
#define __FILENAME__ (strrchr(__FILE__, '/') ? strrchr(__FILE__, '/') + 1 : __FILE__)
#endif

// build function name
#define __FUNCTIONNAME__ (strrchr(__FUNCTION__, ':') ? strrchr(__FUNCTION__, ':') + 1 : __FUNCTION__)

# if 0
#define SERVICE_LOG_DEBUG(x) (strstr(__MODULENAME_SIMPLE__, "exe") ? \
                               log_service::LoggingService::getInstance()->logDebug(__MODULENAME_SIMPLE__, \
                                                                                    __FILENAME__, \
                                                                                    __LINE__, \
                                                                                    __FUNCTIONNAME__, \
                                                                                    x) : \
                               log_service::LoggingService::getInstance()->logDebug(qApp->applicationName() + ".exe", \
                                                                                    __MODULENAME_SIMPLE__, \
                                                                                    __FILENAME__, \
                                                                                    __LINE__, \
                                                                                    __FUNCTIONNAME__, \
                                                                                    x))

#define SERVICE_LOG_INFO(x) \
//(strstr(__MODULENAME_SIMPLE__, "exe") ? \
//                               log_service::LoggingService::getInstance()->logInfo(__MODULENAME_SIMPLE__, \
//                                                                                   __FILENAME__, \
//                                                                                   __LINE__, \
//                                                                                   __FUNCTIONNAME__, \
//                                                                                   x) : \
//                               log_service::LoggingService::getInstance()->logInfo(qApp->applicationName() + ".exe", \
//                                                                                   __MODULENAME_SIMPLE__, \
//                                                                                   __FILENAME__, \
//                                                                                   __LINE__, \
//                                                                                   __FUNCTIONNAME__, \
//                                                                                   x))


#define SERVICE_LOG_ERROR(x) (strstr(__MODULENAME_SIMPLE__, "exe") ? \
                                log_service::LoggingService::getInstance()->logError(__MODULENAME_SIMPLE__, \
                                                                                     __FILENAME__, \
                                                                                     __LINE__, \
                                                                                     __FUNCTIONNAME__, \
                                                                                     x) : \
                                log_service::LoggingService::getInstance()->logError(qApp->applicationName() + ".exe", \
                                                                                     __MODULENAME_SIMPLE__, \
                                                                                     __FILENAME__, \
                                                                                     __LINE__, \
                                                                                     __FUNCTIONNAME__, \
                                                                                     x))

#define AOS_KERNEL_LOG_ERROR(x) (strstr(__MODULENAME_SIMPLE__, "exe") ? \
                                log_service::LoggingService::getInstanceForKernel()->logError(__MODULENAME_SIMPLE__, \
                                                                                     __FILENAME__, \
                                                                                     __LINE__, \
                                                                                     __FUNCTIONNAME__, \
                                                                                     x) : \
                                log_service::LoggingService::getInstanceForKernel()->logError(qApp->applicationName() + ".exe", \
                                                                                     __MODULENAME_SIMPLE__, \
                                                                                     __FILENAME__, \
                                                                                     __LINE__, \
                                                                                     __FUNCTIONNAME__, \
                                                                                     x))
#else
#define SERVICE_LOG_DEBUG(x) //LOG_PRINT_STR_EX(x)
#define SERVICE_LOG_INFO(x) //LOG_PRINT_STR_EX(x)
#define SERVICE_LOG_ERROR(x) //LOG_PRINT_STR_EX(x)
#define AOS_KERNEL_LOG_ERROR(x) LOG_PRINT_STR_EX(x)
#endif

#endif // LOGGINGSERVICE_GLOBAL_DEFINE_H
