#ifndef BASEDEF_H
#define BASEDEF_H
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <string.h>
#include "../../../base_define.h"
#include "OriginalByteArray.h"



enum ENUM_STORAGE_TYPE
{
    ENUM_STORAGE_TYPE_NULL,
    ENUM_STORAGE_TYPE_SEND,
    ENUM_STORAGE_TYPE_RECV,
    ENUM_STORAGE_TYPE_SEND_COMPRESS,
    ENUM_STORAGE_TYPE_RECV_COMPRESS
};


#define O_UNUSED(x) (void)x;

#define FILEVERSIONFLAG_VER_SZIE 8

#define FILEVERSIONFLAG_SZIE 16

#pragma pack(1)
typedef struct tagFileHeadRecordInfo{
    UINT64 m_iTotalFileValidDataMaxLen;
    UINT64 m_iCurrentFileValidDataMaxLenStart;
    UINT64 m_iCurrentFileValidDataMaxLenEnd;
    TIMESTAMP_TYPE m_iTotalTimeStampStart;
    TIMESTAMP_TYPE m_iCurrentFileTimeStampStart;
    TIMESTAMP_TYPE m_iCurrentFileTimeStampEnd;
    UINT64 m_iTotalFrames;
    UINT64 m_iCurrentFileFramesStart;
    UINT64 m_iCurrentFileFramesEnd;
    UINT32 m_recordIndex;
    tagFileHeadRecordInfo()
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
    }
    void createNewHead()
    {
        m_iCurrentFileValidDataMaxLenStart = m_iTotalFileValidDataMaxLen;
        m_iCurrentFileValidDataMaxLenEnd = 0;
        m_iCurrentFileTimeStampStart = m_iCurrentFileTimeStampEnd;
        m_iCurrentFileTimeStampEnd = 0;
        m_iCurrentFileFramesStart = m_iTotalFrames;
        m_iCurrentFileFramesEnd = 0;
        m_recordIndex++;
    }

    UINT64 getCurrentFileFrames() const
    {
        return m_iCurrentFileFramesEnd - m_iCurrentFileFramesStart;
    }

    UINT64 getCurrentFileValidDataMaxLen() const
    {
        return m_iCurrentFileValidDataMaxLenEnd - m_iCurrentFileValidDataMaxLenStart;
    }

    bool writeDataTimeStampToFile(TIMESTAMP_TYPE iTimeStampStart, TIMESTAMP_TYPE iTimeStampEnd)
    {
        if(m_iTotalTimeStampStart != iTimeStampStart)
        {
            if(m_iTotalTimeStampStart == 0)
            {
                m_iTotalTimeStampStart = iTimeStampStart;
                //创建新的头
                createNewHead();
                m_iCurrentFileTimeStampStart = m_iTotalTimeStampStart;
            }
        }

        if(m_iCurrentFileTimeStampEnd != iTimeStampEnd)
        {
            m_iCurrentFileTimeStampEnd = iTimeStampEnd;
        }
        return true;
    }

    static UINT32 getStructLen()
    {
        return sizeof (UINT64)*6+sizeof (TIMESTAMP_TYPE)*3+sizeof (UINT32);
    }
}FILEHEADRECORDINFO;

