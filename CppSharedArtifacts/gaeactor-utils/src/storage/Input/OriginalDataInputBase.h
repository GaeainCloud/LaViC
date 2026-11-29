#ifndef ORIGINALDATAINPUTBASE_H
#define ORIGINALDATAINPUTBASE_H
#include "../Components/BaseDef.h"
#include <list>
#include <utility>
namespace originaldatastoragestd {
class OriginalDataInputBase
{
public:
    typedef std::function<bool (BYTE *pData, UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp,INT64 iGlobeFileReadValidDataPos,TIMESTAMP_TYPE iDataSendTimeStamp)> DATAINPUT_CALLBACK;
    OriginalDataInputBase();
    virtual ~OriginalDataInputBase(void);

	//////////////////////////////////////////////////////////////////////////
public:
    bool initialize(DATAINPUT_CALLBACK pCallBack);
    bool clear();
    bool start();
    bool stop();
    bool importCmd();

    virtual void setReadSpeed(float readSpeed);
    virtual float getReadSpeed();
    virtual bool getBRunning();
    virtual INT64 getCurrentReadDataTimeStamp();
    virtual UINT64 jumpToDataPos(UINT64 iJumpDataPos);
    virtual UINT64 jumpToDataMillisecondPos(UINT64 iJumpDataMillisecondPos);
    virtual std::list<std::pair<INT64, OriByteArray>> querySectionData(UINT64 iqueryDataMillisecondPosStart, UINT64 iqueryDataMillisecondPosEnd, bool bExMax);
    virtual ENUM_STORAGE_TYPE getStroageType();
private:
    virtual bool dealInitialize() {return false;}
    virtual bool dealClear() {return false;}
    virtual bool dealStart() {return false;}
    virtual bool dealStop() {return false;}

protected:
    bool BackData(BYTE *pData, UINT32 iDataLen, INT64 iTimeStamp, INT64 iGlobeFileReadValidDataPos, TIMESTAMP_TYPE iDataSendTimeStamp);

	//////////////////////////////////////////////////////////////////////////
private:
    bool m_bInitialize;
    DATAINPUT_CALLBACK m_pCallBack;
    void *m_pCallBackObject;
};
}
#endif
