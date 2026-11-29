#include "snowflake.h"

#if 0
#include <iostream>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>

#define MAX_NEXT 0b1111111111111111L
#define OFFSET 946656000L

using namespace std;

SnowFlake::SnowFlake()
{
    m_offset = 0;
    m_last = 0;
    m_shareid = getServerIdAsLong();
    m_shareid &= 0x1f;
}

SnowFlake::~SnowFlake()
{

}

int64 SnowFlake::getServerIdAsLong()
{
    struct hostent *host = NULL;
    char name[256];
    char szIp[32];
    int64 lIp;
    const char *ret = NULL;

    gethostname(name, sizeof(name));

    host = gethostbyname(name);

    ret = inet_ntop(host->h_addrtype, host->h_addr_list[0], szIp, sizeof(szIp));

    if(ret == NULL)
    {
        cout << "hostname transform to ip failed" << endl;

        return -1;
    }

    lIp = htonl(inet_addr(szIp));

    return lIp;
}

int64 SnowFlake::getNextId(int64 epoch)
{
    int64 next;

    if(epoch < m_last)
    {
        cout << "clock is back: " << epoch << " from previous: " << m_last << endl;

        epoch = m_last;
    }

    if(m_last != epoch)
    {
        m_last = epoch;
        m_offset = 0;
    }

    m_offset++;

    next = m_offset & MAX_NEXT;

    if(next == 0)
    {
        cout << "maximum id reached in 1 second in epoch: " << endl;

        return getNextId(epoch+1);
    }

    return generateId(epoch, next, m_shareid);
}

int64 SnowFlake::generateId(int64 epoch, int64 next, int64 shareid)
{
    return ((epoch-OFFSET) << 21 | (next << 5) | shareid);
}
#else
#include <chrono>
#include <exception>
#include <sstream>


Snowflake::Snowflake(void)
{
    m_HostId = 0;
    m_WorkerId = 0;
    sequence = 0;
    lastTimestamp = 0;
}

Snowflake::~Snowflake(void)
{
}

UInt64 Snowflake::GetTimeStamp()
{
    auto t = std::chrono::time_point_cast<std::chrono::milliseconds>(std::chrono::high_resolution_clock::now());
    return t.time_since_epoch().count();
}

UInt64 Snowflake::tilNextMillis(UInt64 lastTimestamp)
{
    UInt64 timestamp = GetTimeStamp();
    while (timestamp <= lastTimestamp) {
        timestamp = GetTimeStamp();
    }
    return timestamp;
}

UInt64 Snowflake::GetDistributedId()
{
#ifndef SNOWFLAKE_ID_WORKER_NO_LOCK
    std::unique_lock<std::mutex> lock{ mutex };
    AtomicUInt64 timestamp{ 0 };
#else
    static AtomicUInt64 timestamp{ 0 };
#endif

    timestamp = GetTimeStamp();
    // 如果当前时间小于上一次ID生成的时间戳,说明系统时钟回退过这个时候应当抛出异常
    if (timestamp < lastTimestamp) {
        std::ostringstream s;
        s << "clock moved backwards.  Refusing to generate id for " << lastTimestamp - timestamp << " milliseconds";
        throw std::exception(std::runtime_error(s.str()));
    }

    if (lastTimestamp == timestamp) {
        // 如果是同一时间生成的，则进行毫秒内序列
        sequence = (sequence + 1) & sequenceMask;
        if (0 == sequence) {
            // 毫秒内序列溢出, 阻塞到下一个毫秒,获得新的时间戳
            timestamp = tilNextMillis(lastTimestamp);
        }
    }
    else {
        sequence = 0;
    }

#ifndef SNOWFLAKE_ID_WORKER_NO_LOCK
    lastTimestamp = timestamp;
#else
    lastTimestamp = timestamp.load();
#endif

    // 移位并通过或运算拼到一起组成64位的ID
    return ((timestamp - twepoch) << timestampLeftShift)
           | (m_HostId << hostIdShift)
           | (m_WorkerId << workerIdShift)
           | sequence;
}
#endif
