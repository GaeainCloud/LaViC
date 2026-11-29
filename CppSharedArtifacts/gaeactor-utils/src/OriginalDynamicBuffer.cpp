#include "src/OriginalDynamicBuffer.h"

#include <iostream>
namespace stdutils
{
tagDataStorageDynamicBufferList::tagDataStorageDynamicBufferList()
{

}

tagDataStorageDynamicBufferList::~tagDataStorageDynamicBufferList()
{

}

int32_t tagDataStorageDynamicBufferList::PushBack(const BYTE *&pParam, int32_t iLen)
{
    if (pParam == nullptr || iLen<=0)
    {
        return -1;
    }
    OriMutexLocker locker(&m_mutexData);
    m_pDataBuffer.push_back(DATA_ARRAY());
    DATA_ARRAY &data_array = m_pDataBuffer.back();
    data_array.resize(iLen);
    memcpy(data_array.data(),pParam, iLen);
    return iLen;
}

DATA_ARRAYS tagDataStorageDynamicBufferList::getStorageData()
{
    OriMutexLocker locker(&m_mutexData);
#if 0
    DATA_ARRAYS ret_data_array = m_pDataBuffer;
    BYTE* p = &m_pDataBuffer.front().at(0);
    BYTE* p2 = &ret_data_array.front().at(0);
    printf("%p %p\n",p,p2);
#else
    DATA_ARRAYS ret_data_array;
//    BYTE* p = &m_pDataBuffer.front().data()[0];
    DATA_ARRAYS::iterator itor = m_pDataBuffer.begin();
    while(itor != m_pDataBuffer.end())
    {
        ret_data_array.push_back(std::move(*itor));
        itor++;
    }
//    BYTE* p2 = &ret_data_array.front().data()[0];
//    printf("%p %p\n",p,p2);
#endif
    m_pDataBuffer.clear();
    return ret_data_array;
}

bool tagDataStorageDynamicBufferList::isEmpty()
{
    OriMutexLocker locker(&m_mutexData);
    return m_pDataBuffer.empty();
}

tagDataStorageCircularBuffer::tagDataStorageCircularBuffer(UINT32 iCircularBufferLen)
    :iDataBufferLen(iCircularBufferLen)
{
    try
    {
        pDataBuffer = new BYTE[iDataBufferLen];
    }
    catch (...)
    {
        pDataBuffer = nullptr;
    }
    iDataBufferReadIndex = 0;
    iDataBufferWriteIndex = 1;
}

tagDataStorageCircularBuffer::~tagDataStorageCircularBuffer()
{
    if (pDataBuffer != nullptr)
    {
        delete []pDataBuffer;
        pDataBuffer = nullptr;
    }
    iDataBufferReadIndex = 0;
    iDataBufferWriteIndex = 1;
}

bool tagDataStorageCircularBuffer::PushBack(const BYTE * const pParam, UINT32 iLen, const TIMESTAMP_TYPE &iTimeStamp)
{
    if (pParam == nullptr || iLen<=0)
    {
        return false;
    }
    OriMutexLocker locker(&m_mutexData);
    if (( (iDataBufferLen + iDataBufferReadIndex - iDataBufferWriteIndex) % iDataBufferLen) < iLen)
    {
        return false;
    }

    if (iDataBufferWriteIndex+iLen <= iDataBufferLen)
    {
        memcpy((BYTE*)pDataBuffer+iDataBufferWriteIndex, (BYTE*)pParam, iLen);
    }
    else
    {
        memcpy((BYTE*)pDataBuffer+iDataBufferWriteIndex, \
            (BYTE*)pParam, iDataBufferLen-iDataBufferWriteIndex);
        memcpy((BYTE*)pDataBuffer,
               (BYTE*)pParam+(iDataBufferLen-iDataBufferWriteIndex), \
            iLen-(iDataBufferLen-iDataBufferWriteIndex));
    }
    iDataBufferWriteIndex += iLen;
    iDataBufferWriteIndex %= iDataBufferLen;
    return true;
}

bool tagDataStorageCircularBuffer::PopFront(BYTE * const pParam, UINT32 &iParamLen)
{
    if (pParam == nullptr || iParamLen == 0)
    {
        return false;
    }
    UINT32 iDealLen = iDataBufferLen/2; // 最大处理长度
    UINT32 iReadyDataLen = 0;
    OriMutexLocker locker(&m_mutexData);
    // 获取数据长度
    iReadyDataLen = (iDataBufferLen+iDataBufferWriteIndex - (iDataBufferReadIndex+1))%iDataBufferLen;
    if (iReadyDataLen<=0)
    {
        // 数据不够
        return false;
    }
    iDealLen = iReadyDataLen < iDealLen ? iReadyDataLen : iDealLen;

    iDealLen = iParamLen < iDealLen ? iParamLen : iDealLen;

    iParamLen = 0;
    if ((iDataBufferReadIndex+1+iDealLen) <= iDataBufferLen)
    {
        memcpy((BYTE*)pParam+iParamLen, (BYTE*)pDataBuffer+(iDataBufferReadIndex+1), iDealLen);
        iParamLen+=iDealLen;
    }
    else
    {
        memcpy((BYTE*)pParam+iParamLen,
               (BYTE*)pDataBuffer+(iDataBufferReadIndex+1), \
            iDataBufferLen-(iDataBufferReadIndex+1));
        iParamLen+=iDataBufferLen-(iDataBufferReadIndex+1);

        memcpy((BYTE*)pParam+iParamLen, \
            (BYTE*)pDataBuffer,
               iDealLen-(iDataBufferLen-(iDataBufferReadIndex+1)));
        iParamLen+=iDealLen-(iDataBufferLen-(iDataBufferReadIndex+1));
    }
    iDataBufferReadIndex += iDealLen;
    iDataBufferReadIndex %= iDataBufferLen;
    return true;
}

bool tagDataStorageCircularBuffer::isEmpty()
{
    UINT32 iReadyDataLen = 0;
    OriMutexLocker locker(&m_mutexData);
    // 获取数据长度
    iReadyDataLen = (iDataBufferLen+iDataBufferWriteIndex - (iDataBufferReadIndex+1))%iDataBufferLen;
    if (iReadyDataLen<=0)
    {
        // 数据不够
        return true;
    }
    return false;
}
}
