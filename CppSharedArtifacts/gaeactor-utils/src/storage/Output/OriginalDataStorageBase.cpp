#include "OriginalDataStorageBase.h"
#include "../../OriginalDir.h"
namespace originaldatastoragestd {
OriginalDataStorageBase::OriginalDataStorageBase()
    : m_filePath(""),
      m_bInitialize(false),
      m_eStorageType(ENUM_STORAGE_TYPE_NULL)
{
}

OriginalDataStorageBase::~OriginalDataStorageBase()
{
    this->clear();
}

bool OriginalDataStorageBase::initialize(const std::string &pchFilePath,ENUM_STORAGE_TYPE eStorageType)
{
    stdutils::OriMutexLocker locker(&m_mutex);
#ifdef WIN32
    m_filePath = stdutils::OriDir::toNativeSeparators(pchFilePath);
#else
    m_filePath = stdutils::OriDir::fromNativeSeparators(pchFilePath);
#endif
    m_eStorageType = eStorageType;
    m_bInitialize = true;
    m_iFileValidDataMaxLen = 0;
    m_iFrames = 0;
    return true;
}

bool OriginalDataStorageBase::clear()
{
    if (!m_bInitialize)
    {
        return true;
    }
    m_bInitialize = false;
    m_iFileValidDataMaxLen = 0;
    m_iFrames = 0;
    stdutils::OriMutexLocker locker(&m_mutex);
    if(m_oFile.isOpen())
    {
        m_oFile.close();
    }
    return true;
}

bool OriginalDataStorageBase::writeDataTimeStamp(TIMESTAMP_TYPE iTimeStampStart, TIMESTAMP_TYPE iTimeStampEnd)
{
    if (!m_bInitialize)
    {
        return false;
    }
    bool bResult = false;
    {
        stdutils::OriMutexLocker locker(&m_mutex);
        bResult = writeDataTimeStampToFile(iTimeStampStart, iTimeStampEnd);
    }
    return true;
}

bool OriginalDataStorageBase::writeData(const BYTE * pData,  UINT32 iDataLen)
{
    if (!m_bInitialize)
    {
        return false;
    }
    bool bResult = false;
    {
        stdutils::OriMutexLocker locker(&m_mutex);
        bResult = writeDataToFile(pData, iDataLen);
    }
    return true;
}

bool OriginalDataStorageBase::writeDataTimeStampToFile(TIMESTAMP_TYPE iTimeStampStart, TIMESTAMP_TYPE iTimeStampEnd)
{
    O_UNUSED(iTimeStampStart)
    O_UNUSED(iTimeStampEnd)
    return false;
}

bool OriginalDataStorageBase::writeDataInfoToFile(UINT64 iTotalValidDataLength, UINT32 iStorageFrameCount, UINT32 iReadyToWriteLengh)
{
    O_UNUSED(iReadyToWriteLengh)
    m_iFileValidDataMaxLen += iTotalValidDataLength;
    m_iFrames += iStorageFrameCount;
    return false;
}

bool OriginalDataStorageBase::writeDataToFile(const BYTE *pData, UINT32 iDataLen)
{
    O_UNUSED(pData)
    O_UNUSED(iDataLen)
    return false;
}

const char* OriginalDataStorageBase::strFilePathName() const
{
    return m_strFilePathName.c_str();
}
}
