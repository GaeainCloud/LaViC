#ifndef ORIGINALDATAINPUTFILE_H
#define ORIGINALDATAINPUTFILE_H
#include "OriginalDataInputBase.h"
namespace originaldatastoragestd {
class OriginalDataReadManager;
class OriginalDataInputFile : public OriginalDataInputBase
{
public:
    OriginalDataInputFile();
    virtual ~OriginalDataInputFile(void);

public:
    bool setOriginaltDataReadFilePath(const char *pchFilePath, const char *pchFileName, INT32 iBeginFileNum);
    virtual void setReadSpeed(float readSpeed);
    virtual float getReadSpeed();
    virtual bool getBRunning();
    virtual INT64 getCurrentReadDataTimeStamp();
    virtual UINT64 jumpToDataPos(UINT64 iJumpDataPos);
    virtual UINT64 jumpToDataMillisecondPos(UINT64 iJumpDataMillisecondPos);
    virtual std::list<std::pair<INT64, OriByteArray> > querySectionData(UINT64 iqueryDataMillisecondPosStart, UINT64 iqueryDataMillisecondPosEnd,bool bExMax);
    virtual ENUM_STORAGE_TYPE getStroageType();
private:
    virtual bool dealInitialize();
    virtual bool dealClear();
    virtual bool dealStart();
    virtual bool dealStop();

private:
    static bool  OutputData(void *pObject, BYTE *pData, UINT32 iDataLen, INT64 iTimeStamp, INT64 iGlobeFileReadValidDataPos, TIMESTAMP_TYPE iDataSendTimeStamp);

private:
    OriginalDataReadManager *m_pReadData;
};
}
#endif
