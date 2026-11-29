#include <map>
#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Windows.h>
#include "./pcomm.h"
#include "SerialManager.h"

/************************************************************************/
/* 串口                                                           */
/************************************************************************/
struct SerialInfo
{
    int m_baud;     //波特率
    int m_mode;     //模式
    int m_flowMode; //flow mode
    int refCount;   //引用计数
};

std::map<int, SerialInfo> m_mapPorts;

//打开串口
 const int  SerialOpen(const int port, const int baud, const int mode, const int flowMode)
{

    if (m_mapPorts.find(port) != m_mapPorts.end())
    {
        m_mapPorts[port].refCount++;
        return -1;
    }

#ifdef WIN32
    //打开端口
    if (SIO_OK != sio_open(port))  goto ERR;

    //配置端口模式
    if (SIO_OK != sio_ioctl(port, baud, mode)) goto ERR;

    //flow control
    if (SIO_OK != sio_flowctrl(port,flowMode)) goto ERR;

    //设置读取超时时间为0, 即为立即返回
    sio_SetReadTimeouts(port,MAXDWORD,0);

    //设置写入超时时间为0, 即为立即返回
    sio_SetWriteTimeouts(port,MAXDWORD);

    SerialInfo serialInfo;
    serialInfo.m_baud = baud;
    serialInfo.m_mode = mode;
    serialInfo.m_flowMode = flowMode;
    serialInfo.refCount = 0;
    m_mapPorts[port] = serialInfo;
    return 0;
ERR:
    //sio_close(port);
    return -2;

#elif QNX

    return -1;

#endif
}

//设置串口波特率和模式
 const bool  SerialSetIoctl(const int port, const int baud, const int mode)
{

    if (m_mapPorts.find(port) == m_mapPorts.end())
    {
        return false;
    }

#ifdef WIN32

    if (SIO_OK != sio_ioctl(port, baud, mode))
    {
        return false;
    }

    m_mapPorts[port].m_baud = baud;
    m_mapPorts[port].m_mode = mode;
    return true;

#elif QNX

    return false;

#endif
}

//设定串口的流控制模式
 const bool  SerialSetFlowMode(const int port, const int flowMode)
{

    if (m_mapPorts.find(port) == m_mapPorts.end())
    {
        return false;
    }

#ifdef WIN32

    m_mapPorts[port].m_flowMode = flowMode;
    if (SIO_OK != sio_flowctrl(port, flowMode))
    {
        return false;
    }

    m_mapPorts[port].m_flowMode = flowMode;
    return true;

#elif QNX

    return false;

#endif
}

//设置读取延迟时间
 const bool  SerialSetReadTimeOuts(const int port, const int timeOuts)
{
    if (m_mapPorts.find(port) == m_mapPorts.end())
    {
        return false;
    }

#ifdef WIN32


    if (timeOuts == 0) {
        return SIO_OK == sio_SetReadTimeouts(port,MAXDWORD,0);
    }else {
        return SIO_OK == sio_SetReadTimeouts(port,timeOuts,0);
    }

#elif QNX

    return false;

#endif
}

//设置写入延迟时间
 const bool  SerialSetWriteTimeOuts(const int port, const int timeOuts)
{
    if (m_mapPorts.find(port) == m_mapPorts.end())
    {
        return false;
    }
#ifdef WIN32
    if (timeOuts == 0) {
        return SIO_OK == sio_SetWriteTimeouts(port,MAXDWORD);
    }else {
        return SIO_OK == sio_SetWriteTimeouts(port,timeOuts);
    }
#elif QNX

    return false;

#endif
}

//关闭串口
 const int  SerialClose(const int port)
{
    if (m_mapPorts.find(port) == m_mapPorts.end())
    {
        return -1;
    }

#ifdef WIN32
    //如果串口还有程序引用则只将引用计数减1,没有程序使用后即关闭串口
    if (0 < m_mapPorts[port].refCount)
    {
        m_mapPorts[port].refCount--;
        return -2;
    }
    else
    {
        if (SIO_OK != sio_close(port))
        {
            return -3;
        }
        else
        {
            m_mapPorts.erase(m_mapPorts.find(port));
        }
    }

    return 0;
#elif QNX

    return -1;

#endif
}

//发送数据
 const bool  SerialWrite(const int port, void * prtData, const unsigned int len) 
{
    if (m_mapPorts.find(port) == m_mapPorts.end())
    {
        return false;
    }
#ifdef WIN32
    int sendlen = sio_write(port, static_cast<char *>(prtData), len);

    if (static_cast<int>(len) == sendlen) {
        return true;
    }else{
        return false;
    }
#elif QNX

    return false;

#endif
}

//读取数据
 const int  SerialRead(const int port, void *prtData, const unsigned int len)
{
    if (m_mapPorts.find(port) == m_mapPorts.end())
    {
        return -1;
    }
#ifdef WIN32
    return sio_read(port, static_cast<char *>(prtData), len);
#elif QNX

    return -1;

#endif
}
