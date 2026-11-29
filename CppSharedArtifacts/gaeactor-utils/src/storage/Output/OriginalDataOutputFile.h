#ifndef ORIGINALDATAOUTPUTFILE_H
#define ORIGINALDATAOUTPUTFILE_H
#include "OriginalDataOutputBase.h"
namespace originaldatastoragestd {
class OriginalDataStorageManager;
class OriginalDataOutputFile : public OriginDataOutputBase
{
public:
    OriginalDataOutputFile();
    virtual ~OriginalDataOutputFile(void);
    virtual const char *strFilePathName();
    virtual UINT64 getTotalValidDataLength();
    virtual UINT64 getStorageFrameCount();
public:
    bool setOriginaltDataStorageFilePath(const std::string & pchFilePath, ENUM_STORAGE_TYPE eStorageType);
private:
    virtual bool dealInitialize(UINT32 save_event_packs);
    virtual bool dealClear();
    virtual bool dealStart();
    virtual bool dealStop();
    virtual bool dealInputData(const BYTE *const pData, UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp);
private:
    OriginalDataStorageManager *m_pStorageData;
};
}

#endif
