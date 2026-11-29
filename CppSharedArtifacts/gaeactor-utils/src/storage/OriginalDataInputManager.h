#ifndef ORIGINALDATAINPUTMANAGER_H
#define ORIGINALDATAINPUTMANAGER_H
#include "../../gaeactor_utils_global.h"
#include "base_define.h"
#include <list>
#include <map>
#include <vector>
#include <string>
#include <utility>
namespace aos {
class LinkBase;
};

namespace originaldatastoragestd {
class OriginalDataInputBase;

//相同msgkey的报文，一个时间戳标记的接受数据内该报文的集合

struct GAEACTOR_UTILS_EXPORT tagFrame
{
    INT64 m_timestampmsgindex;
    INT64 m_sectionmsgindex;
    INT64 m_TimeStamp;
    std::vector<char> m_msgkey;
    std::vector<char> m_frame;
    tagFrame()
    {
        m_timestampmsgindex = 0;
        m_sectionmsgindex = 0;
        m_TimeStamp = 0;
    }

};

struct GAEACTOR_UTILS_EXPORT tagMsgkeyFrame
{
    INT64 m_TimeStamp;
    std::vector<char> m_msgkey;
    std::vector<tagFrame> m_frames;
    tagMsgkeyFrame()
    {
        m_TimeStamp = 0;
    }
};

struct GAEACTOR_UTILS_EXPORT tagMsgkeyFramesMap
{
    std::vector<char> m_msgkey;
    tagMsgkeyFrame m_frames;
    tagMsgkeyFramesMap()
    {
    }
};

struct GAEACTOR_UTILS_EXPORT tagTimeStampMsgkeyMap
{
    INT64 m_TimeStamp;
    std::vector<tagMsgkeyFramesMap> msgkeyFramesMap;
    INT64 m_timestampmsgindex;
    tagTimeStampMsgkeyMap()
    {
        m_TimeStamp = 0;
        m_timestampmsgindex = 0;
    }
};

struct GAEACTOR_UTILS_EXPORT tagParesFrames
{
    std::vector<tagTimeStampMsgkeyMap> m_paresData;
    INT64 m_sectionmsgindex;
    std::string m_decodepluginname;
    tagParesFrames()
    {
        m_sectionmsgindex = 0;
    }
    void reset()
    {
        m_sectionmsgindex = 0;
        m_paresData.clear();
    }
};


struct GAEACTOR_UTILS_EXPORT tagOriginalDataFileHeadRecordInfo{
    UINT64  m_iTotalFileValidDataMaxLen;
    UINT64  m_iCurrentFileValidDataMaxLenStart;
    UINT64  m_iCurrentFileValidDataMaxLenEnd;
    INT64 m_iTotalTimeStampStart;
    INT64 m_iCurrentFileTimeStampStart;
    INT64 m_iCurrentFileTimeStampEnd;
    UINT64  m_iTotalFrames;
    UINT64  m_iCurrentFileFramesStart;
    UINT64  m_iCurrentFileFramesEnd;
    int m_recordIndex;

    INT64 m_iallTimeStampStart;
    INT64 m_iallTimeStampEnd;
    tagOriginalDataFileHeadRecordInfo()
    {
        init();
    }
    void init()
    {
        m_iTotalFileValidDataMaxLen = 0;
        m_iCurrentFileValidDataMaxLenStart = 0;
        m_iCurrentFileValidDataMaxLenEnd = 0;
        m_iTotalTimeStampStart = 0;
        m_iCurrentFileTimeStampStart = 0;
        m_iCurrentFileTimeStampEnd = 0;
        m_iTotalFrames = 0;
        m_iCurrentFileFramesStart = 0;
        m_iCurrentFileFramesEnd = 0;
        m_recordIndex = 0;
        m_iallTimeStampStart = 0;
        m_iallTimeStampEnd = 0;
    }
    UINT64  getCurrentFileFrames() const
    {
        return m_iCurrentFileFramesEnd - m_iCurrentFileFramesStart;
    }

    UINT64  getCurrentFileValidDataMaxLen() const
    {
        return m_iCurrentFileValidDataMaxLenEnd - m_iCurrentFileValidDataMaxLenStart;
    }
};


class GAEACTOR_UTILS_EXPORT OriginalDataInputManager
{
public:
    enum ENUM_INPUTPUTSTORAGE_TYPE
    {
        ENUM_INPUTSTORAGE_TYPE_NULL,
        ENUM_INPUTSTORAGE_TYPE_SEND,
        ENUM_INPUTSTORAGE_TYPE_RECV,
        ENUM_INPUTSTORAGE_TYPE_SEND_COMPRESS,
        ENUM_INPUTSTORAGE_TYPE_RECV_COMPRESS
    };
    typedef std::function<bool (BYTE *pData, UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp,INT64 iGlobeFileReadValidDataPos,TIMESTAMP_TYPE iDataSendTimeStamp)> DATASOURCE_CALLBACK;
    OriginalDataInputManager();
    virtual ~OriginalDataInputManager(void);
    static bool getFileTimeStamp(const char * pchFilePath, tagOriginalDataFileHeadRecordInfo & recordInfo);
    static ENUM_INPUTPUTSTORAGE_TYPE getStorageType(const char * pchFilePath);
    void setReadSpeed(float readSpeed);
    float getReadSpeed();
    bool getBRunning();
    INT64 getCurrentReadDataTimeStamp();
    UINT64  jumpToDataPos(UINT64  iJumpDataPos);
    UINT64  jumpToDataMillisecondPos(UINT64  iJumpDataMillisecondPos);
    //返回 时间戳/二进制数据列表
    std::list<std::pair<INT64,std::vector<char>>> querySectionData(UINT64  iJumpDataMillisecondPosStart,UINT64  iJumpDataMillisecondPosEnd,bool bContainMax);
public:
    bool initialize(const char *pchFilePath, const char * pchFileName, DATASOURCE_CALLBACK pCallBack);
    bool clear();
    bool start();
    bool stop();
    OriginalDataInputManager::ENUM_INPUTPUTSTORAGE_TYPE getInputStorageType();

private:
    bool dealDataInputCallBack(BYTE *pData, UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp, INT64 iGlobeFileReadValidDataPos, TIMESTAMP_TYPE iDataSendTimeStamp);
private:
    bool m_bInitialize;
    DATASOURCE_CALLBACK m_pCallBack;
    OriginalDataInputBase *m_pFileDataInput;
    OriginalDataInputManager::ENUM_INPUTPUTSTORAGE_TYPE m_inputStorageType;
};
}

#endif
