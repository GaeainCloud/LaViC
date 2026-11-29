#ifndef ORIGINALDATAREADMANAGER_H
#define ORIGINALDATAREADMANAGER_H
#include "../Components/BaseDef.h"
#include "../../OriginalMutex.h"
#include <list>
#include <map>
#include <utility>
namespace stdutils
{
class OriThread;
}
namespace originaldatastoragestd {
class OriginalDataReadBase;
class OriginalDataReadManager
{
public:
    typedef bool (*READDATA_CALLBACK)(void *pObject, BYTE *pData, UINT32 iDataLen, INT64  iTimeStamp,INT64 iGlobeFileReadValidDataPos,TIMESTAMP_TYPE iDataSendTimeStamp);
    OriginalDataReadManager();
    virtual ~OriginalDataReadManager(void);

	//////////////////////////////////////////////////////////////////////////
public:
    bool initialize(void* pCallBackObject,READDATA_CALLBACK pCallBack);
    bool clear();
    bool setFileInfo(const char *pchFilePath, const char *pchFileName, const INT32 &iBeginFileNum);
    bool start();
    bool stop();
    void setReadSpeed(float readSpeed);
    float getReadSpeed();
    bool getBRunning();
    INT64 getCurrentReadDataTimeStamp();
    UINT64 jumpToDataPos(UINT64 iJumpDataPos);
    UINT64 jumpToDataMillisecondPos(UINT64 iJumpDataMillisecondPos);
    std::list<std::pair<INT64, OriByteArray> > querySectionData(UINT64 iqueryDataMillisecondPosStart, UINT64 iqueryDataMillisecondPosEnd, bool bExMax);
    ENUM_STORAGE_TYPE getStroageType();
private:
    bool dealReadDataThread(void *const pParam);
private:
    UINT32 dealRead();
private:
    stdutils::OriThread *m_pReadThread;
    bool m_bInitialize;
    stdutils::OriMutexLock m_mutexOperateRunning;
    bool m_bRunning;

    stdutils::OriMutexLock m_mutexOperate;
    UINT32 m_iDataBufferLen;
    UINT32 m_iDataValidateLen;
	BYTE *m_pDataBuffer;
    bool m_bDataReaded;

    stdutils::OriMutexLock m_mutexData;

    READDATA_CALLBACK m_pCallBack;
    void *m_pCallBackObject;

    TIMESTAMP_TYPE m_iDataSendTimeStamp;
    TIMESTAMP_TYPE m_iPreDataSendTime;
    TIMESTAMP_TYPE m_iPrePackDataSendTime;
    INT64 m_iGlobeFileReadValidDataPos;

    OriginalDataReadBase *m_pReadData;

    stdutils::OriMutexLock m_mutexReadSpeed;
    float m_readSpeed;
    float m_speedscale;
};
}
#endif
