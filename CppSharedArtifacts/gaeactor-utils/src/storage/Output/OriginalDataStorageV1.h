#ifndef ORIGINALDATASTORAGEV1_H
#define ORIGINALDATASTORAGEV1_H
#include "OriginalDataStorageBase.h"
namespace originaldatastoragestd {
class OriginalDataStorageV1 : public OriginalDataStorageBase
{
public:
    OriginalDataStorageV1();
    virtual ~OriginalDataStorageV1(void);
public:
    virtual bool writeDataToFile(const BYTE *pData, UINT32 iDataLen);
    virtual bool writeDataTimeStampToFile(TIMESTAMP_TYPE iTimeStampStart,TIMESTAMP_TYPE iTimeStampEnd);
    virtual bool writeDataInfoToFile(UINT64 iTotalValidDataLengh,UINT32 iStorageFrameCount,UINT32 iReadToWriteLengh);
private:
    void write(const BYTE *pData, UINT32 iDataLen);
    bool writeDataHeadToFile(bool bResetSeek);
private:
    FILEHEAD_INFO m_head;
    const UINT64 m_iMaxFileDataLen = (1000*1000*800*2);
};
}
#endif
