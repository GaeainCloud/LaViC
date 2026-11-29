#ifndef ORIGINALDATASTORAGEMANAGER_H
#define ORIGINALDATASTORAGEMANAGER_H
#include "../Components/BaseDef.h"
#include "../../OriginalMutex.h"
namespace stdutils
{
class OriThread;
}
namespace originaldatastoragestd {
class OriginalDataStorageBase;
struct tagDataStorageDynamicBufferList;
class OriginalDataStorageManager
{
public:
    OriginalDataStorageManager();
    virtual ~OriginalDataStorageManager(void);
public:
    bool initialize(const std::string &pchFilePath, ENUM_STORAGE_TYPE eStorageType);
    bool clear();
    bool inputData(const BYTE *const pData, UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp);
    const char *strFilePathName();
    UINT64 getTotalValidDataLength();
    UINT64 getStorageFrameCount();
    void set_save_event_packs(UINT32 save_event_packs);
private:
    bool dealDataStorageThread(void * const pParam);
private:
    bool dealStorage();
    void dealBufferToStorage(bool bSaveAll, UINT32 iGetStorageFrameCount, TIMESTAMP_TYPE iTimeStampStart, TIMESTAMP_TYPE iTimeStampEnd);
private:
    stdutils::OriThread *m_pStorageThread;
    stdutils::OriMutexLock m_mutexOperate;
    tagDataStorageDynamicBufferList *m_pDynamicListData;
    TIMESTAMP_TYPE m_iPreDataTimeStamp;
    OriginalDataStorageBase *m_pStorageData;
    bool m_bInitialize;
    stdutils::OriMutexLock m_mutex;
    stdutils::OriWaitCondition fullCond;
    UINT32 m_save_event_packs;
    bool m_bExit;
};
}

#endif