typedef struct tagFileHeadInfo{
    char m_chFileVersionFlag[FILEVERSIONFLAG_SZIE];
    FILEHEADRECORDINFO m_recordInfo;
    tagFileHeadInfo()
    {
        m_recordInfo.init();
        memset(m_chFileVersionFlag,0,sizeof (char)*FILEVERSIONFLAG_SZIE);
        m_chFileVersionFlag[0]='a';
        m_chFileVersionFlag[1]='o';
        m_chFileVersionFlag[2]='s';
        m_chFileVersionFlag[3]='s';
        m_chFileVersionFlag[4]='c';
        m_chFileVersionFlag[5]='i';
        m_chFileVersionFlag[6]='_';
        m_chFileVersionFlag[7]='V';
    }

    void createNewHead()
    {
        m_recordInfo.createNewHead();
    }
    
    ENUM_STORAGE_TYPE getStroageType()
    {
        ENUM_STORAGE_TYPE etype = ENUM_STORAGE_TYPE_NULL;
        if(m_chFileVersionFlag[8]=='0' &&
                m_chFileVersionFlag[9]=='0'  &&
                m_chFileVersionFlag[10]=='0' &&
                m_chFileVersionFlag[11]=='1' &&
                m_chFileVersionFlag[12]=='s' &&
                m_chFileVersionFlag[13]=='e' &&
                m_chFileVersionFlag[14]=='n' &&
                m_chFileVersionFlag[15]=='d')
        {
            etype = ENUM_STORAGE_TYPE_SEND; 
        }
        else if(m_chFileVersionFlag[8]=='0' &&
                m_chFileVersionFlag[9]=='0'  &&
                m_chFileVersionFlag[10]=='0' &&
                m_chFileVersionFlag[11]=='1' &&
                m_chFileVersionFlag[12]=='r' &&
                m_chFileVersionFlag[13]=='e' &&
                m_chFileVersionFlag[14]=='c' &&
                m_chFileVersionFlag[15]=='v')
        {
            
            etype = ENUM_STORAGE_TYPE_RECV; 
        }
        else if(m_chFileVersionFlag[8]=='0' &&
                m_chFileVersionFlag[9]=='1'  &&
                m_chFileVersionFlag[10]=='0' &&
                m_chFileVersionFlag[11]=='1' &&
                m_chFileVersionFlag[12]=='s' &&
                m_chFileVersionFlag[13]=='e' &&
                m_chFileVersionFlag[14]=='n' &&
                m_chFileVersionFlag[15]=='d')
        {

            etype = ENUM_STORAGE_TYPE_SEND_COMPRESS;
        }
        else if(m_chFileVersionFlag[8]=='0' &&
                m_chFileVersionFlag[9]=='1'  &&
                m_chFileVersionFlag[10]=='0' &&
                m_chFileVersionFlag[11]=='1' &&
                m_chFileVersionFlag[12]=='r' &&
                m_chFileVersionFlag[13]=='e' &&
                m_chFileVersionFlag[14]=='c' &&
                m_chFileVersionFlag[15]=='v')
        {

            etype = ENUM_STORAGE_TYPE_RECV_COMPRESS;
        }
        return etype;
    }
    
    void setStroageType(char * pHead)
    {
        memcpy(m_chFileVersionFlag+8,pHead+8,sizeof (char)*(FILEVERSIONFLAG_SZIE-FILEVERSIONFLAG_VER_SZIE));
    }

    UINT64 getCurrentFileFrames() const
    {
        return m_recordInfo.getCurrentFileFrames();
    }

    UINT64 getCurrentFileValidDataMaxLen() const
    {
        return m_recordInfo.getCurrentFileValidDataMaxLen();
    }

    bool writeDataTimeStampToFile(TIMESTAMP_TYPE iTimeStampStart, TIMESTAMP_TYPE iTimeStampEnd)
    {
        return m_recordInfo.writeDataTimeStampToFile(iTimeStampStart,iTimeStampEnd);
    }


    void setHeadInfoType(ENUM_STORAGE_TYPE eType)
    {
        switch (eType) {
        case ENUM_STORAGE_TYPE_SEND:
        {
            m_chFileVersionFlag[8]='0';
            m_chFileVersionFlag[9]='0';
            m_chFileVersionFlag[10]='0';
            m_chFileVersionFlag[11]='1';

            m_chFileVersionFlag[12]='s';
            m_chFileVersionFlag[13]='e';
            m_chFileVersionFlag[14]='n';
            m_chFileVersionFlag[15]='d';
        }
            break;
        case ENUM_STORAGE_TYPE_RECV:
        {
            m_chFileVersionFlag[8]='0';
            m_chFileVersionFlag[9]='0';
            m_chFileVersionFlag[10]='0';
            m_chFileVersionFlag[11]='1';
            
            m_chFileVersionFlag[12]='r';
            m_chFileVersionFlag[13]='e';
            m_chFileVersionFlag[14]='c';
            m_chFileVersionFlag[15]='v';
        }
            break;
        case ENUM_STORAGE_TYPE_SEND_COMPRESS:
        {
            m_chFileVersionFlag[8]='0';
            m_chFileVersionFlag[9]='1';
            m_chFileVersionFlag[10]='0';
            m_chFileVersionFlag[11]='1';

            m_chFileVersionFlag[12]='r';
            m_chFileVersionFlag[13]='e';
            m_chFileVersionFlag[14]='c';
            m_chFileVersionFlag[15]='v';
        }
            break;
        case ENUM_STORAGE_TYPE_RECV_COMPRESS:
        {
            m_chFileVersionFlag[8]='0';
            m_chFileVersionFlag[9]='1';
            m_chFileVersionFlag[10]='0';
            m_chFileVersionFlag[11]='1';

            m_chFileVersionFlag[12]='r';
            m_chFileVersionFlag[13]='e';
            m_chFileVersionFlag[14]='c';
            m_chFileVersionFlag[15]='v';
        }
            break;
        default:
        {
            m_chFileVersionFlag[12]='u';
            m_chFileVersionFlag[13]='n';
            m_chFileVersionFlag[14]='k';
            m_chFileVersionFlag[15]='n';
        }
            break;
        }
    }

    static UINT32 getStructLen()
    {
        return sizeof (char)*FILEVERSIONFLAG_SZIE+tagFileHeadRecordInfo::getStructLen();
    }

    static UINT32 getHeadVersionInfoLen()
    {
        return sizeof (char)*FILEVERSIONFLAG_VER_SZIE;
    }
}FILEHEAD_INFO;

