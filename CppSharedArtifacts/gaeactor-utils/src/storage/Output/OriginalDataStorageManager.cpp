#include "OriginalDataStorageManager.h"
#include "OriginalDataStorageV1.h"
#include "../../OriginalThread.h"
#include "../../OriginalDateTime.h"
#include <iostream>
#include <list>

#define DATA_STORAGE_MAX_FRAMES_COUNT	30

namespace originaldatastoragestd {
#if 0
class DATA_ARRAY
{
public:
    DATA_ARRAY()
    {
        m_pData = nullptr;
        m_ilen = 0;
    }
    ~DATA_ARRAY()
    {
        if(m_pData)
        {
            delete []m_pData;
            m_pData = nullptr;
        }
        m_ilen = 0;
    }
    DATA_ARRAY(const DATA_ARRAY & other)
    {
        if(this != &other)
        {
            this->m_ilen = other.m_ilen;
            this->m_pData = new BYTE[other.m_ilen];
            memcpy(this->m_pData, other.m_pData, m_ilen*sizeof(BYTE));
        }
    }

    DATA_ARRAY(DATA_ARRAY && other)
    {
        if(this != &other)
        {
            this->m_ilen = other.m_ilen;
            this->m_pData = other.m_pData;
            other.m_pData = nullptr;
        }
    }

    BYTE * data() const
    {
        return m_pData;
    }

    UINT32 size() const
    {
        return m_ilen;
    }

