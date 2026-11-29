#ifndef ORIGINALDATAOUTPUTBASE_H
#define ORIGINALDATAOUTPUTBASE_H
#include "../Components/BaseDef.h"
namespace originaldatastoragestd {
class OriginDataOutputBase
{
public:
    OriginDataOutputBase();
    virtual ~OriginDataOutputBase(void);
    virtual const char* strFilePathName();
    virtual UINT64 getTotalValidDataLength();
    virtual UINT64 getStorageFrameCount();
public:
    bool initialize(UINT32 save_event_packs);
    bool clear();
    bool start();
    bool stop();
    bool inputData(const BYTE *const pData, UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp);
private:
    virtual bool dealInitialize(UINT32 save_event_packs) {return false;}
    virtual bool dealClear() {return false;}
    virtual bool dealStart() {return false;}
    virtual bool dealStop() {return false;}
    virtual bool dealInputData(const BYTE *const pData, UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp)
    {
        O_UNUSED(pData)
        O_UNUSED(iDataLen)
        O_UNUSED(iTimeStamp)
        return false;
    }
private:
    bool m_bInitialize;
};
}
#endif