typedef struct tagPackInfo{
    TIMESTAMP_TYPE m_iTimeStamp;
    UINT32 m_iDataLen;
    tagPackInfo()
    {
        m_iTimeStamp = 0;
        m_iDataLen = 0;
    }
    void setData(UINT32 pDataLen,TIMESTAMP_TYPE pTimeStamp)
    {
        m_iTimeStamp = pTimeStamp;
        m_iDataLen = pDataLen;
    }
    static UINT32 getStructLen()
    {
        return sizeof (TIMESTAMP_TYPE)+sizeof (UINT32);
    }

}PACK_INFO;



typedef struct tagPackInfoIndex{
    PACK_INFO m_packinfo;
    INT64 m_iFileOffsetPosStart;
    INT64 m_iFileOffsetPosEnd;
    UINT64 m_iFileDataStart;
    UINT64 m_iFileDataEnd;
    std::string m_filepath;
    bool m_bValid;
    UINT64 m_iFramesIndex;
    TIMESTAMP_TYPE m_iFileOffsetTimestamp;
    TIMESTAMP_TYPE m_iFileOffsetTimestampIntervelStart;
    TIMESTAMP_TYPE m_iFileOffsetTimestampIntervelEnd;
    tagPackInfoIndex()
    {
        m_iFileOffsetPosStart = 0;
        m_iFileOffsetPosEnd = 0;
        m_iFileDataStart = 0;
        m_iFileDataEnd = 0;
        m_bValid = false;
        m_filepath="";
        m_iFramesIndex = 0;
        m_iFileOffsetTimestamp = 0;
        m_iFileOffsetTimestampIntervelStart = 0;
        m_iFileOffsetTimestampIntervelEnd = 0;
    }
}PACK_INFO_INDEX;
#pragma pack()


#define USING_BINARY

#define BACKUP_DATA_SECURITY_CODE_BYTE  	0X7C
#define BACKUP_DATA_SECURITY_CODE_SHORT	0X7C8B
#define BACKUP_DATA_SECURITY_CODE_INT32	0X7C8B7A8B
#define BACKUP_DATA_SECURITY_CODE_INT64	0X7C8B7A8B7C8B7A8B

#endif
