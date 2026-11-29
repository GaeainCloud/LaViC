#include "AFSRouteMover.h"
#include "UtEntity.hpp"

AFSRouteMover::AFSRouteMover() {
    mUpdating = false;
    mTargetIndex = 0;
    mProcessPointStage = 0;
}

void AFSRouteMover::Update(double aSimTime)
{
    if (mUpdating)
    {
        return;
    }
    mUpdating = true;
    double dt = aSimTime - GetLastUpdateTime();
    if(dt > 0){

        if (mUnpauseTime > 0.0 && mUnpauseTime < aSimTime)
        {
            mUnpauseTime = 0.0;
            ProcessNextPoint(aSimTime);
        }

        UpdatePosition(aSimTime);
        AFSMoverBase::Update(aSimTime);
    }
    mUpdating = false;

}

void AFSRouteMover::WaypointReached(double aSimTime)
{
    ProcessNextPoint(aSimTime);
}

void AFSRouteMover::SetRouteComputer(WsfRouteComputer *aRouteComputerPtr)
{
    mRouteComputerPtr = aRouteComputerPtr;
}

bool AFSRouteMover::GoToLabel(double aSimTime, WsfStringId aLabelId)
{
    bool found = false;
    for (unsigned int i = 0; i < mRoute.GetSize(); ++i)
    {
        if (mRoute[i].GetLabelId() == aLabelId)
        {
            GoToWaypoint(aSimTime, i);
            found = true;
            break;
        }
    }
    return found;
}

bool AFSRouteMover::GoToWaypoint(double aSimTime, unsigned int aDestination)
{
    int destination = aDestination;
    if (destination >= int(mRoute.GetSize()))
    {
        destination = mRoute.GetSize() - 1;
    }
    if (destination != mTargetIndex)
    {
        RouteChanged();
        mTargetIndex = destination;
        SetGuidanceTo(mRoute[mTargetIndex]);
        DoAdvanceToNextWaypoint(aSimTime);
    }
    return true;
}

bool AFSRouteMover::GoToClosestPoint(double aSimTime)
{
    unsigned int closestIndex    = 0;
    double       closestDSquared = UtMath::cDOUBLE_MAX;

    double curLocWCS[3];
    // to fix: get current location with dynamics
    // GetPlatform()->GetLocationWCS(curLocWCS);

    double testDSquared;
    double testWCS[3];
    double diffWCS[3];
    for (unsigned int i = 0; i != mRoute.GetSize(); ++i)
    {
        const WsfWaypoint& wp = mRoute[i];
        if (wp.GetPointType() & WsfWaypoint::cLATITUDE_AND_LONGITUDE)
        {
            UtEntity::ConvertLLAToWCS(wp.GetLat(), wp.GetLon(), wp.GetAlt(), testWCS);
            UtVec3d::Subtract(diffWCS, testWCS, curLocWCS);
            testDSquared = UtVec3d::MagnitudeSquared(diffWCS);
            if (testDSquared < closestDSquared)
            {
                closestIndex    = i;
                closestDSquared = testDSquared;
            }
        }
    }

    if (closestDSquared < UtMath::cDOUBLE_MAX)
    {
        GoToWaypoint(aSimTime, closestIndex);
    }
    return true;
}

void AFSRouteMover::RouteChanged()
{
    mProcessPointStage = -1;
}

void AFSRouteMover::DoAdvanceToNextWaypoint(double aSimTime)
{
    const WsfWaypoint& targetPoint    = mRoute[mTargetIndex];
    unsigned int       nextPointIndex = GetNextWaypointIndex(mTargetIndex);
    const WsfWaypoint* nextPointPtr   = nullptr;
    if (nextPointIndex < mRoute.GetSize())
    {
        nextPointPtr = &mRoute[nextPointIndex];
    }
    AdvanceToNextWaypoint(aSimTime, targetPoint, nextPointPtr);
}

int AFSRouteMover::GetNextWaypointIndex(int aPointIndex)
{
    const WsfWaypoint& targetPoint = mRoute[aPointIndex];
    int                targetIndex = aPointIndex + 1;
    WsfStringId        gotoLabel   = targetPoint.GetGotoId();
    if (gotoLabel != 0)
    {
        int gotoIndex = mRoute.GetWaypointIndexAt(gotoLabel);
        if (gotoIndex < int(mRoute.GetSize()))
        {
            targetIndex = gotoIndex;
        }
    }
    return targetIndex;
}

bool AFSRouteMover::ProcessNextPoint(double aSimTime)
{
    while (ProcessNextPointStage(aSimTime))
    {
    }
    return mProcessPointStage == -1;
}

