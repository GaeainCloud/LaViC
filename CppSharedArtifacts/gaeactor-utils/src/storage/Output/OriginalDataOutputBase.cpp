#include "OriginalDataOutputBase.h"
namespace originaldatastoragestd {
OriginDataOutputBase::OriginDataOutputBase()
    :m_bInitialize(false)
{
}

OriginDataOutputBase::~OriginDataOutputBase(void)
{
    this->clear();
}

bool OriginDataOutputBase::initialize(UINT32 save_event_packs)
{
    if (!this->dealInitialize(save_event_packs))
    {
        return false;
    }
    m_bInitialize = true;
    return true;
}

bool OriginDataOutputBase::clear()
{
    this->stop();
    return this->dealClear();
}

bool OriginDataOutputBase::start()
{
    if (!m_bInitialize)
    {
        return false;
    }
    return this->dealStart();
}

bool OriginDataOutputBase::stop()
{
    return this->dealStop();
}

bool OriginDataOutputBase::inputData(const BYTE *const pData, UINT32 iDataLen, TIMESTAMP_TYPE iTimeStamp)
{
    if (!m_bInitialize)
    {
        return false;
    }
    return this->dealInputData(pData, iDataLen, iTimeStamp);
}

const char *OriginDataOutputBase::strFilePathName()
{
    return nullptr;
}

UINT64 OriginDataOutputBase::getTotalValidDataLength()
{
    return 0;
}

UINT64 OriginDataOutputBase::getStorageFrameCount()
{
    return 0;
}
}
