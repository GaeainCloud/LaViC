#include "OriginalDataInputBase.h"
namespace originaldatastoragestd {
OriginalDataInputBase::OriginalDataInputBase()
    :m_bInitialize(false),
      m_pCallBack(nullptr)
{
}

OriginalDataInputBase::~OriginalDataInputBase(void)
{
	//this->Clear();
}

bool OriginalDataInputBase::initialize(DATAINPUT_CALLBACK pCallBack)
{
    if (pCallBack==nullptr)
    {
        return false;
    }
    m_pCallBack = std::move(pCallBack);

    if (!this->dealInitialize())
    {
        return false;
	}

    m_bInitialize = true;

    return true;
}

bool OriginalDataInputBase::clear()
{
	if (!m_bInitialize)
	{
        return true;
	}

    this->stop();

    m_bInitialize = false;

    return this->dealClear();
}

bool OriginalDataInputBase::start()
{
	if (!m_bInitialize)
    {
        return false;
	}
    return this->dealStart();
}

bool OriginalDataInputBase::stop()
{

	if (!m_bInitialize)
	{
        return true;
	}
    return this->dealStop();
}

void OriginalDataInputBase::setReadSpeed(float readSpeed)
{

}

float OriginalDataInputBase::getReadSpeed()
{
    return 0.0;
}

bool OriginalDataInputBase::getBRunning()
{
    return false;
}

INT64 OriginalDataInputBase::getCurrentReadDataTimeStamp()
{
    return 0;
}

UINT64 OriginalDataInputBase::jumpToDataPos(UINT64 iJumpDataPos)
{
    return 0;
}

UINT64 OriginalDataInputBase::jumpToDataMillisecondPos(UINT64 iJumpDataMillisecondPos)
{
    return 0;
}

std::list<std::pair<INT64, OriByteArray> > OriginalDataInputBase::querySectionData(UINT64 iqueryDataMillisecondPosStart, UINT64 iqueryDataMillisecondPosEnd,bool bExMax)
{
    return std::list<std::pair<INT64, OriByteArray> >();
}

ENUM_STORAGE_TYPE OriginalDataInputBase::getStroageType()
{
    return ENUM_STORAGE_TYPE_NULL;
}

bool OriginalDataInputBase::BackData(BYTE *pData, UINT32 iDataLen, INT64 iTimeStamp,INT64 iGlobeFileReadValidDataPos,TIMESTAMP_TYPE iDataSendTimeStamp)
{
	if (!m_bInitialize)
    {
        return false;
	}

    if (m_pCallBack == nullptr)
    {
        return false;
	}

    return m_pCallBack(pData, iDataLen, iTimeStamp,iGlobeFileReadValidDataPos,iDataSendTimeStamp);
}
}
