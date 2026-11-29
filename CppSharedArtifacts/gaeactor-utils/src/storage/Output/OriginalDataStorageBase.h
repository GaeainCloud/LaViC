#ifndef ORIGINALDATASTORAGEBASE_H
#define ORIGINALDATASTORAGEBASE_H
#include "../Components/BaseDef.h"
#include "../../OriginalMutex.h"
#include "../../OriginalFile.h"

namespace originaldatastoragestd {
class OriginalDataStorageBase
{
public:
    OriginalDataStorageBase();
    virtual ~OriginalDataStorageBase(void);
public:
    bool initialize(const std::string &pchFilePath, ENUM_STORAGE_TYPE eStorageType);
    bool clear();
    bool writeDataTimeStamp(TIMESTAMP_TYPE iTimeStampStart,TIMESTAMP_TYPE iTimeStampEnd);
    bool writeData(const BYTE * pData,  UINT32 iDataLen);
    virtual bool writeDataTimeStampToFile(TIMESTAMP_TYPE iTimeStampStart,TIMESTAMP_TYPE iTimeStampEnd);
    virtual bool writeDataInfoToFile(UINT64 iTotalValidDataLength,UINT32 iStorageFrameCount,UINT32 iReadyToWriteLengh);
    virtual bool writeDataToFile(const BYTE * pData, UINT32 iDataLen);
    const char *strFilePathName() const;
    UINT64 getTotalValidDataLength(){return m_iFileValidDataMaxLen;}
    UINT64 getStorageFrameCount(){return m_iFrames;}
protected:
    stdutils::OriFile m_oFile;
    std::string m_filePath;
    std::string m_strFilePathName;
    stdutils::OriMutexLock m_mutex;
    bool m_bInitialize;
    ENUM_STORAGE_TYPE m_eStorageType;
    UINT64 m_iFileValidDataMaxLen;
    UINT64 m_iFrames;
};
}
#endif
