#ifndef ORIGINALDATAREADBASE_H
#define ORIGINALDATAREADBASE_H
#include <QFile>
#include "../Components/BaseDef.h"
#include "../../OriginalFileMMAP.h"
#define USING_MAP_FILE

namespace originaldatastoragestd {
class OriginalDataReadBase
{
protected:
    OriginalDataReadBase();
public:
    virtual ~OriginalDataReadBase(void);

public:
    bool initialize(const char *pchFilePath, const char *pchFileName, INT32 iFileOffsetCount);
    bool clear();	
    virtual bool getOneTimeDataMaxLen( UINT32 &iMaxLen);
    virtual bool readData(BYTE *const pDataBuffer, UINT32 &iDataLen, TIMESTAMP_TYPE &iTimeInterval, INT64 &iGlobeFileReadValidDataPos);
    virtual UINT64 jumpToDataPos(UINT64 iJumpDataPos, TIMESTAMP_TYPE &iDataSendTimeInterval,TIMESTAMP_TYPE &iPrePackDataSendTime);
    virtual UINT64 jumpToDataMillisecondPos(UINT64 iJumpDataMillisecondPos, TIMESTAMP_TYPE &iDataSendTimeInterval, TIMESTAMP_TYPE &iPrePackDataSendTime);
    virtual bool querySectionData(UINT64 iqueryDataMillisecondPosStart, UINT64 iqueryDataMillisecondPosEnd, PACK_INFO_INDEX &indexItemStart, PACK_INFO_INDEX &indexItemEnd, bool bExMax);
    virtual ENUM_STORAGE_TYPE getStroageType();
protected:
    INT64 readFileData(char *data, INT64 maxlen);
    INT64 filePos();
    INT64 fileSize();
    void closeFile();
    bool moveFilePos(INT64 offset);
    bool canReadFile();
    bool openFile(const char *filename);
#ifdef USING_MAP_FILE
    bool mapFile(INT64 offset, INT64 size);
    bool unmapFile();
#endif
private:
    virtual bool initializeRead(const INT32 &iFileOffsetCount);
protected:
    stdutils::OriFileMMAP m_qFile;
    INT64 m_iFileSize;
    std::string m_filePath;
    std::string m_fileName;
    INT64 m_iGlobeFileReadBeginPos;
    INT64 m_iGlobeFileReadValidDataPos;
    INT64 m_iGlobeFileReadedCount;
    bool m_bInitialize;    
#ifdef USING_MAP_FILE
    BYTE *m_pDataPtr;
    INT64 m_mapStart;
    INT64 m_mapEnd;
    INT64 m_currentReadPos;
#endif
};
}
#endif
