#ifndef ORIGINALDYNAMICBUFFER_H
#define ORIGINALDYNAMICBUFFER_H
#include <vector>
#include <list>
#include <tuple>
#include "../base_define.h"
#include "../gaeactor_utils_global.h"
#include "src/OriginalMutex.h"
namespace stdutils
{

#if 1
class GAEACTOR_UTILS_EXPORT DATA_ARRAY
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
#else
typedef   std::vector<BYTE> DATA_ARRAY;
#endif

typedef   std::list<DATA_ARRAY> DATA_ARRAYS;
struct GAEACTOR_UTILS_EXPORT tagDataStorageDynamicBufferList
{
    tagDataStorageDynamicBufferList();

    ~tagDataStorageDynamicBufferList();
    int32_t PushBack(const BYTE *&pParam,  int32_t iLen);

    DATA_ARRAYS getStorageData();

    bool isEmpty();

private:
    OriMutexLock m_mutexData;
    DATA_ARRAYS m_pDataBuffer;
};

typedef tagDataStorageDynamicBufferList DATA_STORAGE_DYNAMIC_BUFFER_LIST;

struct GAEACTOR_UTILS_EXPORT tagDataStorageCircularBuffer
{
    BYTE *pDataBuffer;
    const UINT32 iDataBufferLen;
    UINT32 iDataBufferReadIndex;
    UINT32 iDataBufferWriteIndex;
    OriMutexLock m_mutexData;
    tagDataStorageCircularBuffer(UINT32 iCircularBufferLen);
    ~tagDataStorageCircularBuffer();

    bool PushBack(const BYTE *const pParam, UINT32 iLen, const TIMESTAMP_TYPE &iTimeStamp);

    bool PopFront(BYTE *const pParam, UINT32 &iParamLen);
    bool isEmpty();
};
typedef tagDataStorageCircularBuffer DATA_STORAGE_CIRCULAR_BUFFER;
}
#endif
