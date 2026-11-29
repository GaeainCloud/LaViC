#ifndef ORIGINALDATETIME_H
#define ORIGINALDATETIME_H
#include <iostream>

#include "../base_define.h"
#include "../gaeactor_utils_global.h"
#include <time.h>
namespace stdutils
{
struct GAEACTOR_UTILS_EXPORT tagDateTime
{
    UINT32 year;
    UINT32 month;
    UINT32 day;
    UINT32 hour;
    UINT32 minute;
    UINT32 second;
    UINT32 msecond;
    tagDateTime();
    tagDateTime(const tm& t);
    tm toTm();
    time_t totime_t();
    std::string toString();
    void fromStr(const std::string &timestr);
};

typedef tagDateTime DATE_TIME;

class GAEACTOR_UTILS_EXPORT OriDateTime
{
public:
    OriDateTime();
    ~OriDateTime();
    static void sleep(unsigned long dwMilliseconds);
    tagDateTime fromStr(const std::string &timestr);
    std::string toString();
    UINT64 currentDateTimeTimestamp();
    static std::string currentDateTimeTimestamptoString();
    tagDateTime setDateTime(UINT64 utctimestamp);
    static UINT64 getCurrentUTCTimeStamp();
    static UINT64 getCurrentLocalTimeStamp();
    static tagDateTime currentDateTime();
    static UINT64 getCurrentUTCTimeStampMicros();
    static UINT64 getCurrentUTCTimeStampMSecs();
    static UINT64 getTodayMicrosStart();
    static UINT64 getTodayMSecsStart();
    tagDateTime getDateTimeLocalTimestamp(UINT64 utctimestamp);
    static tagDateTime getDateTimeUtcTimestamp(int64_t utctimestamp);
    tagDateTime getDatetime() const;
private:
    static tagDateTime getDateTimeUtc();
    static tagDateTime getDateTimeLocal();
private:
    UINT64 m_utcoffsetmillseconds;
    UINT64 m_currentDateTime;
    tagDateTime m_datetime;
};
}
#endif
