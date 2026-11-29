#ifndef ORIGINALDATAOUTPUTMANAGER_H
#define ORIGINALDATAOUTPUTMANAGER_H

#include "../../gaeactor_utils_global.h"
#include "../../base_define.h"
#include <stdio.h>
#include <QJsonObject>
namespace originaldatastoragestd {
class OriginDataOutputBase;
//////////////////////////////////////////////////////////////////////////
class GAEACTOR_UTILS_EXPORT OriginalDataOutputManager
{
public:
    enum ENUM_OUTPUTSTORAGE_TYPE
    {
        ENUM_OUTPUTSTORAGE_TYPE_NULL,
        ENUM_OUTPUTSTORAGE_TYPE_SEND,
        ENUM_OUTPUTSTORAGE_TYPE_RECV,
        ENUM_OUTPUTSTORAGE_TYPE_SEND_COMPRESS,
        ENUM_OUTPUTSTORAGE_TYPE_RECV_COMPRESS
    };
    OriginalDataOutputManager();
    ~OriginalDataOutputManager(void);

public:

    bool initialize(const char* pchFilePath,ENUM_OUTPUTSTORAGE_TYPE eStorageType,UINT32 save_event_packs = 30);
    bool clear();
    bool start();
    bool stop();
    bool inputData(const BYTE *const pData, const UINT32 &iDataLen);
    bool inputDataGetTimeStamp(const BYTE *const pData, UINT32 iDataLen,TIMESTAMP_TYPE & recordTime);
    bool inputDataAndTimeStamp(const BYTE *const pData, const UINT32 &iDataLen, const TIMESTAMP_TYPE &recordTime);

    //////////////////////////////////////////////////////////////////////////
    const char*  strFilePathName();
    virtual UINT64 getTotalValidDataLength();
    virtual UINT64 getStorageFrameCount();
private:
    OriginDataOutputBase *m_pFileDataOutput;
    bool m_bInitialize;	
    bool m_bRunning;
};
}

#endif
