#include "OriginalDataStorageV1.h"
#include "../../OriginalDir.h"
#include "../../OriginalDateTime.h"

#ifdef WIN32
#include<Windows.h>
#else
#endif

namespace originaldatastoragestd {
OriginalDataStorageV1::OriginalDataStorageV1()
    : OriginalDataStorageBase()
{
}

OriginalDataStorageV1::~OriginalDataStorageV1()
{
}

bool OriginalDataStorageV1::writeDataToFile(const BYTE * pData, UINT32 iDataLen)
{
    if (iDataLen <= 0 || pData == nullptr)
    {
        return false;
    }
    bool bWrited = false;
    UINT64 iFileCurrentLen = 0;
    if(m_oFile.isOpen() && m_oFile.isWritable())
    {
        iFileCurrentLen = (UINT64)m_oFile.size();
        if (m_iMaxFileDataLen - iFileCurrentLen <= iDataLen)
        {
            m_oFile.close();
        }
        else
        {
            writeDataHeadToFile(true);
            write(pData, iDataLen);
//            std::cout<<"write data "<<iDataLen<<std::endl;

            bWrited = true;
        }
    }

    if (bWrited)
    {
        return true;
    }
    stdutils::OriDir dir(m_filePath);
    if(!dir.exists())
    {
        if(!dir.mkpath(m_filePath))
        {
            return false;
        }
    }
#ifdef WIN32
        ULARGE_INTEGER ulFreeBytesAvailable;
        ULARGE_INTEGER ulTotalNumberOfBytes;
        ULARGE_INTEGER ulTotalNumberOfFreeBytes;

        BOOL bResult = ::GetDiskFreeSpaceEx(StringToWString(m_filePath).c_str(), &ulFreeBytesAvailable, \
            &ulTotalNumberOfBytes, &ulTotalNumberOfFreeBytes);
        if (!bResult)
        {
            return false;
        }
        if (ulFreeBytesAvailable.QuadPart < m_iMaxFileDataLen*3)
        {
            return false;
        }
#else
#endif
    std::string strFilePathName;
    m_head.setHeadInfoType(m_eStorageType);
    switch (m_eStorageType)
    {
    case ENUM_STORAGE_TYPE_SEND:
        {
            strFilePathName = m_filePath+"/send_"+stdutils::OriDateTime::currentDateTime().toString() + FILE_SUFFIX;
        }
        break;
    case ENUM_STORAGE_TYPE_RECV:
        {
              strFilePathName = m_filePath+"/recv_"+stdutils::OriDateTime::currentDateTime().toString() + FILE_SUFFIX;
        }
        break;
    case ENUM_STORAGE_TYPE_SEND_COMPRESS:
        {
            strFilePathName = m_filePath+"/send_compress"+stdutils::OriDateTime::currentDateTime().toString() + FILE_SUFFIX;
        }
        break;
    case ENUM_STORAGE_TYPE_RECV_COMPRESS:
        {
              strFilePathName = m_filePath+"/recv_compress"+stdutils::OriDateTime::currentDateTime().toString() + FILE_SUFFIX;
        }
        break;
    default:
        {
            strFilePathName = m_filePath+"/"+stdutils::OriDateTime::currentDateTime().toString() + FILE_SUFFIX;
        }
        break;
    }
    std::cout<<strFilePathName<<std::endl;
    m_strFilePathName = strFilePathName;
    m_oFile.setFileName(strFilePathName);
   if(m_oFile.exists())
   {
       if (!m_oFile.open((stdutils::OriFile::E_OPEN_MODE)(stdutils::OriFile::E_OPEN_MODE_WRITEONLY|stdutils::OriFile::E_OPEN_MODE_TRUNCATE)))
       {
           return false;
       }
   }
   else
   {
       if (!m_oFile.open((stdutils::OriFile::E_OPEN_MODE)(stdutils::OriFile::E_OPEN_MODE_WRITEONLY|stdutils::OriFile::E_OPEN_MODE_TRUNCATE)))
       {
           return false;
       }
   }

   writeDataHeadToFile(false);

    iFileCurrentLen = (UINT64)m_oFile.size();
    if (m_iMaxFileDataLen - iFileCurrentLen <= iDataLen)
    {
        m_oFile.close();
    }
    else
    {
        write(pData, iDataLen);
//        std::cout<<"write data "<<iDataLen<<std::endl;
        bWrited = true;
    }

    if (!bWrited)
    {
        return false;
    }

    return true;
}

bool OriginalDataStorageV1::writeDataTimeStampToFile(TIMESTAMP_TYPE iTimeStampStart, TIMESTAMP_TYPE iTimeStampEnd)
{
    return m_head.writeDataTimeStampToFile(iTimeStampStart,iTimeStampEnd);
}

bool OriginalDataStorageV1::writeDataInfoToFile(UINT64 iTotalValidDataLengh, UINT32 iStorageFrameCount, UINT32 iReadyToWriteLengh)
{
    OriginalDataStorageBase::writeDataInfoToFile(iTotalValidDataLengh,iStorageFrameCount,iReadyToWriteLengh);
    //判断是否将要切割新文件
    if(m_oFile.isOpen() && m_oFile.isWritable())
    {
        if (m_iMaxFileDataLen - (UINT64)m_oFile.size() <= iReadyToWriteLengh)
        {
            //创建新的头
            m_head.createNewHead();
        }
    }

    m_head.m_recordInfo.m_iTotalFileValidDataMaxLen += iTotalValidDataLengh;
    m_head.m_recordInfo.m_iTotalFrames += iStorageFrameCount;

    m_head.m_recordInfo.m_iCurrentFileValidDataMaxLenEnd = m_head.m_recordInfo.m_iTotalFileValidDataMaxLen;
    m_head.m_recordInfo.m_iCurrentFileFramesEnd = m_head.m_recordInfo.m_iTotalFrames ;

    return true;
}

bool OriginalDataStorageV1::writeDataHeadToFile(bool bResetSeek)
{
    if(m_oFile.isOpen() && m_oFile.isWritable())
    {
        INT64 pos = m_oFile.pos();
        m_oFile.seek(0);
       write((const BYTE *)&m_head, FILEHEAD_INFO::getStructLen());
        if(bResetSeek)
        {
            m_oFile.seek(pos);
        }
//        std::cout<<"write head "<< FILEHEAD_INFO::getStructLen()<<std::endl;
    }
    return true;
}

void OriginalDataStorageV1::write(const BYTE *pData, UINT32 iDataLen)
{
    m_oFile.write((const char *)pData, iDataLen);
    m_oFile.flush();
}
}


