#include "AFSMoverBase.h"

AFSMoverBase::AFSMoverBase() {
    m_last_update_time = 0;
}

void AFSMoverBase::Update(double aSimTime)
{
    m_last_update_time = aSimTime;
}

void AFSMoverBase::pause(double aSimTime, double aUnpauseTime)
{
    m_unpause_time = aUnpauseTime;
}

void AFSMoverBase::unpause(double aSimTime, bool interrupt)
{

}

WsfRoute *AFSMoverBase::GetRoute()
{
    return nullptr;
}

const WsfRoute *AFSMoverBase::GetDefaultRoute() const
{
    return nullptr;
}

bool AFSMoverBase::GoToAltitude(double aSimTime, double aAltitude, double aClimbDiveRate, bool aKeepRoute)
{
    return false;
}

bool AFSMoverBase::ReturnToRoute(double aSimTime)
{
    return false;
}

bool AFSMoverBase::GoToClosestPoint(double aSimTime)
{
    return false;
}

bool AFSMoverBase::GoToLabel(double aSimTime, WsfStringId aLabelId)
{
    return false;
}

bool AFSMoverBase::GoToLocation(double aSimTime, double aLatitude, double aLongitude, double aAltitude)
{
    return false;
}

bool AFSMoverBase::GoToSpeed(double aSimTime, double aSpeed, double aLinearAccel, bool aKeepRoute)
{
    return false;
}

bool AFSMoverBase::TurnToHeading(double aSimTime, double aHeading, double aRadialAccel, WsfPath::TurnDirection aTurnDirection)
{
    return false;
}

bool AFSMoverBase::TurnToRelativeHeading(double aSimTime, double aHeadingChange, double aRadialAccel, WsfPath::TurnDirection aTurnDirection)
{
    return false;
}

bool AFSMoverBase::SetRoute(double aSimTime, const WsfRoute &aRoute)
{
    return false;
}

bool AFSMoverBase::UpdateRoute(double aSimTime, const WsfRoute &aRoute)
{
    return false;
}

bool AFSMoverBase::UpdateDefaultRoute()
{
    return false;
}

bool AFSMoverBase::GoToWaypoint(double aSimTime, unsigned int aDestination)
{
    return false;
}

bool AFSMoverBase::FindAndSetPath(double aSimTime, WsfGeoPoint *aStartPtr, WsfGeoPoint *aEndPtr)
{
    return false;
}

bool AFSMoverBase::ExecuteTriggers(double aSimTime, unsigned int aPointIndex)
{
    return false;
}

bool AFSMoverBase::GetFutureLocationWCS(double aSimTime, double aLocationWCS[])
{
    return false;
}

double AFSMoverBase::GetSpeed()
{
    return GetPlatform()->GetSpeed();
}
