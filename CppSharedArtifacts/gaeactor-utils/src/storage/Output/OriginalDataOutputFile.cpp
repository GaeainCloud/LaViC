#include "OriginalDataOutputFile.h"
#include "OriginalDataStorageManager.h"
#include "../../OriginalDateTime.h"
namespace originaldatastoragestd {
OriginalDataOutputFile::OriginalDataOutputFile()
    :OriginDataOutputBase(),
      m_pStorageData(nullptr)
{
}

OriginalDataOutputFile::~OriginalDataOutputFile(void)
{
}

bool OriginalDataOutputFile::dealInitialize(UINT32 save_event_packs)
{
    try
    {
        m_pStorageData = new OriginalDataStorageManager();
    }
    catch (...)
    {
        // throw;
        m_pStorageData = nullptr;
        return false;
    }
    m_pStorageData->set_save_event_packs(save_event_packs);

    return true;
}

bool OriginalDataOutputFile::dealClear()
{
    this->dealStop();
    if (m_pStorageData != nullptr)
    {
        m_pStorageData->clear();
        delete m_pStorageData;
        m_pStorageData = nullptr;
    }
    return true;
}

bool OriginalDataOutputFile::dealStart()
{
    return true;
}

bool OriginalDataOutputFile::dealStop()
{
    if (m_pStorageData == nullptr)
    {
        return false;
    }
    if (!m_pStorageData->clear())
    {
        return false;
    }
    return true;
}

bool OriginalDataOutputFile::dealInputData(const BYTE *const pData, UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp)
{
    if (m_pStorageData == nullptr)
    {
        return false;
    }
    if (!m_pStorageData->inputData(pData, iDataLen,iTimeStamp))
    {
        return false;
    }
    return true;
}

const char* OriginalDataOutputFile::strFilePathName()
{
    if(nullptr == m_pStorageData)
    {
        return nullptr;
    }
    return m_pStorageData->strFilePathName();
}

UINT64 OriginalDataOutputFile::getTotalValidDataLength()
{
    if(nullptr == m_pStorageData)
    {
        return 0;
    }
    return m_pStorageData->getTotalValidDataLength();
}

UINT64 OriginalDataOutputFile::getStorageFrameCount()
{
    if(nullptr == m_pStorageData)
    {
        return 0;
    }
    return m_pStorageData->getStorageFrameCount();
}

bool OriginalDataOutputFile::setOriginaltDataStorageFilePath(const std::string &pchFilePath, ENUM_STORAGE_TYPE eStorageType)
{
    if (pchFilePath.empty() || (m_pStorageData == nullptr))
    {
        return false;
    }
    if (!m_pStorageData->initialize(pchFilePath, eStorageType))
    {
        return false;
    }
    return true;
}
}
