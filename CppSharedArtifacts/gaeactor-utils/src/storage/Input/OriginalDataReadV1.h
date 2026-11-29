#ifndef ORIGINALDATAREADV1_H
#define ORIGINALDATAREADV1_H
#include "OriginalDataReadBase.h"
namespace originaldatastoragestd {
class OriginalDataReadV1 : public OriginalDataReadBase
{
public:
    OriginalDataReadV1();
    virtual ~OriginalDataReadV1(void);
public:
    virtual bool getOneTimeDataMaxLen( UINT32 &iMaxLen);
    virtual bool readData(BYTE *const pDataBuffer, UINT32 &iDataLen, TIMESTAMP_TYPE &iTimeInterval, INT64 &iGlobeFileReadValidDataPos);
    virtual UINT64 jumpToDataPos(UINT64 iJumpDataPos, TIMESTAMP_TYPE &iDataSendTimeInterval, TIMESTAMP_TYPE &iPrePackDataSendTime);
    virtual UINT64 jumpToDataMillisecondPos(UINT64 iJumpDataMillisecondPos, TIMESTAMP_TYPE &iDataSendTimeInterval,TIMESTAMP_TYPE &iPrePackDataSendTime);
    virtual bool querySectionData(UINT64 iqueryDataMillisecondPosStart, UINT64 iqueryDataMillisecondPosEnd, PACK_INFO_INDEX &indexItemStart, PACK_INFO_INDEX &indexItemEnd, bool bExMax);
    virtual ENUM_STORAGE_TYPE getStroageType();

private:
    virtual bool initializeRead(const INT32 &iFileOffsetCount) ;
private:

    bool readDataTargetFile(BYTE *const pDataBuffer, UINT32 &iDataLen, INT64 &iTimeInterval);
    //初始化读取指定的文件
    bool initializeReadFileTarget() ;
    bool initializeReadFileTargetDataIndex(const FILEHEAD_INFO & filehead, const std::string &filepath, UINT64 &iReadDataFileLen);
    //读取指定的文件
    bool readDataFileTarget(BYTE *const pDataBuffer, UINT32 &iDataLen, TIMESTAMP_TYPE &iTimeInterval, INT64 &iGlobeFileReadValidDataPos);
    //初始化顺序读取文件
    bool initializeReadFileIndex(const INT32 &iFileOffsetCount) ;
    bool initializeReadFileIndexDataIndex(const FILEHEAD_INFO & filehead, const std::string &filepath, UINT64 &iReadDataFileLen);
    //初始化顺序读取文件
    bool readDataFileIndex(BYTE *const pDataBuffer, UINT32 &iDataLen, TIMESTAMP_TYPE &iTimeInterval, INT64 &iGlobeFileReadValidDataPos);
    bool readFileHead();
    bool readPackHead(PACK_INFO &packinfo,INT64& iFileLeaveLen);
    bool readPackData(BYTE *const  pDataBuffer, INT64& iFileLeaveLen, UINT32 iReadDataLen);
    bool queryMillisecondPosIndex(UINT64 iqueryDataMillisecondPos, PACK_INFO_INDEX &indexItem, bool bExMax);
private:
    FILEHEAD_INFO m_head;
    bool m_bDataSecurity;
    INT64 m_iFileTotalLengh;
    std::vector<PACK_INFO_INDEX> m_dataIndex;
};
}
#endif
