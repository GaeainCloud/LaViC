#include "OriginalDataReadManager.h"
#include "OriginalDataReadBase.h"
#include "OriginalDataReadV1.h"
#include "../../OriginalDateTime.h"
#include "../../OriginalThread.h"

namespace originaldatastoragestd {
OriginalDataReadManager::OriginalDataReadManager()
    :m_bInitialize(false),
    m_bRunning(false),
    m_iDataBufferLen(0),
    m_iDataValidateLen(0),
    m_pDataBuffer(nullptr),
    m_bDataReaded(false),
    m_pCallBack(nullptr),
    m_pCallBackObject(nullptr),
    m_iDataSendTimeStamp(0),
    m_iPreDataSendTime(0),
    m_iPrePackDataSendTime(0),
    m_iGlobeFileReadValidDataPos(0),
    m_pReadData(nullptr),
    m_readSpeed(1.0),
    m_speedscale(1.0)
{

}

OriginalDataReadManager::~OriginalDataReadManager(void)
{
    this->clear();
}

bool OriginalDataReadManager::initialize(void* pCallBackObject,READDATA_CALLBACK pCallBack)
{
    if (pCallBack == nullptr || pCallBackObject == nullptr)
	{
        return false;
	}
	m_pCallBack = pCallBack;
    m_pCallBackObject = pCallBackObject;
    stdutils::OriMutexLocker locker(&m_mutexOperate);
    m_bRunning							= false;
    m_iDataSendTimeStamp		= 0;
	m_iPreDataSendTime			= 0;
    m_iPrePackDataSendTime     = 0;
    m_pReadData						= nullptr;
    m_pReadThread = new stdutils::OriThread(std::bind(&OriginalDataReadManager::dealReadDataThread, this, std::placeholders::_1),this);
    m_pReadThread->start();
    m_bInitialize = true;
    return true;
}

bool OriginalDataReadManager::clear()
{
	if (!m_bInitialize)
	{
        return true;
	}
    this->stop();
    m_pCallBack = nullptr;
    m_pCallBackObject = nullptr;
    m_bInitialize = false;
    {
        stdutils::OriMutexLocker locker1(&m_mutexOperate);
        if (m_pReadThread != nullptr)
        {
            delete m_pReadThread;
        }
    }

    {
        stdutils::OriMutexLocker locker(&m_mutexData);
        if (m_pReadData != nullptr)
        {
            m_pReadData->clear();
            delete m_pReadData;
            m_pReadData = nullptr;
        }
        if (m_pDataBuffer != nullptr)
        {
            delete []m_pDataBuffer;
            m_pDataBuffer = nullptr;
        }
    }

    return true;
}

bool OriginalDataReadManager::setFileInfo(const char *pchFilePath, const char *pchFileName, const INT32 &iBeginFileNum)
{
	if (!m_bInitialize || m_bRunning)
	{
        return false;
	}

    if (pchFilePath == nullptr || iBeginFileNum < 0)
	{
        return false;
	}

    {
        stdutils::OriMutexLocker locker(&m_mutexOperate);
        if (m_pReadData != nullptr)
        {
            return false;
        }

        try
        {
            m_pReadData = new OriginalDataReadV1();
        }
        catch(...)
        {
            m_pReadData = nullptr;
            // throw;
            return false;
        }

        if (!m_pReadData->initialize(pchFilePath,pchFileName, iBeginFileNum))
        {
            return false;
        }
    }
	
    {
        stdutils::OriMutexLocker locker(&m_mutexData);
        if (!m_pReadData->getOneTimeDataMaxLen(m_iDataBufferLen))
        {
            return false;
        }
        m_iDataValidateLen = 0;
        m_bDataReaded = false;
        try
        {
            m_pDataBuffer = new BYTE[m_iDataBufferLen];
        }
        catch (...)
        {
            m_pDataBuffer = nullptr;
            // throw;

            return false;
        }
    }
    return true;
}

bool OriginalDataReadManager::start()
{
    if (!m_bInitialize || m_pReadData == nullptr)
	{
        return false;
	}
    stdutils::OriMutexLocker locker(&m_mutexOperateRunning);
    m_bRunning = true;

    return true;
}

bool OriginalDataReadManager::stop()
{
    stdutils::OriMutexLocker locker(&m_mutexOperateRunning);
    m_bRunning = false;
    return true;
}

void OriginalDataReadManager::setReadSpeed(float readSpeed)
{
    stdutils::OriMutexLocker locker(&m_mutexReadSpeed);
    m_readSpeed = readSpeed;
    m_speedscale = 1/m_readSpeed;
}

float OriginalDataReadManager::getReadSpeed()
{
    stdutils::OriMutexLocker locker(&m_mutexReadSpeed);
    return m_readSpeed;
}

bool OriginalDataReadManager::dealReadDataThread(void *const pParam)
{
    if (pParam == nullptr)
	{
        return false;
	}
    OriginalDataReadManager * pManager = reinterpret_cast<OriginalDataReadManager*>(pParam);
    if(!pManager)
    {
        return false;
    }
    pManager->dealRead();
    return true;
}

UINT32 OriginalDataReadManager::dealRead()
{
    INT64 iNewTime = 0;

    bool bRunning =  false;
    {
        stdutils::OriMutexLocker locker(&this->m_mutexOperateRunning);

        bRunning = this->m_bRunning;
    }
    if (!bRunning)
    {
        stdutils::OriDateTime::sleep(1);
        return 0;
    }


    if (this->m_bDataReaded)
    {
        stdutils::OriMutexLocker locker2(&this->m_mutexData);
        iNewTime = stdutils::OriDateTime::getCurrentUTCTimeStamp();
        //      iNewTime = QDateTime::currentMSecsSinceEpoch();
        //计算包间间隔时间
        TIMESTAMP_TYPE iDataSendTimeInterval = this->m_iDataSendTimeStamp - this->m_iPrePackDataSendTime;
        //包间间隔作用加减速系数
        {
            stdutils::OriMutexLocker locker(&m_mutexReadSpeed);
            iDataSendTimeInterval = iDataSendTimeInterval*m_speedscale*1.0f;
        }
        //                qDebug()<<iNewTime - this->m_iPreDataSendTime<<"~"<<iDataSendTimeInterval;
        if (iNewTime - this->m_iPreDataSendTime >= iDataSendTimeInterval)
        {
            //记录该包的时间戳，用于计算后续数据包的发送间隔
            this->m_iPrePackDataSendTime =  this->m_iDataSendTimeStamp;
            this->m_pCallBack(this->m_pCallBackObject, \
                              this->m_pDataBuffer, \
                              this->m_iDataValidateLen,iNewTime,this->m_iGlobeFileReadValidDataPos,this->m_iDataSendTimeStamp);

            this->m_bDataReaded = false;
            this->m_iPreDataSendTime = iNewTime;
        }
        else
        {
            stdutils::OriDateTime::sleep(1);
            return 0;
        }
    }

    {
        stdutils::OriMutexLocker locker2(&this->m_mutexData);
        if (this->m_pReadData != nullptr)
        {
            this->m_bDataReaded = this->m_pReadData->readData(this->m_pDataBuffer,this->m_iDataValidateLen, this->m_iDataSendTimeStamp,this->m_iGlobeFileReadValidDataPos);

            if (!this->m_bDataReaded)
            {
                this->stop();
                return 0;
            }
        }
    }
    return 1;
}

bool OriginalDataReadManager::getBRunning()
{
    stdutils::OriMutexLocker locker(&m_mutexOperateRunning);
    return m_bRunning;
}

INT64 OriginalDataReadManager::getCurrentReadDataTimeStamp()
{
    return  this->m_iPrePackDataSendTime;
}

UINT64 OriginalDataReadManager::jumpToDataPos(UINT64 iJumpDataPos)
{
    if(nullptr == m_pReadData)
    {
        return 0;
    }
    return m_pReadData->jumpToDataPos(iJumpDataPos,this->m_iDataSendTimeStamp,this->m_iPrePackDataSendTime);
}

UINT64 OriginalDataReadManager::jumpToDataMillisecondPos(UINT64 iJumpDataMillisecondPos)
{
    if(nullptr == m_pReadData)
    {
        return 0;
    }
    return m_pReadData->jumpToDataMillisecondPos(iJumpDataMillisecondPos,this->m_iDataSendTimeStamp,this->m_iPrePackDataSendTime);
}

std::list<std::pair<INT64, OriByteArray> > OriginalDataReadManager::querySectionData(UINT64 iqueryDataMillisecondPosStart, UINT64 iqueryDataMillisecondPosEnd,bool bExMax)
{
    std::list<std::pair<INT64, OriByteArray> > ret;
    stdutils::OriMutexLocker locker(&m_mutexData);
    if(nullptr == m_pReadData)
    {
        return ret;
    }
    stop();
    PACK_INFO_INDEX indexItemStart;
    PACK_INFO_INDEX indexItemEnd;
    INT64 iGlobeFileReadValidDataPos = 0;

    //获取开始包信息 、结束包信息
    if(m_pReadData->querySectionData(iqueryDataMillisecondPosStart,iqueryDataMillisecondPosEnd,indexItemStart,indexItemEnd, bExMax))
    {
        m_iDataSendTimeStamp  = indexItemStart.m_packinfo.m_iTimeStamp;
        m_iPrePackDataSendTime = indexItemStart.m_packinfo.m_iTimeStamp;
        //获取初始包的开始位置
        iGlobeFileReadValidDataPos = indexItemStart.m_iFileDataStart;
        this->m_iGlobeFileReadValidDataPos = indexItemStart.m_iFileDataStart;

        //计算将要查询的数据长度
        UINT64 iDataLen = indexItemEnd.m_iFileDataEnd - indexItemStart.m_iFileDataStart;
        //查询数据计数
        INT64 iGlobeFileReadValidDataPosCount = 0;
        //循环查询获取指定长度的数据
        while(this->m_iGlobeFileReadValidDataPos - iGlobeFileReadValidDataPos < iDataLen)
        {
            //获取一包数据
            //一包数据的获取起始位置
            INT64 iGlobeFileReadValidDataPosBegin = this->m_iGlobeFileReadValidDataPos;
            //获取数据
            bool bDataReaded = this->m_pReadData->readData(this->m_pDataBuffer,this->m_iDataValidateLen, this->m_iDataSendTimeStamp,this->m_iGlobeFileReadValidDataPos);
            if (!bDataReaded)
            {
                break;
            }
            else
            {
                //根据获取一包数据的起止位置，计算获取的数据长度
                INT64 ireaded = this->m_iGlobeFileReadValidDataPos - iGlobeFileReadValidDataPosBegin;
                //校验数据长度是否正确
                if(ireaded != this->m_iDataValidateLen)
                {
                    break;
                }
                //将时间戳和数据捆绑存储到外部传递列表
                OriByteArray ba = getByteArray((const char *)m_pDataBuffer,this->m_iDataValidateLen);
                ret.push_back(std::make_pair(this->m_iDataSendTimeStamp,ba));
                //累计读取数据长度
                iGlobeFileReadValidDataPosCount += ireaded;
            }
        }
    }
    return ret;
}

ENUM_STORAGE_TYPE OriginalDataReadManager::getStroageType()
{
    if(nullptr == m_pReadData)
    {
        return ENUM_STORAGE_TYPE_NULL;
    }
    return m_pReadData->getStroageType();
}
}
