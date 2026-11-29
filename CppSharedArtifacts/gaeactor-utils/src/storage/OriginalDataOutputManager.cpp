#include "OriginalDataOutputManager.h"
#include "Output/OriginalDataOutputBase.h"
#include "Output/OriginalDataOutputFile.h"
#include "Components/BaseDef.h"
#include "../OriginalDateTime.h"
#include "../OriginalDir.h"

namespace originaldatastoragestd {
OriginalDataOutputManager::OriginalDataOutputManager()
    : m_pFileDataOutput(nullptr),
      m_bInitialize(false),
      m_bRunning(false)
{
}

OriginalDataOutputManager::~OriginalDataOutputManager(void)
{
    this->clear();
}

const char *OriginalDataOutputManager::strFilePathName()
{
    if(nullptr == m_pFileDataOutput)
    {
        return "";
    }
    return m_pFileDataOutput->strFilePathName();
}

UINT64 OriginalDataOutputManager::getTotalValidDataLength()
{
    if(nullptr == m_pFileDataOutput)
    {
        return 0;
    }
    return m_pFileDataOutput->getTotalValidDataLength();
}

UINT64 OriginalDataOutputManager::getStorageFrameCount()
{
    if(nullptr == m_pFileDataOutput)
    {
        return 0;
    }
    return m_pFileDataOutput->getStorageFrameCount();
}

bool OriginalDataOutputManager::initialize(const char* pchFilePath, ENUM_OUTPUTSTORAGE_TYPE eOutputStorageType,UINT32 save_event_packs /*= 30*/)
{    
    if(nullptr == pchFilePath)
    {
        return false;
    }
    ENUM_STORAGE_TYPE eStorageType = ENUM_STORAGE_TYPE_NULL;
    switch (eOutputStorageType) {
    case ENUM_OUTPUTSTORAGE_TYPE_SEND:eStorageType = ENUM_STORAGE_TYPE_SEND;break;
    case ENUM_OUTPUTSTORAGE_TYPE_RECV:eStorageType = ENUM_STORAGE_TYPE_RECV;break;
    case ENUM_OUTPUTSTORAGE_TYPE_SEND_COMPRESS:eStorageType = ENUM_STORAGE_TYPE_SEND_COMPRESS;break;
    case ENUM_OUTPUTSTORAGE_TYPE_RECV_COMPRESS:eStorageType = ENUM_STORAGE_TYPE_RECV_COMPRESS;break;
    default:eStorageType = ENUM_STORAGE_TYPE_NULL;break;
    }

    std::string pchFilePathstr(pchFilePath);
    if (pchFilePathstr.empty())
    {
        return false;
    }
    this->clear();
    try
    {
        m_pFileDataOutput = new OriginalDataOutputFile();
    }
    catch (...)
    {
        m_pFileDataOutput = nullptr;
        return false;
    }

    if (!m_pFileDataOutput->initialize(save_event_packs))
    {
        return false;
    }
#ifdef WIN32
    std::string pchFilePathTmp = stdutils::OriDir::toNativeSeparators(pchFilePathstr);
#else
    std::string pchFilePathTmp = stdutils::OriDir::fromNativeSeparators(pchFilePathstr);
#endif
    stdutils::OriDir dir(pchFilePathTmp);
    if(!dir.exists())
    {
        if(!dir.mkpath(pchFilePathTmp))
        {
            return false;
        }
    }
    if (!((OriginalDataOutputFile*)m_pFileDataOutput)->setOriginaltDataStorageFilePath(pchFilePathTmp,eStorageType))
    {
        return false;
    }
    m_bInitialize = true;
    return true;
}


bool OriginalDataOutputManager::clear()
{
    this->stop();
    m_bInitialize = false;
    if (m_pFileDataOutput != nullptr)
    {
            m_pFileDataOutput->clear();
            delete m_pFileDataOutput;
            m_pFileDataOutput = nullptr;
    }
    return true;
}

bool OriginalDataOutputManager::start()
{
    if (!m_bInitialize)
    {
            return false;
    }

    m_bRunning = true;

    if (m_pFileDataOutput != nullptr)
    {
        if (!m_pFileDataOutput->start())
        {
            return false;
        }
    }
    return true;
}

bool OriginalDataOutputManager::stop()
{
    m_bRunning = false;

    if (m_pFileDataOutput != nullptr)
    {
        if (!m_pFileDataOutput->stop())
        {

        }
    }
    return true;
}

bool OriginalDataOutputManager::inputDataGetTimeStamp(const BYTE * const pData, UINT32 iDataLen, TIMESTAMP_TYPE &recordTime)
{
    if (!m_bRunning)
    {
        return false;
    }
    recordTime = 0;
    if (m_pFileDataOutput != nullptr)
    {
        recordTime = stdutils::OriDateTime::getCurrentUTCTimeStamp();
        if (!m_pFileDataOutput->inputData(pData, iDataLen, recordTime))
        {
            return false;
        }
    }
    return true;
}

bool OriginalDataOutputManager::inputData(const BYTE *const pData, const UINT32& iDataLen)
{
    if (!m_bRunning)
    {
        return false;
    }
    if (m_pFileDataOutput != nullptr)
    {
         TIMESTAMP_TYPE iTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStamp();
        if (!m_pFileDataOutput->inputData(pData, iDataLen, iTimeStamp))
        {
            return false;
        }
    }
    return true;
}

bool OriginalDataOutputManager::inputDataAndTimeStamp(const BYTE *const pData, const UINT32& iDataLen,const TIMESTAMP_TYPE& recordTime)
{
    if (!m_bRunning)
    {
        return false;
    }
    if (m_pFileDataOutput != nullptr)
    {
        if (!m_pFileDataOutput->inputData(pData, iDataLen, recordTime))
        {
            return false;
        }
    }
    return true;
}
}