bool AFSRouteMover::ProcessNextPointStage(double aSimTime)
{
    bool advanced   = true;
    int  startStage = mProcessPointStage;

    if (mProcessPointStage <= 0) // Switch target stage
    {
        // if (IsPaused())
        // {
        //     advanced = false;
        // }
        // else
        if (mTargetIndex < (int)mRoute.GetSize())
        {
            int newTargetIndex = GetNextWaypointIndex(mTargetIndex);
            if (int(mRoute.GetSize()) > newTargetIndex)
            {
                mCurrentIndex = mTargetIndex;
                mTargetIndex  = newTargetIndex;
                SetGuidanceFrom(mRoute[mCurrentIndex]);
                SetGuidanceTo(mRoute[mTargetIndex]);
            }
            else
            {
                mCurrentIndex = mTargetIndex;
                mTargetIndex  = newTargetIndex;
            }
            mProcessPointStage = 1;
        }
        else
        {
            // It's possible to have an invalid target index.
            // This prevents executing triggers on the last point more than once
            mProcessPointStage = 2;
        }
    }
    else if (mProcessPointStage == 1) // Triggers stage
    {
        ++mProcessPointStage;
        // 执行部分脚本
        // ExecuteTriggers(aSimTime, mCurrentIndex);
    }
    else if (mProcessPointStage == 2) // Pause Stage
    {
        ++mProcessPointStage;
        WsfWaypoint& currentPoint = mRoute[mCurrentIndex];
        if (currentPoint.GetPauseTime() > 0.0)
        {
            // Waypoint contains a pause, wait until end of pause to execute remaining stages
            pause(aSimTime, aSimTime + currentPoint.GetPauseTime());
            advanced = false;
        }
    }
    else if (mProcessPointStage == 3) // Final stage, go to next waypoint or End of path.
    {
        mProcessPointStage        = -1;
        WsfWaypoint& currentPoint = mRoute[mCurrentIndex];
        if (int(mRoute.GetSize()) > mTargetIndex)
        {
            DoAdvanceToNextWaypoint(aSimTime);
        }
        else
        {
            // 暂时不考虑结束的情况
            ExecuteEndOfPath(aSimTime, currentPoint);
            // WsfObserver::MoverPathEnded(GetSimulation())(aSimTime, this);
        }
        advanced = false;
    }
    // If the state is changed by a callback, this prevents executing the remainder stages
    advanced = advanced && (mProcessPointStage > startStage);
    return advanced;
}

void AFSRouteMover::ExecuteEndOfPath(double aSimTime, const WsfWaypoint &aEndPoint)
{
    WsfPath::EndPath endOfPathOption = aEndPoint.GetEndOfPathOption();
    if (endOfPathOption == WsfPath::cEP_MOVER_DEFAULT)
    {
        endOfPathOption = mEndOfPath;
    }
    if (endOfPathOption == WsfPath::cEP_EXTRAPOLATE)
    {
        bool computedRoute = false;
        if (mRouteComputerPtr != nullptr && GetRouteComputer()->GetEnabled())
        {
            // computedRoute = mRouteComputerPtr->ComputeExtrapolate(*this, mRoute);
        }
        if (computedRoute)
        {
            UpdateRoute(aSimTime, mRoute);
        }
        else
        {
            SetGuidanceFrom(aEndPoint);
            double heading = 0;
            if (aEndPoint.GetHeading() != WsfPath::cDOUBLE_NOT_SET && (aEndPoint.GetPointType() & WsfWaypoint::cLOCATION_MASK))
            {
                heading = aEndPoint.GetHeading();
            }
            else
            {
                double pitch, roll;
                // GetPlatform()->GetOrientationNED(heading, pitch, roll);
            }
            TurnToHeading(aSimTime, heading, 0.0, WsfPath::cTURN_DIR_SHORTEST);
        }
    }
    else if (endOfPathOption == WsfPath::cEP_STOP)
    {
        if ((aEndPoint.GetHeading() != WsfPath::cDOUBLE_NOT_SET) &&
            ((aEndPoint.GetPointType() & WsfWaypoint::cHEADING_MASK) == 0))
        {
            // If the heading is set in the last waypoint, set orientation before pause
            // GetPlatform()->SetOrientationNED(aEndPoint.GetHeading(), 0.0, 0.0);
        }
        pause(aSimTime, UtMath::cDOUBLE_MAX);
        mUnpauseTime = UtMath::cDOUBLE_MAX;
    }
    else if (endOfPathOption == WsfPath::cEP_REMOVE)
    {
        // GetSimulation()->DeletePlatform(aSimTime, GetPlatform());
    }
}
