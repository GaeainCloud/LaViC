#include "OriginalDataReadBase.h"
#include "../../OriginalDir.h"

#ifdef USING_MAP_FILE
//系统分配粒度65536 得到50M，文件按此块大小进行内存映射读取
#define MEMORY_MAP_SIZE (8*100)
#endif

namespace originaldatastoragestd {
OriginalDataReadBase::OriginalDataReadBase()
    : m_filePath("")
    ,  m_fileName("")
    ,  m_iGlobeFileReadBeginPos(0)
    ,  m_iGlobeFileReadValidDataPos(0)
    ,  m_iGlobeFileReadedCount	(0)
    ,  m_bInitialize(false)
    #ifdef USING_MAP_FILE
    , m_pDataPtr(nullptr)
    , m_mapStart(0)
    , m_mapEnd(0)
    ,  m_currentReadPos(0)
    #endif
{
}

OriginalDataReadBase::~OriginalDataReadBase(void)
{
    this->clear();
}


bool OriginalDataReadBase::initialize(const char *pchFilePath, const char *pchFileName, INT32 iFileOffsetCount)
{
    if (pchFilePath == nullptr || iFileOffsetCount < 0)
	{
        return false;
	}
#ifdef WIN32
    m_filePath = stdutils::OriDir::toNativeSeparators(pchFilePath);
#else
    m_filePath = stdutils::OriDir::fromNativeSeparators(pchFilePath);
#endif
    if(pchFileName != nullptr )
    {
        m_fileName = pchFileName;
    }
	m_iGlobeFileReadBeginPos	= 0;
    m_iGlobeFileReadValidDataPos = 0;
	m_iGlobeFileReadedCount	= 0;
#ifdef USING_MAP_FILE
    m_pDataPtr = nullptr;
    m_mapStart = 0;
    m_mapEnd = 0;
    m_currentReadPos = 0;
#endif
    m_iFileSize = 0;
    m_bInitialize = this->initializeRead(iFileOffsetCount);

	return m_bInitialize;
}


bool OriginalDataReadBase::clear()
{
    m_bInitialize	= false;
    closeFile();
	m_iGlobeFileReadBeginPos	= 0;
    m_iGlobeFileReadValidDataPos = 0;
    m_iGlobeFileReadedCount	= 0;
    return true;
}

bool OriginalDataReadBase::getOneTimeDataMaxLen(UINT32 &iMaxLen)
{
    O_UNUSED(iMaxLen)
    return false;
}

bool OriginalDataReadBase::readData(BYTE * const pDataBuffer, UINT32 &iDataLen, TIMESTAMP_TYPE &iTimeInterval, INT64 &iGlobeFileReadValidDataPos)
{
    O_UNUSED(pDataBuffer)
    O_UNUSED(iDataLen)
    O_UNUSED(iTimeInterval)
    O_UNUSED(iGlobeFileReadValidDataPos)
    return false;
}

UINT64 OriginalDataReadBase::jumpToDataPos(UINT64 iJumpDataPos, TIMESTAMP_TYPE &iDataSendTimeInterval, TIMESTAMP_TYPE &iPrePackDataSendTime)
{
    return 0;
}

UINT64 OriginalDataReadBase::jumpToDataMillisecondPos(UINT64 iJumpDataMillisecondPos, TIMESTAMP_TYPE &iDataSendTimeInterval, TIMESTAMP_TYPE &iPrePackDataSendTime)
{
    return 0;
}

bool OriginalDataReadBase::querySectionData(UINT64 iqueryDataMillisecondPosStart, UINT64 iqueryDataMillisecondPosEnd, PACK_INFO_INDEX &indexItemStart, PACK_INFO_INDEX &indexItemEnd,bool bExMax)
{
    return false;
}

ENUM_STORAGE_TYPE OriginalDataReadBase::getStroageType()
{
    return ENUM_STORAGE_TYPE_NULL;
}

INT64 OriginalDataReadBase::readFileData(char *data, INT64 maxlen)
{
#ifdef USING_MAP_FILE
    INT64 ireadzie = 0;
    //判断本次读取是否
    if(m_currentReadPos >= m_mapStart && (m_currentReadPos + maxlen) <=  m_mapEnd)
    {
        int currentblockptrpos = m_currentReadPos - m_mapStart;
        memcpy(data,m_pDataPtr + currentblockptrpos ,maxlen);
        m_currentReadPos += maxlen;
        ireadzie = maxlen;
    }
    else
    {
        //旧块右边剩余读取，部分
        if(m_mapEnd>m_currentReadPos && m_currentReadPos >= m_mapStart)
        {
            ireadzie = m_mapEnd - m_currentReadPos;
            int currentblockptrpos = m_currentReadPos - m_mapStart;
            memcpy(data,m_pDataPtr + currentblockptrpos,ireadzie);
            m_currentReadPos += ireadzie;
        }
        INT64 leftsize = maxlen - ireadzie;
        //映射下一块
        int block = m_currentReadPos/(MEMORY_MAP_SIZE*stdutils::OriFileMMAP::getGranularitySize());
        INT64 offset = block*(MEMORY_MAP_SIZE*stdutils::OriFileMMAP::getGranularitySize());
        INT64 readNextSize = m_iFileSize - offset;
        INT64 size = readNextSize > (MEMORY_MAP_SIZE*stdutils::OriFileMMAP::getGranularitySize()) ? (MEMORY_MAP_SIZE*stdutils::OriFileMMAP::getGranularitySize()) : readNextSize;
        mapFile(offset,size);
        //新块左边读取剩余，部分
        if(m_currentReadPos >= m_mapStart && (m_currentReadPos + leftsize) <=  m_mapEnd)
        {
            int currentblockptrpos = m_currentReadPos - m_mapStart;
            memcpy(data+ireadzie,m_pDataPtr+currentblockptrpos,leftsize);
            m_currentReadPos += leftsize;
            ireadzie += leftsize;
        }
    }
    return ireadzie;
#else
    return  m_qFile.read(data, maxlen);
#endif
}

INT64 OriginalDataReadBase::filePos()
{
#ifdef USING_MAP_FILE
    return m_currentReadPos;
#else
    return  m_qFile.pos();
#endif
}

INT64 OriginalDataReadBase::fileSize()
{
#ifdef USING_MAP_FILE
    return m_iFileSize;
#else
    return m_qFile.size();
#endif
}

void OriginalDataReadBase::closeFile()
{
#ifdef USING_MAP_FILE
    if (m_qFile.isOpen())
    {
        unmapFile();
        m_qFile.close();
    }
    m_iFileSize = 0;
    m_pDataPtr = nullptr;
    m_mapStart = 0;
    m_mapEnd = 0;
    m_currentReadPos = 0;
#else
    if (m_qFile.isOpen())
    {
        m_qFile.close();
    }
#endif
}

bool OriginalDataReadBase::moveFilePos(INT64 offset)
{
#ifdef USING_MAP_FILE
    m_currentReadPos = offset;
    return true;
#else
    return  m_qFile.seek(offset);
#endif
}

bool OriginalDataReadBase::canReadFile()
{
#ifdef USING_MAP_FILE
    return m_qFile.isOpen() && m_qFile.isReadable() && m_pDataPtr;
#else
    return m_qFile.isOpen() && m_qFile.isReadable();
#endif
}

bool OriginalDataReadBase::openFile(const char *filename)
{
#ifdef USING_MAP_FILE
    m_qFile.setFileName(std::string(filename));
    bool bRet = m_qFile.open(stdutils::OriFileMMAP::E_OPEN_MODE_READONLY);

    if(bRet)
    {
        m_iFileSize = m_qFile.size();
        m_currentReadPos = 0;
        mapFile(0,(m_iFileSize <= (MEMORY_MAP_SIZE*stdutils::OriFileMMAP::getGranularitySize()))?m_iFileSize:(MEMORY_MAP_SIZE*stdutils::OriFileMMAP::getGranularitySize()));
    }
    return bRet;
#else
    m_qFile.setFileName(QString::fromStdString(std::string(filename)));
    return m_qFile.open(QIODevice::ReadOnly);
#endif
}

#ifdef USING_MAP_FILE
bool OriginalDataReadBase::mapFile(INT64 offset, INT64 size)
{
    unmapFile();
    m_mapStart = offset;
    m_mapEnd = offset+size;
//    UINT32 SS = stdutils::OriFileMMAP::getGranularitySize();
    m_pDataPtr = m_qFile.map(offset,size);
    return true;
}

bool OriginalDataReadBase::unmapFile()
{
    if (m_qFile.isOpen())
    {
        if(m_pDataPtr)
        {
             m_qFile.unmap(m_pDataPtr);
        }
    }
    m_pDataPtr = nullptr;
    return true;
}
#endif
bool OriginalDataReadBase::initializeRead(const INT32 &iFileOffsetCount)
{
    O_UNUSED(iFileOffsetCount)
    return false;
}
}