    void resize(UINT32 ilen)
    {
        m_ilen = ilen;
        m_pData = new BYTE[ilen];
    }
private:
    BYTE *m_pData;
    UINT32 m_ilen;
};
#endif

typedef   std::vector<BYTE> DATA_ARRAY;
typedef   std::list<DATA_ARRAY> DATA_ARRAY_LIST;
typedef   std::list<std::tuple<UINT32, DATA_ARRAY>> DATA_ARRAYS;

typedef struct tagDataStorageDynamicBufferList
{
    tagDataStorageDynamicBufferList()
    {
        m_iValidateFrameCount = 0;
    }

    ~tagDataStorageDynamicBufferList()
    {
        m_iValidateFrameCount = 0;
    }

    void setFrameTimestamp(TIMESTAMP_TYPE iTimeStampStart, TIMESTAMP_TYPE iTimeStampEnd)
    {
        m_iTimeStampStart = iTimeStampStart;
        m_iTimeStampEnd = iTimeStampEnd;
    }

    void GetValidateFrameCount(UINT32& iGetStorageFrameCount, TIMESTAMP_TYPE &iTimeStampStart, TIMESTAMP_TYPE &iTimeStampEnd)
    {
        iGetStorageFrameCount = m_iValidateFrameCount;
        iTimeStampStart = m_iTimeStampStart;
        iTimeStampEnd = m_iTimeStampEnd;
    }

    bool PushBack(const BYTE *const pParam, const UINT32 &iLen, const TIMESTAMP_TYPE &iTimeStamp)
    {
        if (pParam == nullptr || iLen<=0)
        {
            return false;
        }
        stdutils::OriMutexLocker locker(&m_mutexData);
        m_pDataBuffer.push_back(std::tuple<UINT32, DATA_ARRAY>());
        PACK_INFO pack_info;
        pack_info.setData(iLen, iTimeStamp);
        std::tuple<UINT32, DATA_ARRAY> &data_buffer = m_pDataBuffer.back();
        UINT32 &datalen = std::get<0>(data_buffer);
        DATA_ARRAY &data_array = std::get<1>(data_buffer);
        datalen = iLen;
        data_array.resize(PACK_INFO::getStructLen() + iLen);
        UINT32 iParamLen = 0;
        memcpy((BYTE*)data_array.data()+iParamLen, &pack_info, PACK_INFO::getStructLen());
        iParamLen += PACK_INFO::getStructLen();
        memcpy((BYTE*)data_array.data()+iParamLen, (BYTE*)pParam, iLen);
        m_iValidateFrameCount++;
        return true;
    }


#if 1
    bool getStorageData(DATA_ARRAY &ret_data_array, UINT32 iNeedPopFrameCount, UINT32& iTotalLengh, UINT64& iTotalValidDataLengh)
    {
        stdutils::OriMutexLocker locker(&m_mutexData);
        iTotalLengh = getPopBuffersize(iNeedPopFrameCount);
        ret_data_array.resize(iTotalLengh);

        UINT32 iPopFrameReadSize = 0;
        UINT32 iPopFrameCount = 0;
        DATA_ARRAYS::iterator itor = m_pDataBuffer.begin();
        while (itor != m_pDataBuffer.end() &&
               iPopFrameCount < iNeedPopFrameCount &&
               iPopFrameReadSize < ret_data_array.size())
        {
            UINT32 &datalen = std::get<0>(*itor);
            DATA_ARRAY &data_array = std::get<1>(*itor);
            if(PACK_INFO::getStructLen() + datalen == data_array.size())
            {
                memcpy(ret_data_array.data()+iPopFrameReadSize, data_array.data(), data_array.size());
                iPopFrameReadSize += data_array.size();
                iPopFrameCount++;
                m_iValidateFrameCount--;
                iTotalValidDataLengh += datalen;
                itor = m_pDataBuffer.erase(itor);
                continue;
            }
            itor++;
            iPopFrameCount++;
        }
        return iPopFrameCount == 0 ? false : true;
    }
#else
    bool getStorageDataList(DATA_ARRAY_LIST&ret_data_array_list, UINT32 iNeedPopFrameCount, UINT32& iTotalLengh, UINT64& iTotalValidDataLengh)
    {
        stdutils::OriMutexLocker locker(&m_mutexData);
        iTotalLengh = 0;
        UINT32 iPopFrameCount = 0;
        DATA_ARRAYS::iterator itor = m_pDataBuffer.begin();
        while (itor != m_pDataBuffer.end() &&
               iPopFrameCount < iNeedPopFrameCount)
        {
            UINT32 &datalen = std::get<0>(*itor);
            DATA_ARRAY &data_array = std::get<1>(*itor);
            if(PACK_INFO::getStructLen() + datalen == data_array.size())
            {
                iTotalLengh += data_array.size();
                ret_data_array_list.push_back(std::move(data_array));
                iPopFrameCount++;
                m_iValidateFrameCount--;
                iTotalValidDataLengh += datalen;
                itor = m_pDataBuffer.erase(itor);
                continue;
            }
            itor++;
            iPopFrameCount++;
        }
        return iPopFrameCount == 0 ? false : true;
    }

    bool getStorageData(DATA_ARRAY &ret_data_array, UINT32 iNeedPopFrameCount, UINT32& iTotalLengh, UINT64& iTotalValidDataLengh)
    {
        stdutils::OriMutexLocker locker(&m_mutexData);
        iTotalLengh = getPopBuffersize(iNeedPopFrameCount);
        ret_data_array.resize(iTotalLengh);
        iTotalLengh = 0;
        UINT32 iPopFrameCount = 0;
        DATA_ARRAYS::iterator itor = m_pDataBuffer.begin();
        while (itor != m_pDataBuffer.end() &&
               iPopFrameCount < iNeedPopFrameCount)
        {
            UINT32 &datalen = std::get<0>(*itor);
            DATA_ARRAY &data_array = std::get<1>(*itor);
            if(PACK_INFO::getStructLen() + datalen == data_array.size())
            {
                iTotalLengh += data_array.size();
                DATA_ARRAY::iterator itor2 = data_array.begin();
                while (itor2 != data_array.end())
                {
                       ret_data_array.push_back(std::move(*itor2));
                       itor2++;
                }
                iPopFrameCount++;
                m_iValidateFrameCount--;
                iTotalValidDataLengh += datalen;
                itor = m_pDataBuffer.erase(itor);
                continue;
            }
            itor++;
            iPopFrameCount++;
        }
        return iPopFrameCount == 0 ? false : true;
    }
#endif
private:
    UINT32 getPopBuffersize(UINT32 iNeedPopFrameCount)
    {
        UINT32 iPopFrameSize = 0;
        UINT32 iPopFrameCount = 0;
        DATA_ARRAYS::const_iterator citor = m_pDataBuffer.cbegin();
        while (citor != m_pDataBuffer.cend() && iPopFrameCount < iNeedPopFrameCount)
        {
            const std::tuple<UINT32, DATA_ARRAY> & data_buffer = *citor;
            const UINT32 &datalen = std::get<0>(data_buffer);
            const DATA_ARRAY &data_array = std::get<1>(data_buffer);
            if(PACK_INFO::getStructLen() + datalen == data_array.size())
            {
                iPopFrameSize += data_array.size();
            }
            citor++;
            iPopFrameCount++;
        }
        return iPopFrameSize;
    }
private:
    stdutils::OriMutexLock m_mutexData;
    UINT32 m_iValidateFrameCount;
    DATA_ARRAYS m_pDataBuffer;
    TIMESTAMP_TYPE m_iTimeStampStart;
    TIMESTAMP_TYPE m_iTimeStampEnd;
}DATA_STORAGE_DYNAMIC_BUFFER_LIST;

//////////////////////////////////////////////////////////////////////////
OriginalDataStorageManager::OriginalDataStorageManager()
{
    m_pStorageThread				= nullptr;

    m_pDynamicListData            = nullptr;

    m_iPreDataTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStamp();
    m_pStorageData					= nullptr;

    m_bInitialize							= false;
    m_save_event_packs = DATA_STORAGE_MAX_FRAMES_COUNT;
}

OriginalDataStorageManager::~OriginalDataStorageManager(void)
{
    this->clear();
}

bool OriginalDataStorageManager::initialize(const std::string & pchFilePath,ENUM_STORAGE_TYPE eStorageType)
{
    if (pchFilePath.empty())
    {
        return false;
    }

    this->clear();
    {
        stdutils::OriMutexLocker locker(&m_mutexOperate);

        m_pStorageData = new OriginalDataStorageV1();

        if (!m_pStorageData->initialize(pchFilePath,eStorageType))
        {
            return false;
        }

        m_bExit = false;
        m_pStorageThread = new stdutils::OriThread(std::bind(&OriginalDataStorageManager::dealDataStorageThread, this, std::placeholders::_1),this);
        m_pStorageThread->start();
    }

    {
        m_iPreDataTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStamp();
        try
        {
            m_pDynamicListData = new DATA_STORAGE_DYNAMIC_BUFFER_LIST();
        }
        catch (...)
        {
            m_pDynamicListData = nullptr;
            return false;
        }
        m_bInitialize = true;
    }
    return true;
}

bool OriginalDataStorageManager::clear()
{
    if (!m_bInitialize)
    {
        return true;
    }
//    std::cout<<"WaitCondition wake up all"<<std::endl;
    m_bInitialize = false;
    {
        stdutils::OriMutexLocker locker1(&m_mutexOperate);

        if (m_pStorageThread != nullptr)
        {
            m_bExit = true;
#ifdef USING_STD_MUTEX
            fullCond.wakeAll();
#else
            m_mutex.lock();
            fullCond.wakeAll();
            m_mutex.unlock();
#endif
            delete m_pStorageThread;
        }
        UINT32 iGetStorageFrameCount = 0;
        TIMESTAMP_TYPE iTimeStampStart = 0;
        TIMESTAMP_TYPE iTimeStampEnd = 0;
        if(m_pDynamicListData)
        {
            this->m_pDynamicListData->GetValidateFrameCount(iGetStorageFrameCount, iTimeStampStart, iTimeStampEnd);
        }
        dealBufferToStorage(true,iGetStorageFrameCount,iTimeStampStart,iTimeStampEnd);

        if (m_pStorageData != nullptr)
        {
            m_pStorageData->clear();
            delete m_pStorageData;
            m_pStorageData = nullptr;
        }
    }
    m_iPreDataTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStamp();
    if (m_pDynamicListData != nullptr)
    {
        delete m_pDynamicListData;
        m_pDynamicListData = nullptr;
    }
    return true;
}

bool OriginalDataStorageManager::inputData( const BYTE *const pData,  UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp)
{
    if (!m_bInitialize)
    {
        return false;
    }

    if (pData == nullptr || iDataLen <= 0)
    {
        return false;
    }

    if (m_pDynamicListData == nullptr)
    {
        return false;
    }

    TIMESTAMP_TYPE iTimeInterval = iTimeStamp;
    m_iPreDataTimeStamp = iTimeStamp;
    bool bResult = false;
#ifdef USING_STD_MUTEX
    bResult = m_pDynamicListData->PushBack(pData, iDataLen, iTimeInterval);
    m_pDynamicListData->setFrameTimestamp(iTimeStamp, iTimeStamp);
    fullCond.wakeAll();
#else
    m_mutex.lock();
    bResult = m_pDynamicListData->PushBack(pData, iDataLen, iTimeInterval);
    m_pDynamicListData->setFrameTimestamp(iTimeStamp, iTimeStamp);
    fullCond.wakeOne();
    m_mutex.unlock();
#endif

    return bResult;
}

const char* OriginalDataStorageManager::strFilePathName()
{
    if(nullptr == m_pStorageData)
    {
        return nullptr;
    }
    return m_pStorageData->strFilePathName();
}

UINT64 OriginalDataStorageManager::getTotalValidDataLength()
{
    if(nullptr == m_pStorageData)
    {
        return 0;
    }
    return m_pStorageData->getTotalValidDataLength();
}

UINT64 OriginalDataStorageManager::getStorageFrameCount()
{
    if(nullptr == m_pStorageData)
    {
        return 0;
    }
    return m_pStorageData->getStorageFrameCount();
}

void OriginalDataStorageManager::set_save_event_packs(UINT32 save_event_packs)
{
    m_save_event_packs = save_event_packs <= 0 ? 1 : save_event_packs;
}

bool OriginalDataStorageManager::dealStorage()
{
#ifdef USING_STD_MUTEX
    UINT32 iGetStorageFrameCount = 0;
    TIMESTAMP_TYPE iTimeStampStart = 0;
    TIMESTAMP_TYPE iTimeStampEnd = 0;
    if (this->m_pDynamicListData)
    {
        this->m_pDynamicListData->GetValidateFrameCount(iGetStorageFrameCount, iTimeStampStart, iTimeStampEnd);
    }
	while (iGetStorageFrameCount <= 0 && !m_bExit)
    {
        fullCond.wait(&m_mutex);
        if (this->m_pDynamicListData)
        {
            this->m_pDynamicListData->GetValidateFrameCount(iGetStorageFrameCount, iTimeStampStart, iTimeStampEnd);
        }
    }
    dealBufferToStorage(false,iGetStorageFrameCount,iTimeStampStart,iTimeStampEnd);
    stdutils::OriDateTime::sleep(1);
#else
    UINT32 iGetStorageFrameCount = 0;
    TIMESTAMP_TYPE iTimeStampStart = 0;
    TIMESTAMP_TYPE iTimeStampEnd = 0;
    if (this->m_pDynamicListData)
    {
        this->m_pDynamicListData->GetValidateFrameCount(iGetStorageFrameCount, iTimeStampStart, iTimeStampEnd);
    }
    m_mutex.lock();
    while (iGetStorageFrameCount <= 0 && !m_bExit)
    {
        std::cout<<"WaitCondition wait"<<std::endl;
        fullCond.wait(&m_mutex);
	    if (this->m_pDynamicListData)
	    {
	        this->m_pDynamicListData->GetValidateFrameCount(iGetStorageFrameCount, iTimeStampStart, iTimeStampEnd);
	    }
    }
    dealBufferToStorage(false,iGetStorageFrameCount,iTimeStampStart,iTimeStampEnd);
    m_mutex.unlock();
    stdutils::OriDateTime::sleep(1);
#endif
    return true;
}

void OriginalDataStorageManager::dealBufferToStorage(bool bSaveAll,
                                                     UINT32 iGetStorageFrameCount,
                                                     TIMESTAMP_TYPE iTimeStampStart,
                                                     TIMESTAMP_TYPE iTimeStampEnd)
{
    UINT32 iNeedStorageFrameCount = bSaveAll ? 0 : m_save_event_packs;
    if (this->m_pStorageData != nullptr \
        && !this->m_pStorageData->writeDataTimeStamp(bSaveAll ? (iTimeStampStart + 1) : iTimeStampStart, bSaveAll ? (iTimeStampEnd + 1) : iTimeStampEnd))
    {
    }

    if (iGetStorageFrameCount > 0 && iGetStorageFrameCount >= iNeedStorageFrameCount)
    {
        UINT32 iStorageFrameCount  = bSaveAll ? iGetStorageFrameCount : iNeedStorageFrameCount;
        UINT32 iTotalLengh = 0;
        UINT64 iTotalValidDataLengh = 0;
        if(this->m_pDynamicListData)
        {
#if 1
            DATA_ARRAY data_array;
            if(this->m_pDynamicListData->getStorageData(data_array, iStorageFrameCount, iTotalLengh, iTotalValidDataLengh))
            {
                UINT32 iTotalLenghTmp  = data_array.size();
                BYTE *pCurrentData = (BYTE*)data_array.data();
                if (pCurrentData && iTotalValidDataLengh != 0 &&
                        this->m_pStorageData != nullptr)
                {
                    this->m_pStorageData->writeDataInfoToFile(iTotalValidDataLengh,iStorageFrameCount,iTotalLengh);
                    this->m_pStorageData->writeData(pCurrentData, iTotalLenghTmp);
                }
            }
#else
            DATA_ARRAY_LIST data_array_list;
            if(this->m_pDynamicListData->getStorageDataList(data_array_list, iStorageFrameCount, iTotalLengh, iTotalValidDataLengh))
            {
                this->m_pStorageData->writeDataInfoToFile(iTotalValidDataLengh,iStorageFrameCount,iTotalLengh);
                if (iTotalValidDataLengh != 0 &&
                        this->m_pStorageData != nullptr)
                {
                DATA_ARRAY_LIST::const_iterator citor = data_array_list.cbegin();
                while (citor != data_array_list.cend())
                {
                    UINT32 iTotalLenghTmp  = citor->size();
                    BYTE *pCurrentData = (BYTE*)citor->data();
                    if (pCurrentData)
                    {
                        this->m_pStorageData->writeData(pCurrentData, iTotalLenghTmp);
                    }
                    citor++;
                }
                }
            }
#endif
        }
    }
}

bool OriginalDataStorageManager::dealDataStorageThread(void * const pParam)
{
    this->dealStorage();
    return true;
}
}
