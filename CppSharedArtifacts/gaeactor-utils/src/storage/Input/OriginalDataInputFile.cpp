#include "OriginalDataInputFile.h"
#include "OriginalDataReadManager.h"
namespace originaldatastoragestd {
OriginalDataInputFile::OriginalDataInputFile()
    :OriginalDataInputBase(),
      m_pReadData(nullptr)
{
}

OriginalDataInputFile::~OriginalDataInputFile(void)
{
    this->clear();
}

bool OriginalDataInputFile::dealInitialize()
{
	try
	{
        m_pReadData = new OriginalDataReadManager();
	}
	catch (...)
	{
        m_pReadData = nullptr;
        return false;
	}
	
    if (!m_pReadData->initialize(this,&OriginalDataInputFile::OutputData))
    {
        return false;
	}

    return true;
}

bool OriginalDataInputFile::dealClear()
{
    this->dealStop();

    if (m_pReadData != nullptr)
	{
        m_pReadData->clear();
		delete m_pReadData;
        m_pReadData = nullptr;
	}

    return true;
}

bool OriginalDataInputFile::dealStart()
{
    if (m_pReadData != nullptr)
	{
        return m_pReadData->start();
	}

    return true;
}

bool OriginalDataInputFile::dealStop()
{
    if (m_pReadData != nullptr)
	{
        return m_pReadData->stop();
	}

    return true;
}


bool OriginalDataInputFile::setOriginaltDataReadFilePath(const char * pchFilePath, const char *pchFileName,INT32 iBeginFileNum)
{
    if (pchFilePath == nullptr ||m_pReadData == nullptr)
	{
        return false;
	}
    return m_pReadData->setFileInfo(pchFilePath,pchFileName, iBeginFileNum);
}

void OriginalDataInputFile::setReadSpeed(float readSpeed)
{
    if (m_pReadData == nullptr)
    {
        return;
    }
    m_pReadData->setReadSpeed(readSpeed);
}

float OriginalDataInputFile::getReadSpeed()
{
    if (m_pReadData == nullptr)
    {
        return 0.0;
    }
    return m_pReadData->getReadSpeed();
}

bool OriginalDataInputFile::getBRunning()
{
    if (m_pReadData == nullptr)
    {
        return false;
    }
    return m_pReadData->getBRunning();
}

INT64 OriginalDataInputFile::getCurrentReadDataTimeStamp()
{
    if (m_pReadData == nullptr)
    {
        return false;
    }
    return m_pReadData->getCurrentReadDataTimeStamp();
}

UINT64 OriginalDataInputFile::jumpToDataPos(UINT64 iJumpDataPos)
{
    if (m_pReadData == nullptr)
    {
        return 0;
    }
    return m_pReadData->jumpToDataPos(iJumpDataPos);
}

UINT64 OriginalDataInputFile::jumpToDataMillisecondPos(UINT64 iJumpDataMillisecondPos)
{
    if (m_pReadData == nullptr)
    {
        return 0;
    }
    return m_pReadData->jumpToDataMillisecondPos(iJumpDataMillisecondPos);
}

std::list<std::pair<INT64, OriByteArray> > OriginalDataInputFile::querySectionData(UINT64 iqueryDataMillisecondPosStart, UINT64 iqueryDataMillisecondPosEnd, bool bExMax)
{
    if (m_pReadData == nullptr)
    {
        return std::list<std::pair<INT64, OriByteArray> >();
    }
    return m_pReadData->querySectionData(iqueryDataMillisecondPosStart,iqueryDataMillisecondPosEnd,bExMax);
}

ENUM_STORAGE_TYPE OriginalDataInputFile::getStroageType()
{
    if (m_pReadData == nullptr)
    {
        return ENUM_STORAGE_TYPE_NULL;
    }
    return m_pReadData->getStroageType();
}

bool OriginalDataInputFile::OutputData(void *pObject, BYTE *pData, UINT32 iDataLen, INT64 iTimeStamp, INT64 iGlobeFileReadValidDataPos, TIMESTAMP_TYPE iDataSendTimeStamp)
{
    if (pObject == nullptr || pData == nullptr)
    {
        return false;
	}

    OriginalDataInputFile * pManager = reinterpret_cast<OriginalDataInputFile*>(pObject);
    if(!pManager)
    {
        return false;
    }
    if(!pManager)
    {
        return false;
    }
    return pManager->BackData( pData, iDataLen, iTimeStamp,iGlobeFileReadValidDataPos,iDataSendTimeStamp);
}
}
