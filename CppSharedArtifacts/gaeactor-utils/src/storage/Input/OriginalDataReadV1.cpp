#include "OriginalDataReadV1.h"
#include "../../OriginalDir.h"
#define ONE_TIME_DATA_MAX_LEN		(10*1024*1024*2)
//#define SKIP_FILE_FIRST_PACK

namespace originaldatastoragestd {
OriginalDataReadV1::OriginalDataReadV1()
    :OriginalDataReadBase()
{

    m_bDataSecurity = false;

    m_iFileTotalLengh		=  FILEHEAD_INFO::getStructLen();
}

OriginalDataReadV1::~OriginalDataReadV1(void)
{
    m_bDataSecurity = false;
}

bool OriginalDataReadV1::getOneTimeDataMaxLen(UINT32 &iMaxLen)
{
	iMaxLen = ONE_TIME_DATA_MAX_LEN;

    return true;
}

bool OriginalDataReadV1::readFileHead()
{
    FILEHEAD_INFO filehead;
    if (m_iFileTotalLengh >FILEHEAD_INFO::getStructLen())
    {
        //读取文件头
        readFileData((char*)&filehead, FILEHEAD_INFO::getStructLen());
        //验证文件头标记的信息是否是版本信息
        if (memcmp(filehead.m_chFileVersionFlag, m_head.m_chFileVersionFlag, FILEHEAD_INFO::getHeadVersionInfoLen()) == 0)
        {
            //设置更新数据长度、数据起止时间戳（UTC）、文件版本信息
            m_head.m_recordInfo = filehead.m_recordInfo;
            m_head.setStroageType(filehead.m_chFileVersionFlag);
            m_bDataSecurity = false;
            return true;
        }
    }
    return false;
}

bool OriginalDataReadV1::readPackHead(PACK_INFO &packinfo,INT64& iFileLeaveLen)
{
    //获取剩余数据大小
    iFileLeaveLen = m_iFileTotalLengh - filePos();
    if (iFileLeaveLen >PACK_INFO::getStructLen())
    {
        //读取数据包包头
        readFileData((char*)&packinfo, PACK_INFO::getStructLen());
        if (m_bDataSecurity)
        {
           packinfo.m_iTimeStamp ^= BACKUP_DATA_SECURITY_CODE_INT32;
            packinfo.m_iDataLen ^= BACKUP_DATA_SECURITY_CODE_INT32;
        }

        if (packinfo.m_iTimeStamp < 0)
        {
            packinfo.m_iTimeStamp = 0;
        }
//        if (packinfo.m_iTimeStamp > 200)
//        {
//            packinfo.m_iTimeStamp = 200;
//        }
        return true;
    }
    return false;
}


bool OriginalDataReadV1::readPackData(BYTE *const  pDataBuffer,INT64& iFileLeaveLen,UINT32 iReadDataLen)
{
    //获取剩余数据大小
    iFileLeaveLen = m_iFileTotalLengh - filePos();
    if (iFileLeaveLen >= iReadDataLen)
    {
        //读取数据包数据
        readFileData((char*)pDataBuffer, iReadDataLen);
        if (m_bDataSecurity)
        {
            UINT32 i= 0;
            for (i=0 ; i<iReadDataLen ; i++)
            {
                pDataBuffer[i] ^= BACKUP_DATA_SECURITY_CODE_BYTE;
            }
        }
        //累计全局读取的数据长度，包头长度+包有效数据长度
        m_iGlobeFileReadedCount +=PACK_INFO::getStructLen()+iReadDataLen;
        return true;
    }
    return false;
}

bool OriginalDataReadV1::queryMillisecondPosIndex(UINT64 iqueryDataMillisecondPos, PACK_INFO_INDEX &indexItem,bool bExMax)
{
    auto queryindexStartItor = std::find_if(m_dataIndex.begin(),
                                       m_dataIndex.end(),
                                       [&](PACK_INFO_INDEX& keyItem)
    {
            if(bExMax)
            {
                return (keyItem.m_iFileOffsetTimestampIntervelStart <= iqueryDataMillisecondPos && keyItem.m_iFileOffsetTimestampIntervelEnd >= iqueryDataMillisecondPos);
            }
            return (keyItem.m_iFileOffsetTimestampIntervelStart <= iqueryDataMillisecondPos && keyItem.m_iFileOffsetTimestampIntervelEnd > iqueryDataMillisecondPos);
    });
    if(queryindexStartItor != m_dataIndex.end())
    {
        indexItem = *queryindexStartItor;
        //        if (canReadFile() && indexItem.m_bValid)
        if (indexItem.m_bValid)
        {
            return true;
        }
    }
    return false;
}



bool OriginalDataReadV1::readData(BYTE *const pDataBuffer, UINT32 &iDataLen, TIMESTAMP_TYPE &iTimeInterval,INT64 &iGlobeFileReadValidDataPos)
{
    if(m_fileName.empty())
    {
        return readDataFileIndex(pDataBuffer,iDataLen,iTimeInterval,iGlobeFileReadValidDataPos);
    }
    return readDataFileTarget(pDataBuffer,iDataLen,iTimeInterval, iGlobeFileReadValidDataPos);
}

UINT64 OriginalDataReadV1::jumpToDataPos(UINT64 iJumpDataPos, TIMESTAMP_TYPE &iDataSendTimeInterval,TIMESTAMP_TYPE &iPrePackDataSendTime)
{
    UINT64 bResult = 0;
    auto indexItor = std::find_if(m_dataIndex.begin(),
                                       m_dataIndex.end(),
                                       [&](PACK_INFO_INDEX& keyItem)
    {
            return (keyItem.m_iFileDataStart <= iJumpDataPos && keyItem.m_iFileDataEnd >= iJumpDataPos);
    });
    if(indexItor != m_dataIndex.end())
    {
        PACK_INFO_INDEX& indexItem = *indexItor;
        //        if (canReadFile() && indexItem.m_bValid)
        if (indexItem.m_bValid)
        {
            //偏移未见指针到指定包开始位置
            moveFilePos(indexItem.m_iFileOffsetPosStart);
            //累计已读数据(跳过数据)
            m_iGlobeFileReadedCount = indexItem.m_iFileOffsetPosStart - FILEHEAD_INFO::getStructLen();
            //累计已读数据(跳过数据)
            m_iGlobeFileReadValidDataPos = indexItem.m_iFileDataStart;
            bResult = indexItem.m_iFramesIndex;
            iDataSendTimeInterval  = indexItem.m_packinfo.m_iTimeStamp;
            iPrePackDataSendTime = indexItem.m_packinfo.m_iTimeStamp;
        }
    }
    return bResult;
}

UINT64 OriginalDataReadV1::jumpToDataMillisecondPos(UINT64 iJumpDataMillisecondPos,TIMESTAMP_TYPE &iDataSendTimeInterval,TIMESTAMP_TYPE &iPrePackDataSendTime)
{
    UINT64 bResult = 0;
    auto indexItor = std::find_if(m_dataIndex.begin(),
                                       m_dataIndex.end(),
                                       [&](PACK_INFO_INDEX& keyItem)
    {
            return (keyItem.m_iFileOffsetTimestampIntervelStart <= iJumpDataMillisecondPos && keyItem.m_iFileOffsetTimestampIntervelEnd >= iJumpDataMillisecondPos);
    });
    if(indexItor != m_dataIndex.end())
    {
        PACK_INFO_INDEX& indexItem = *indexItor;
//        if (canReadFile() && indexItem.m_bValid)
        if (indexItem.m_bValid)
        {
            //偏移未见指针到指定包开始位置
            moveFilePos(indexItem.m_iFileOffsetPosStart);
            //累计已读数据(跳过数据)
            m_iGlobeFileReadedCount = indexItem.m_iFileOffsetPosStart - FILEHEAD_INFO::getStructLen();
            //累计已读数据(跳过数据)
            m_iGlobeFileReadValidDataPos = indexItem.m_iFileDataStart;
            bResult = indexItem.m_iFramesIndex;
            iDataSendTimeInterval  = indexItem.m_packinfo.m_iTimeStamp;
            iPrePackDataSendTime = indexItem.m_packinfo.m_iTimeStamp;
        }
    }
    return bResult;
}

bool OriginalDataReadV1::querySectionData(UINT64 iqueryDataMillisecondPosStart, UINT64 iqueryDataMillisecondPosEnd, PACK_INFO_INDEX &indexItemStart, PACK_INFO_INDEX &indexItemEnd,bool bExMax)
{
     if(queryMillisecondPosIndex(iqueryDataMillisecondPosStart,indexItemStart,bExMax) &&
             queryMillisecondPosIndex(iqueryDataMillisecondPosEnd,indexItemEnd,bExMax))
     {
         //偏移未见指针到指定包开始位置
         moveFilePos(indexItemStart.m_iFileOffsetPosStart);
         //累计已读数据(跳过数据)
         m_iGlobeFileReadedCount = indexItemStart.m_iFileOffsetPosStart - FILEHEAD_INFO::getStructLen();
         //累计已读数据(跳过数据)
         m_iGlobeFileReadValidDataPos = indexItemStart.m_iFileDataStart;
         return true;
     }
     return false;
}

ENUM_STORAGE_TYPE OriginalDataReadV1::getStroageType()
{
    return m_head.getStroageType();
}

bool OriginalDataReadV1::initializeRead(const INT32 &iFileOffsetCount)
{
    if(m_fileName.empty())
    {
        return initializeReadFileIndex(iFileOffsetCount);
    }
    return initializeReadFileTarget();
}

bool OriginalDataReadV1::initializeReadFileTarget()
{
    //文件数据长度，去除头FILEHEAD_INFO的长度
    INT64 iFileLen = 0;
    FILEHEAD_INFO filehead;
    //全局读取数据长度计数
    m_iGlobeFileReadBeginPos = 0;
    PACK_INFO packinfo;
    //设置打开文件名
    if(openFile(std::string(m_filePath+"/"+m_fileName).c_str()))
    {
        //获取文件整体大小
        m_iFileTotalLengh = fileSize();
        //获取文件数据长度，去除头FILEHEAD_INFO的长度
        iFileLen = m_iFileTotalLengh-FILEHEAD_INFO::getStructLen();
        //判断文件是否存在非文件头的数据
        if (m_iFileTotalLengh > FILEHEAD_INFO::getStructLen())
        {
            //读取文件头
            readFileData((char *)&filehead, FILEHEAD_INFO::getStructLen());
            //验证文件头标记的信息是否是版本信息
            if (memcmp(filehead.m_chFileVersionFlag, m_head.m_chFileVersionFlag, FILEHEAD_INFO::getHeadVersionInfoLen()) == 0)
            {
                //设置更新数据长度、数据起止时间戳（UTC）、文件版本信息
                m_head.m_recordInfo = filehead.m_recordInfo;
                m_head.setStroageType(filehead.m_chFileVersionFlag);

                //文件加密标志
                m_bDataSecurity = false;

                //获取文件读偏移指针，偏移一个文件头FILEHEAD_INFO
                INT64 filepos = filePos();
                UINT64 iReadDataFileLen = 0;
                initializeReadFileTargetDataIndex(filehead,m_filePath+"/"+m_fileName,iReadDataFileLen);
                moveFilePos(filepos);
                //判断文件剩余数据内容的长度大于一个数据包包头
                if (m_iFileTotalLengh-filepos>PACK_INFO::getStructLen())
                {
                    //读取数据包包头
                    readFileData((char*)&packinfo, PACK_INFO::getStructLen());
                    //根据解密标识是否解密
                    if(m_bDataSecurity)
                    {
                        packinfo.m_iTimeStamp ^= BACKUP_DATA_SECURITY_CODE_INT32;
                        packinfo.m_iDataLen ^= BACKUP_DATA_SECURITY_CODE_INT32;
                    }
                    //获取文件读偏移指针，偏移一个文件头FILEHEAD_INFO+一个数据包包头PACK_INFO
                    filepos = filePos();
                    //判断文件剩余数据内容的长度大于等于一个数据包数据长度
                    if (m_iFileTotalLengh - filepos >= packinfo.m_iDataLen)
                    {
#ifdef SKIP_FILE_FIRST_PACK
                        //文件读偏移指针偏移，偏移一个文件头FILEHEAD_INFO+一个数据包包头PACK_INFO+一包数据长度
                        moveFilePos(filepos+packinfo.m_iDataLen);
                        //累计全局读取位置计数，一个数据包包头PACK_INFO+一包数据长度
                        m_iGlobeFileReadBeginPos += PACK_INFO::getStructLen()+packinfo.m_iDataLen;
                        //累计全局有效数据计数，一包数据长度
                        m_iGlobeFileReadValidDataPos += packinfo.m_iDataLen;
#else
                        m_iGlobeFileReadBeginPos = 0;
                        m_iGlobeFileReadValidDataPos = 0;
#endif
                    }
                    else
                    {
                        //累计全局读取位置计数，文件剩余数据长度，文件大小-(偏移一个文件头FILEHEAD_INFO+一个数据包包头PACK_INFO)
                        m_iGlobeFileReadBeginPos += m_iFileTotalLengh-filepos;
                        m_iGlobeFileReadValidDataPos += m_iFileTotalLengh-filepos;
                        moveFilePos(fileSize());
                    }
                }
            }
        }
        //关闭文件
        closeFile();
    }
    return true;
}

bool OriginalDataReadV1::initializeReadFileTargetDataIndex(const FILEHEAD_INFO & filehead, const std::string &filepath, UINT64 &iReadDataFileLen)
{
    m_dataIndex.clear();
    return initializeReadFileIndexDataIndex(filehead,filepath,iReadDataFileLen);
}

bool OriginalDataReadV1::readDataFileTarget(BYTE * const pDataBuffer, UINT32 &iDataLen, TIMESTAMP_TYPE &iTimeInterval, INT64 &iGlobeFileReadValidDataPos)
{
    if (pDataBuffer == nullptr || (!m_bInitialize))
    {
        return false;
    }

    //文件剩余大小
    INT64 iFileLeaveLen = 0;
    //成功读取数据的标识
    bool bReadedData = false;
    PACK_INFO packinfo;

    //文件已打开且可读取
    if (canReadFile())
    {
        //读取包头，返回文件剩余大小(包含该读取的包头长度)
        bool bReadPackHead = readPackHead(packinfo,iFileLeaveLen);
        if(bReadPackHead)
        {
            //根据包头信息中数据长度读取包数据，返回文件剩余大小(包含该读取的包数据长度)
            bool bReadPackData = readPackData(pDataBuffer,iFileLeaveLen,packinfo.m_iDataLen);
            if(bReadPackData)
            {
                //读取一包数据成功
                bReadedData = true;
            }
            else
            {
                //读取失败则累计该改文件剩余 数据长度，并关闭该文件的读取
                m_iGlobeFileReadedCount += iFileLeaveLen;
                closeFile();
            }
        }
        else
        {
            //读取失败则该文件剩余 数据长度，并关闭该文件的读取
            m_iGlobeFileReadedCount += iFileLeaveLen;
            closeFile();
        }
    }

    //数据尚未读取成功
    if (!bReadedData)
    {
        ///////////////////////////////////////////////////////////
        //首先验证文件头并获取将要打开的文件的数据长度
        //文件数据长度，去除头FILEHEAD_INFO的长度
        INT64 iFileLen = 0;
        //允许读取的文件数据长度，去除头FILEHEAD_INFO的长度
        INT64 iGlobeOpenedLen = 0;
        //设置打开文件名
        if(openFile(std::string(m_filePath+"/"+m_fileName).c_str()))
        {
            //获取文件整体大小
            m_iFileTotalLengh = fileSize();
            //获取文件数据长度，去除头FILEHEAD_INFO的长度
            iFileLen = m_iFileTotalLengh-FILEHEAD_INFO::getStructLen();
            //读取文件头
            if(readFileHead())
            {
                //设置允许读取的文件数据长度
                iGlobeOpenedLen += iFileLen;
            }
            //关闭打开的文件
            closeFile();
        }
        ///////////////////////////////////////////////////////////


        //判断是否还有数据可以支持读取，允许读取的文件数据长度是否大于（起始读取的文件大小+已经读取的文件大小）
        if (iGlobeOpenedLen > m_iGlobeFileReadBeginPos+m_iGlobeFileReadedCount)
        {
            //设置打开文件名
            if(openFile(std::string(m_filePath+"/"+m_fileName).c_str()))
            {
                //获取文件整体大小
                m_iFileTotalLengh = fileSize();
                //获取文件读取指针的偏移位置，起始读取的文件大小+已经读取的文件大小-(0)+文件头【此处得到的是文件头之后的位置】
                INT64 currentPos = m_iGlobeFileReadBeginPos+m_iGlobeFileReadedCount\
                        -(iGlobeOpenedLen - iFileLen)+FILEHEAD_INFO::getStructLen();
                //偏移文件读取指针
                moveFilePos(currentPos);

                //读取包头，返回文件剩余大小(包含该读取的包头长度)
                bool bReadPackHead = readPackHead(packinfo,iFileLeaveLen);
                if(bReadPackHead)
                {
                    //根据包头信息中数据长度读取包数据，返回文件剩余大小(包含该读取的包数据长度)
                    bool bReadPackData = readPackData(pDataBuffer,iFileLeaveLen,packinfo.m_iDataLen);
                    if(bReadPackData)
                    {
                        //读取一包数据成功
                        bReadedData = true;
                    }
                    else
                    {
                        //读取失败则累计该改文件剩余 数据长度，并关闭该文件的读取
                        m_iGlobeFileReadedCount += iFileLeaveLen;
                        closeFile();
                    }
                }
                else
                {
                    //读取失败则该文件剩余 数据长度，并关闭该文件的读取
                    m_iGlobeFileReadedCount += iFileLeaveLen;
                    closeFile();
                }
            }
        }
    }
    //更新读取的包的数据长度、时间间隔、全局有效数据计数
    iDataLen= packinfo.m_iDataLen;
    iTimeInterval=packinfo.m_iTimeStamp;
    iGlobeFileReadValidDataPos = m_iGlobeFileReadValidDataPos;
    return bReadedData;
}


bool OriginalDataReadV1::initializeReadFileIndex(const INT32 &iFileOffsetCount)
{
    if (iFileOffsetCount < 0)
    {
        return false;
    }

    INT64 iFileLen = 0;
    FILEHEAD_INFO filehead;

    m_iGlobeFileReadBeginPos = 0;
    m_iGlobeFileReadValidDataPos = 0;

    INT32 iFileFindedCount = 0;
    m_dataIndex.clear();
    stdutils::OriDir dir(m_filePath);
    std::vector<stdutils::OriDir::tagFileInfo> fileEntryList = dir.entryInfoList();
    UINT64 iReadDataFileLen = 0;
    for(auto fileinfo : fileEntryList)
    {
        if(fileinfo.isFile() &&  endwith(fileinfo.fileName(),FILE_SUFFIX))
        {
            if(openFile(fileinfo.absoluteFilePath().c_str()))
            {
                m_iFileTotalLengh = fileSize();
                if (m_iFileTotalLengh-FILEHEAD_INFO::getStructLen() > 0)
                {
                    readFileData((char *)&filehead, FILEHEAD_INFO::getStructLen());
                    initializeReadFileIndexDataIndex(filehead,fileinfo.absoluteFilePath(),iReadDataFileLen);
                }
                closeFile();
                m_iFileTotalLengh = 0;
            }

            if(iFileFindedCount < iFileOffsetCount)
            {
                if(openFile(fileinfo.absoluteFilePath().c_str()))
                {
                    iFileFindedCount++;
                    m_iFileTotalLengh = fileSize();
                    iFileLen = m_iFileTotalLengh-FILEHEAD_INFO::getStructLen();
                    if (iFileLen > 0)
                    {
                        readFileData((char *)&filehead, FILEHEAD_INFO::getStructLen());
                        m_iGlobeFileReadBeginPos += iFileLen;
                        m_iGlobeFileReadValidDataPos += filehead.getCurrentFileValidDataMaxLen();
                    }
                    closeFile();
                }
            }
        }
    }

    if(!m_dataIndex.empty())
    {
        std::vector<PACK_INFO_INDEX>::iterator itor =  m_dataIndex.begin();
        while((itor != m_dataIndex.end()) && ((itor+1) != m_dataIndex.end()))
        {
            std::vector<PACK_INFO_INDEX>::iterator itorNext = (itor+1);
            PACK_INFO_INDEX & currentItem = *itor;
            PACK_INFO_INDEX & nextItem = *itorNext;
            //当前包的相对于整体数据开始记录时间的间隔ms时间_结束【后一包的时间戳相对于整体数据开始记录时间时间间隔】
            currentItem.m_iFileOffsetTimestampIntervelEnd = nextItem.m_packinfo.m_iTimeStamp - filehead.m_recordInfo.m_iTotalTimeStampStart;
            itor++;
           itorNext = (itor+1);
        }
#if 0
         std::list<PACK_INFO_INDEX>::reverse_iterator lastitor = m_dataIndex.rbegin();
         if(lastitor != m_dataIndex.rend())
         {
             PACK_INFO_INDEX &last = *lastitor;
             //最后一包的相对于整体数据开始记录时间的间隔ms时间_结束
             last.m_iFileOffsetTimestampIntervelEnd = filehead.m_recordInfo.m_iCurrentFileTimeStampEnd - filehead.m_recordInfo.m_iTotalTimeStampStart;
         }
#else
        PACK_INFO_INDEX &last = m_dataIndex.back();
        //最后一包的相对于整体数据开始记录时间的间隔ms时间_结束
        last.m_iFileOffsetTimestampIntervelEnd = filehead.m_recordInfo.m_iCurrentFileTimeStampEnd - filehead.m_recordInfo.m_iTotalTimeStampStart+1;
#endif
    }

    if (iFileFindedCount < iFileOffsetCount)
    {
        return false;
    }
    return true;
}

bool OriginalDataReadV1::initializeReadFileIndexDataIndex(const FILEHEAD_INFO &filehead, const std::string &filepath,UINT64 &iReadDataFileLen)
{
    if (canReadFile())
    {
            INT64 iFileLen = m_iFileTotalLengh-FILEHEAD_INFO::getStructLen();
            INT64 iReadFileLen = 0;
            PACK_INFO packinfo;
            INT64 iFileLeaveLen = 0;
            INT64 filepos  = 0;
            PACK_INFO_INDEX packinfoindex;
            while (iReadFileLen < iFileLen)
            {
                //读取包头，返回文件剩余大小(包含该读取的包头长度)
                packinfoindex.m_iFileOffsetPosStart = filePos();
                packinfoindex.m_iFileDataStart = iReadDataFileLen;
                bool bReadPackHead = readPackHead(packinfoindex.m_packinfo,iFileLeaveLen);
                if(bReadPackHead)
                {
                    //根据包头信息中数据长度读取包数据，返回文件剩余大小(包含该读取的包数据长度)
                    filepos = filePos();
                    iFileLeaveLen = m_iFileTotalLengh - filepos;
                    if (iFileLeaveLen >= packinfoindex.m_packinfo.m_iDataLen)
                    {
                        moveFilePos(filepos+packinfoindex.m_packinfo.m_iDataLen);
                        iReadFileLen += PACK_INFO::getStructLen()+packinfoindex.m_packinfo.m_iDataLen;
                        iReadDataFileLen += packinfoindex.m_packinfo.m_iDataLen;
                        packinfoindex.m_bValid = true;
                    }
                    else
                    {
                        //读取失败则累计该改文件剩余 数据长度
                        iReadFileLen += iFileLeaveLen;
                        iReadDataFileLen += iFileLeaveLen;
                        packinfoindex.m_bValid = false;
                    }
                }
                else
                {
                    //读取失败则该文件剩余 数据长度
                    iReadFileLen += iFileLeaveLen;
                    iReadDataFileLen += iFileLeaveLen;
                    packinfoindex.m_bValid = false;
                }
                packinfoindex.m_iFileOffsetPosEnd = filePos();
                packinfoindex.m_iFileDataEnd = iReadDataFileLen;
                packinfoindex.m_iFileOffsetTimestamp = packinfoindex.m_packinfo.m_iTimeStamp;
                //当前包的相对于整体数据开始记录时间的间隔ms时间_开始
                packinfoindex.m_iFileOffsetTimestampIntervelStart = packinfoindex.m_packinfo.m_iTimeStamp - filehead.m_recordInfo.m_iTotalTimeStampStart;
                packinfoindex.m_filepath = filepath;
                packinfoindex.m_iFramesIndex = m_dataIndex.size()+1;
                m_dataIndex.push_back(packinfoindex);
            }
    }
    return true;
}

bool OriginalDataReadV1::readDataFileIndex(BYTE * const pDataBuffer, UINT32 &iDataLen, TIMESTAMP_TYPE &iTimeInterval, INT64 &iGlobeFileReadValidDataPos)
{
    if (pDataBuffer == nullptr || (!m_bInitialize))
    {
        return false;
    }

    INT64 iFileLeaveLen = 0;
    bool bReadedData = false;
    PACK_INFO packinfo;

    if (canReadFile())
    {
        bool bReadPackHead = readPackHead(packinfo,iFileLeaveLen);
        if(bReadPackHead)
        {
            bool bReadPackData = readPackData(pDataBuffer,iFileLeaveLen,packinfo.m_iDataLen);
            if(bReadPackData)
            {
                m_iGlobeFileReadValidDataPos += packinfo.m_iDataLen;
                bReadedData = true;
            }
            else
            {
                m_iGlobeFileReadedCount += iFileLeaveLen;
                closeFile();
            }
        }
        else
        {
            m_iGlobeFileReadedCount += iFileLeaveLen;
            closeFile();
        }
    }
    FILEHEAD_INFO filehead;

    if (!bReadedData)
    {
        INT64 iFileLen = 0;
        INT64 iGlobeOpenedLen = 0;
        stdutils::OriDir dir(m_filePath);
        std::vector<stdutils::OriDir::tagFileInfo> fileEntryList = dir.entryInfoList();
        for(auto fileinfo : fileEntryList)
        {
            if(!bReadedData && fileinfo.isFile() &&  endwith(fileinfo.fileName(), FILE_SUFFIX))
            {
                if(openFile(fileinfo.absoluteFilePath().c_str()))
                {
                    m_iFileTotalLengh = fileSize();
                    iFileLen = m_iFileTotalLengh-FILEHEAD_INFO::getStructLen();
                    if(readFileHead())
                    {
                        iGlobeOpenedLen += iFileLen;
                    }
                    closeFile();
                }


                if (iGlobeOpenedLen > m_iGlobeFileReadBeginPos+m_iGlobeFileReadedCount)
                {
                    if(openFile(fileinfo.absoluteFilePath().c_str()))
                    {
//                        m_iFileTotalLengh = fileSize();
                        INT64 currentPos = m_iGlobeFileReadBeginPos+m_iGlobeFileReadedCount\
                                -(iGlobeOpenedLen - iFileLen)+FILEHEAD_INFO::getStructLen();
                        moveFilePos(currentPos);

                        bool bReadPackHead = readPackHead(packinfo,iFileLeaveLen);
                        if(bReadPackHead)
                        {
                            bool bReadPackData = readPackData(pDataBuffer,iFileLeaveLen,packinfo.m_iDataLen);
                            if(bReadPackData)
                            {
                                m_iGlobeFileReadValidDataPos += packinfo.m_iDataLen;
                                bReadedData = true;
                            }
                            else
                            {
                                m_iGlobeFileReadedCount += iFileLeaveLen;
                                closeFile();
                            }
                        }
                        else
                        {
                            m_iGlobeFileReadedCount += iFileLeaveLen;
                            closeFile();
                        }
                    }
                }
            }
        }
    }

    iDataLen= packinfo.m_iDataLen;
    iTimeInterval=packinfo.m_iTimeStamp;
    iGlobeFileReadValidDataPos = m_iGlobeFileReadValidDataPos;
    return bReadedData;
}
}
