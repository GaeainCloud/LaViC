#include "src/OriginalDateTime.h"
#include <ctime>
#include <chrono>
#ifdef _MSC_VER
// 使用timeBeginPeriod、timeEndPeriod所需要依赖的头文件和库
#include <Windows.h>
#include <MMSystem.h>
#pragma comment(lib, "winmm.lib")
#else
#include <sys/time.h>
#include <thread>
#endif
#define EPOCHFILETIME   (116444736000000000ULL)

#define DATETIME_STR_LEN (18)

#ifdef _MSC_VER //Windows 下定义
//Windows 下有此函数，无需重复定义
#else //Linux 下定义
    //获得本次开机以来毫秒数
    inline unsigned long GetTickCount(void)
    {
    unsigned long lRet=0;
    struct timeval tv;
    gettimeofday(&tv,nullptr);
    lRet=tv.tv_usec/1000;
    return lRet;
    }
#endif
namespace stdutils {
tagDateTime::tagDateTime()
{

}

tagDateTime::tagDateTime(const std::tm& t)
{
    year =  t.tm_year + 1900;
    month = t.tm_mon + 1;
    day = t.tm_mday;
    hour = t.tm_hour;
    minute = t.tm_min;
    second = t.tm_sec;
    msecond = 0;
}

std::tm tagDateTime::toTm()
{
    tm tm_;
    tm_.tm_year = year - 1900;                 // 年，由于tm结构体存储的是从1900年开始的时间，所以tm_year为int临时变量减去1900。
    tm_.tm_mon = month - 1;                    // 月，由于tm结构体的月份存储范围为0-11，所以tm_mon为int临时变量减去1。
    tm_.tm_mday = day;                         // 日。
    tm_.tm_hour = hour;                        // 时。
    tm_.tm_min = minute;                       // 分。
    tm_.tm_sec = second;                       // 秒。
    tm_.tm_isdst = 0;                          // 非夏令时。
    return tm_;
}

time_t tagDateTime::totime_t()
{
    tm tm_ = toTm();
    time_t t_ = mktime(&tm_);                  // 将tm结构体转换成time_t格式。
    return t_*1000+msecond;
}

std::string tagDateTime::toString()
{
    char formatstr[DATETIME_STR_LEN]={0};
#ifdef _MSC_VER
    sprintf_s(formatstr, sizeof (char)*DATETIME_STR_LEN,"%04d%02d%02d%02d%02d%02d%03d",year,
            month,
            day,
            hour,
            minute,
            second,
            msecond);
#else
    sprintf(formatstr,"%04d%02d%02d%02d%02d%02d%03d",year,
            month,
            day,
            hour,
            minute,
            second,
            msecond);
#endif
    return std::string(formatstr);
}

void tagDateTime::fromStr(const std::string &timestr)
{
#ifdef _MSC_VER
    sscanf_s(timestr.c_str(), "%04d%02d%02d%02d%02d%02d%03d", &year,
             &month,
             &day,
             &hour,
             &minute,
             &second,
             &msecond);
#else
    sscanf(timestr.c_str(), "%04d%02d%02d%02d%02d%02d%03d", &year,
             &month,
             &day,
             &hour,
             &minute,
             &second,
             &msecond);
#endif

}

OriDateTime::OriDateTime()
{
    tagDateTime utc = getDateTimeUtc();
    tagDateTime local = getDateTimeLocal();
    m_utcoffsetmillseconds = (local.hour-utc.hour)*60*60*1000;
}

OriDateTime::~OriDateTime()
{

}

void OriDateTime::sleep(unsigned long dwMilliseconds)
{
#ifdef _MSC_VER
    if(dwMilliseconds < 16)
    {
        timeBeginPeriod(1);  // 设置精度为1毫秒
        ::Sleep(dwMilliseconds);          // 当前线程挂起一毫秒
        timeEndPeriod(1);    // 结束精度设置
    }
    else
    {
        ::Sleep(dwMilliseconds);          // 当前线程挂起一毫秒
    }
#else
    std::this_thread::sleep_for(std::chrono::milliseconds(dwMilliseconds));
#endif
}

tagDateTime OriDateTime::getDateTimeUtc()
{
    time_t seconds_number = time(nullptr);
    tm t;   //tm结构指针
#ifdef _MSC_VER
    gmtime_s(&t, &seconds_number);
#else
    gmtime_r(&seconds_number,&t);
#endif
    return tagDateTime(t);
}

tagDateTime OriDateTime::getDateTimeLocal()
{
    time_t seconds_number = time(nullptr);
    tm t;   //tm结构指针
#ifdef _MSC_VER
    localtime_s(&t, &seconds_number);
#else
    localtime_r(&seconds_number,&t);
#endif
    return tagDateTime(t);
}

tagDateTime OriDateTime::getDatetime() const
{
    return m_datetime;
}

tagDateTime OriDateTime::fromStr(const std::string &timestr)
{
    tagDateTime datetime;
    datetime.fromStr(timestr);
    m_currentDateTime = datetime.totime_t();
    return datetime;
}

std::string OriDateTime::toString()
{
    tagDateTime time = getDateTimeUtcTimestamp(m_currentDateTime);
    return time.toString();
}

std::string OriDateTime::currentDateTimeTimestamptoString()
{
    int64_t currentDateTime;
    currentDateTime = getCurrentUTCTimeStamp();
    tagDateTime time = getDateTimeUtcTimestamp(currentDateTime);
    return time.toString();
}

UINT64 OriDateTime::currentDateTimeTimestamp()
{
    m_currentDateTime = getCurrentUTCTimeStamp();
    m_datetime = getDateTimeUtcTimestamp(m_currentDateTime);
    return m_currentDateTime;
}

tagDateTime OriDateTime::setDateTime(UINT64 utctimestamp)
{
    m_currentDateTime = utctimestamp;
    m_datetime = getDateTimeUtcTimestamp(m_currentDateTime);
    return m_datetime;
}

UINT64 OriDateTime::getCurrentUTCTimeStamp()
{
#if 0
    std::chrono::time_point<std::chrono::system_clock, std::chrono::milliseconds> tp = std::chrono::time_point_cast<std::chrono::milliseconds>(std::chrono::system_clock::now());
    auto tmp = std::chrono::duration_cast<std::chrono::milliseconds>(tp.time_since_epoch());
    return tmp.count();
#else
    return getCurrentUTCTimeStampMSecs();
#endif
    // return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

UINT64 OriDateTime::getCurrentLocalTimeStamp()
{
    int64_t utctimestamp = OriDateTime::getCurrentUTCTimeStamp();

    tagDateTime utc = getDateTimeUtc();

    tagDateTime local = getDateTimeLocal();

    return utctimestamp+(local.hour-utc.hour)*60*60*1000;
}


tagDateTime OriDateTime::currentDateTime()
{
    int64_t currentDateTime = getCurrentUTCTimeStamp();
    return getDateTimeUtcTimestamp(currentDateTime);
}

// 获取系统的当前时间，单位微秒(us)
UINT64 OriDateTime::getCurrentUTCTimeStampMicros()
{
#ifdef _MSC_VER
// 从1601年1月1日0:0:0:000到1970年1月1日0:0:0:000的时间(单位100ns)
    FILETIME file_time;
    ULARGE_INTEGER large_integer;
    GetSystemTimeAsFileTime(&file_time);
    large_integer.LowPart = file_time.dwLowDateTime;
    large_integer.HighPart = file_time.dwHighDateTime;
    // 从1970年1月1日0:0:0:000到现在的微秒数(UTC时间)
    UINT64 windows_timestamp = large_integer.QuadPart - EPOCHFILETIME;
    UINT64 micros_timestamp = windows_timestamp / 10;
    return micros_timestamp;
#else
    timeval tv;
    gettimeofday(&tv, 0);
    return (int64_t)tv.tv_sec * 1000000 + (int64_t)tv.tv_usec;
#endif // __MSC_VER
}

UINT64 OriDateTime::getTodayMicrosStart()
{
#ifdef _MSC_VER
    SYSTEMTIME current_time;
    GetSystemTime(&current_time);
    // 设置当前时间的时、分、秒和毫秒为0
    current_time.wHour = 0;
    current_time.wMinute = 0;
    current_time.wSecond = 0;
    current_time.wMilliseconds = 0;
    FILETIME file_time;
    SystemTimeToFileTime(&current_time, &file_time);
    ULARGE_INTEGER large_integer;
    large_integer.LowPart = file_time.dwLowDateTime;
    large_integer.HighPart = file_time.dwHighDateTime;
    UINT64 windows_timestamp = large_integer.QuadPart - EPOCHFILETIME;
    UINT64 micros_timestamp = windows_timestamp / 10;
    return micros_timestamp;
#else
    auto now = std::chrono::system_clock::now();
    auto time_now = std::chrono::time_point_cast<std::chrono::microseconds>(now);
    auto midnight = std::chrono::time_point_cast<std::chrono::microseconds>(now - std::chrono::hours{24});
    return (time_now - midnight).count();
#endif
}

UINT64 OriDateTime::getTodayMSecsStart()
{
    return getTodayMicrosStart()/1000;
}


UINT64 OriDateTime::getCurrentUTCTimeStampMSecs()
{
#if 0
    std::chrono::time_point<std::chrono::system_clock, std::chrono::milliseconds> tp = std::chrono::time_point_cast<std::chrono::milliseconds>(std::chrono::system_clock::now());
    auto tmp = std::chrono::duration_cast<std::chrono::milliseconds>(tp.time_since_epoch());
    return tmp.count();
#else
    return getCurrentUTCTimeStampMicros()/1000;
#endif
}

tagDateTime OriDateTime::getDateTimeLocalTimestamp(UINT64 utctimestamp)
{
    auto milli = utctimestamp + m_utcoffsetmillseconds;
    auto mTime = std::chrono::milliseconds(milli);
    auto tp = std::chrono::time_point<std::chrono::system_clock, std::chrono::milliseconds>(mTime);
    auto tt = std::chrono::system_clock::to_time_t(tp);
    std::tm now;
#ifdef _MSC_VER
    gmtime_s(&now,&tt);
#else
    gmtime_r(&tt,&now);
#endif
//    localtime_s(&now,&tt);
    tagDateTime datetime(now);
    datetime.msecond = (UINT32)(milli %1000) ;
    return datetime;
}

tagDateTime OriDateTime::getDateTimeUtcTimestamp(int64_t utctimestamp)
{
    auto milli = utctimestamp;
    auto mTime = std::chrono::milliseconds(milli);
    auto tp = std::chrono::time_point<std::chrono::system_clock, std::chrono::milliseconds>(mTime);
    auto tt = std::chrono::system_clock::to_time_t(tp);
    std::tm now;
#ifdef _MSC_VER
    gmtime_s(&now,&tt);
#else
    gmtime_r(&tt,&now);
#endif
    tagDateTime datetime(now);
    datetime.msecond = (UINT32)(milli %1000) ;
    return datetime;
}


//LONGLONG difftime(){
//    auto beginTime = std::chrono::high_resolution_clock::now();
//    auto endTime = std::chrono::high_resolution_clock::now();
//    auto elapsedTime = std::chrono::duration_cast<std::chrono::microseconds>(endTime-beginTime);

//    double programTimes = (double) elapsedTime.count(); //programTimes：20000
//}


//int countTimeConsume()
//{
//    std::chrono::high_resolution_clock::time_point t1 = std::chrono::high_resolution_clock::now();

//    std::cout << "printing out 1000 stars...\n";
//    for (int i = 0; i < 1000; ++i)
//        std::cout << "*";
//    std::cout << std::endl;

//    std::chrono::high_resolution_clock::time_point t2 = std::chrono::high_resolution_clock::now();

//    std::chrono::duration<double, std::milli> time_span = t2 - t1;

//    std::cout << "It took me " << time_span.count() << " milliseconds.";
//    std::cout << std::endl;

//    return 0;
//}
}


