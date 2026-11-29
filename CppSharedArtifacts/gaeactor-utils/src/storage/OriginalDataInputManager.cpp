#include "OriginalDataInputManager.h"
#include "Input/OriginalDataInputBase.h"
#include "Input/OriginalDataInputFile.h"
#include "Components/BaseDef.h"
#include "../OriginalFile.h"

namespace originaldatastoragestd {
OriginalDataInputManager::OriginalDataInputManager()
    :m_bInitialize(false),
      m_pCallBack(nullptr),
      m_pFileDataInput(nullptr),
      m_inputStorageType(OriginalDataInputManager::ENUM_INPUTSTORAGE_TYPE_NULL)
{
}

OriginalDataInputManager::~OriginalDataInputManager(void)
{
    this->clear();
}

bool OriginalDataInputManager::getFileTimeStamp(const char *pchFilePath, tagOriginalDataFileHeadRecordInfo &recordInfo)
{
    if(nullptr == pchFilePath)
    {
        return false;
    }
    bool bSet = false;
    stdutils::OriFile oFile;
    oFile.setFileName(std::string(pchFilePath));
    if (oFile.open(stdutils::OriFile::E_OPEN_MODE_READONLY))
    {
        INT64 iFileTotalLengh = oFile.size();
        if(iFileTotalLengh > FILEHEAD_INFO::getStructLen())
        {
            FILEHEAD_INFO filehead;
            oFile.read((char *)&filehead, FILEHEAD_INFO::getStructLen(),FILEHEAD_INFO::getStructLen());

            recordInfo.m_iTotalFileValidDataMaxLen = filehead.m_recordInfo.m_iTotalFileValidDataMaxLen;
            recordInfo.m_iCurrentFileValidDataMaxLenStart = filehead.m_recordInfo.m_iCurrentFileValidDataMaxLenStart;
            recordInfo.m_iCurrentFileValidDataMaxLenEnd = filehead.m_recordInfo.m_iCurrentFileValidDataMaxLenEnd;
            recordInfo.m_iTotalTimeStampStart = filehead.m_recordInfo.m_iTotalTimeStampStart;
            recordInfo.m_iCurrentFileTimeStampStart = filehead.m_recordInfo.m_iCurrentFileTimeStampStart;
            recordInfo.m_iCurrentFileTimeStampEnd = filehead.m_recordInfo.m_iCurrentFileTimeStampEnd;
            recordInfo.m_iTotalFrames = filehead.m_recordInfo.m_iTotalFrames;
            recordInfo.m_iCurrentFileFramesStart = filehead.m_recordInfo.m_iCurrentFileFramesStart;
            recordInfo.m_iCurrentFileFramesEnd = filehead.m_recordInfo.m_iCurrentFileFramesEnd;
            recordInfo.m_recordIndex = filehead.m_recordInfo.m_recordIndex;
            recordInfo.m_iallTimeStampStart = filehead.m_recordInfo.m_iTotalTimeStampStart;
            recordInfo.m_iallTimeStampEnd = filehead.m_recordInfo.m_iCurrentFileTimeStampEnd;

            bSet = true;
        }
    }
    oFile.close();
    return bSet;
}

OriginalDataInputManager::ENUM_INPUTPUTSTORAGE_TYPE OriginalDataInputManager::getStorageType(const char *pchFilePath)
{
    OriginalDataInputManager::ENUM_INPUTPUTSTORAGE_TYPE inputStorageType = OriginalDataInputManager::ENUM_INPUTSTORAGE_TYPE_NULL;
    if(nullptr == pchFilePath)
    {
        return inputStorageType;
    }
    bool bSet = false;
    stdutils::OriFile oFile;
    oFile.setFileName(std::string(pchFilePath));
    if (oFile.open(stdutils::OriFile::E_OPEN_MODE_READONLY))
    {
        INT64 iFileTotalLengh = oFile.size();
        if(iFileTotalLengh > FILEHEAD_INFO::getStructLen())
        {
            FILEHEAD_INFO filehead;
            oFile.read((char *)&filehead, FILEHEAD_INFO::getStructLen(),FILEHEAD_INFO::getStructLen());
            ENUM_STORAGE_TYPE eStorageType = filehead.getStroageType();
            switch (eStorageType) {
            case ENUM_STORAGE_TYPE_SEND:inputStorageType = ENUM_INPUTSTORAGE_TYPE_SEND;break;
            case ENUM_STORAGE_TYPE_RECV:inputStorageType = ENUM_INPUTSTORAGE_TYPE_RECV;break;
            case ENUM_STORAGE_TYPE_SEND_COMPRESS:inputStorageType = ENUM_INPUTSTORAGE_TYPE_SEND_COMPRESS;break;
            case ENUM_STORAGE_TYPE_RECV_COMPRESS:inputStorageType = ENUM_INPUTSTORAGE_TYPE_RECV_COMPRESS;break;
            default:eStorageType = ENUM_STORAGE_TYPE_NULL;break;
            }
            bSet = true;
        }
    }
    oFile.close();
    return inputStorageType;
}

void OriginalDataInputManager::setReadSpeed(float readSpeed)
{
    if(m_pFileDataInput)
    {
        m_pFileDataInput->setReadSpeed(readSpeed);
    }
}

float OriginalDataInputManager::getReadSpeed()
{
    if(m_pFileDataInput == nullptr)
    {
        return 0.0;
    }
    return m_pFileDataInput->getReadSpeed();    
}

bool OriginalDataInputManager::getBRunning()
{
    if(m_pFileDataInput == nullptr)
    {
        return 0.0;
    }
    return m_pFileDataInput->getBRunning();
}

INT64 OriginalDataInputManager::getCurrentReadDataTimeStamp()
{
    if(m_pFileDataInput == nullptr)
    {
        return 0.0;
    }
    return m_pFileDataInput->getCurrentReadDataTimeStamp();
}

UINT64 OriginalDataInputManager::jumpToDataPos(UINT64 iJumpDataPos)
{
    if(m_pFileDataInput)
    {
        return m_pFileDataInput->jumpToDataPos(iJumpDataPos);
    }
    return 0;
}

UINT64 OriginalDataInputManager::jumpToDataMillisecondPos(UINT64 iJumpDataMillisecondPos)
{
    if(m_pFileDataInput)
    {
        return m_pFileDataInput->jumpToDataMillisecondPos(iJumpDataMillisecondPos);
    }
    return 0;
}

std::list<std::pair<INT64, OriByteArray> > OriginalDataInputManager::querySectionData(UINT64 iJumpDataMillisecondPosStart, UINT64 iJumpDataMillisecondPosEnd,bool bContainMax)
{
    if(m_pFileDataInput)
    {
        return m_pFileDataInput->querySectionData(iJumpDataMillisecondPosStart,iJumpDataMillisecondPosEnd,bContainMax);
    }
    return std::list<std::pair<INT64, OriByteArray> >();
}

bool OriginalDataInputManager::initialize(const char *pchFilePath, const char *pchFileName, DATASOURCE_CALLBACK pCallBack)
{
    if (pchFilePath == nullptr || pCallBack == nullptr)
    {
        return false;
	}

    this->clear();
    m_pCallBack				= pCallBack;
    try
    {
        m_pFileDataInput = new OriginalDataInputFile();
    }
    catch (...)
    {
        m_pFileDataInput = nullptr;

        return false;
    }

    if (!m_pFileDataInput->initialize(std::bind(&OriginalDataInputManager::dealDataInputCallBack, this,
                                                std::placeholders::_1,
                                                std::placeholders::_2,
                                                std::placeholders::_3,
                                                std::placeholders::_4,
                                                std::placeholders::_5)))
    {
        return false;
    }
    if (!((OriginalDataInputFile*)m_pFileDataInput)->setOriginaltDataReadFilePath(pchFilePath,pchFileName, 0))
    {
        return false;
    }

    m_bInitialize = true;

    return true;
}

bool OriginalDataInputManager::clear()
{
    m_bInitialize = false;

    if (m_pFileDataInput != nullptr)
	{
        m_pFileDataInput->clear();
		delete m_pFileDataInput;
        m_pFileDataInput = nullptr;
    }
    m_pCallBack				= nullptr;

    return true;
}

bool OriginalDataInputManager::start()
{
	if (!m_bInitialize)
    {
        return false;
	}

    if (m_pFileDataInput != nullptr)
	{
        if (!m_pFileDataInput->start())
        {
            return false;
		}
    }

    return true;
}

bool OriginalDataInputManager::stop()
{
	if (!m_bInitialize)
	{
        return false;
	}

    if (m_pFileDataInput != nullptr)
	{
        if (!m_pFileDataInput->stop())
        {
            return false;
		}
    }

    return true;
}

OriginalDataInputManager::ENUM_INPUTPUTSTORAGE_TYPE OriginalDataInputManager::getInputStorageType()
{
    OriginalDataInputManager::ENUM_INPUTPUTSTORAGE_TYPE inputStorageType = OriginalDataInputManager::ENUM_INPUTSTORAGE_TYPE_NULL;
    if(nullptr == m_pFileDataInput)
    {
        return inputStorageType;
    }

    ENUM_STORAGE_TYPE eStorageType = m_pFileDataInput->getStroageType();
    switch (eStorageType) {
    case ENUM_STORAGE_TYPE_SEND:inputStorageType = ENUM_INPUTSTORAGE_TYPE_SEND;break;
    case ENUM_STORAGE_TYPE_RECV:inputStorageType = ENUM_INPUTSTORAGE_TYPE_RECV;break;
    case ENUM_STORAGE_TYPE_SEND_COMPRESS:inputStorageType = ENUM_INPUTSTORAGE_TYPE_SEND_COMPRESS;break;
    case ENUM_STORAGE_TYPE_RECV_COMPRESS:inputStorageType = ENUM_INPUTSTORAGE_TYPE_RECV_COMPRESS;break;
    default:eStorageType = ENUM_STORAGE_TYPE_NULL;break;
    }
    m_inputStorageType = inputStorageType;
    return m_inputStorageType;
}

bool OriginalDataInputManager::dealDataInputCallBack(BYTE *pData, UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp,INT64 iGlobeFileReadValidDataPos,TIMESTAMP_TYPE iDataSendTimeStamp)
{
    if (this->m_bInitialize && nullptr != this->m_pCallBack)
    {
        if (!this->m_pCallBack(pData, iDataLen, iTimeStamp,iGlobeFileReadValidDataPos,iDataSendTimeStamp))
        {
            return false;
        }
        return true;
    }
    return false;
}
}
