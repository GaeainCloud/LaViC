#include "AFSWaypointMover.h"

inline bool IsFinite(double aValue)
{
    return aValue < 1.0E250;
}

AFSWaypointMover::AFSWaypointMover() {
    mIsOnGround = false;
    mIsOnRoad = false;
    mHittingWaypoint = false;
    mPathStartTime = 0;
    mTargetTypeFlags = 0;
}

void AFSWaypointMover::Update(double aSimTime)
{
    if(aSimTime > mSegmentCompleteTime && !mHittingWaypoint){
        mHittingWaypoint = true;
        HitWaypoint(aSimTime);
        mHittingWaypoint = false;
    } else if(!mHittingWaypoint){
        AFSRouteMover::Update(aSimTime);
    }
}

bool AFSWaypointMover::GoToAltitude(double aSimTime, double aAltitude, double aClimbDiveRate, bool aKeepRoute)
{
    Update(aSimTime);
    unpause(aSimTime, true);
    mTarget.mAltitude = aAltitude;
    if (!aKeepRoute)
    {
        mTarget.mTargetType &= ~WsfPathTarget::cLOCATION;
        mTarget.mTargetType |= WsfPathTarget::cEXTRAPOLATE;
        mTarget.mTime = mTarget.mDistance = 0.0;
    }
    mTarget.mTargetType |= WsfPathTarget::cALTITUDE;
    if (aClimbDiveRate > 0.0)
    {
        // The climb / dive rate is in addition to any horizontal velocity.
        // Keep the current horizontal velocity and add substitute the climb / dive rate for the local down component.
        mPathComputer.GetConstraints().mMaxClimbRate = std::min(mMoverConstraints.mMaxClimbRate, aClimbDiveRate);
        double velNED[3] = {0.0, 0.0, 0.0};
        // GetPlatform()->GetVelocityNED(velNED);
        GetCurrentVelocityNED(velNED);
        velNED[2]                                          = aClimbDiveRate;
        double flightPathAngle                             = asin(aClimbDiveRate / UtVec3d::Magnitude(velNED));
        mPathComputer.GetConstraints().mMaxFlightPathAngle = flightPathAngle;
    }

    // If staying on route allow point switching logic to continue
    if (!aKeepRoute || !IsSwitchingPoints())
    {
        ResetPath(aSimTime);
        CreatePath(aKeepRoute);
        ExecutePath(aSimTime);
    }
    return true;
}

bool AFSWaypointMover::GoToSpeed(double aSimTime, double aSpeed, double aLinearAccel, bool aKeepRoute)
{
    Update(aSimTime);
    unpause(aSimTime, true);
    mTarget.mSpeed = aSpeed;

    AFSRouteMover::GoToSpeed(aSimTime, aSpeed, aLinearAccel, aKeepRoute);

    if (!aKeepRoute)
    {
        mTarget.mTargetType &= ~WsfPathTarget::cLOCATION;
        mTarget.mTargetType |= WsfPathTarget::cEXTRAPOLATE;
        mTarget.mTime = mTarget.mDistance = 0.0;
    }
    mTarget.mTargetType |= WsfPathTarget::cSPEED;

    if (aLinearAccel > 0.0)
    {
        mPathComputer.GetConstraints().mMaxLinearAccel = std::min(mMoverConstraints.mMaxLinearAccel, aLinearAccel);
    }
    // If staying on route allow point switching logic to continue
    if (!aKeepRoute || !IsSwitchingPoints())
    {
        ResetPath(aSimTime);
        CreatePath(aKeepRoute);
        ExecutePath(aSimTime);
    }
    return true;
}

bool AFSWaypointMover::TurnToRelativeHeading(double aSimTime, double aHeadingChange, double aRadialAccel, WsfPath::TurnDirection aTurnDirection)
{
    Update(aSimTime);
    unpause(aSimTime, true);

    // Heading change is relative to current platform heading
    // So get the current heading and apply the change
    double heading, pitch, roll;
    GetCurrentOrientationNED(heading, pitch, roll);
    mTarget.mHeading = heading + aHeadingChange;

    mTarget.mTargetType &= ~WsfPathTarget::cLOCATION;
    mTarget.mTargetType |= WsfPathTarget::cHEADING | WsfPathTarget::cEXTRAPOLATE;
    mTarget.mTurnDirection = (WsfPathTarget::TurnDirection)aTurnDirection;
    if (aRadialAccel > 0.0)
    {
        mPathComputer.GetConstraints().mMaxRadialAccel = std::min(mMoverConstraints.mMaxRadialAccel, aRadialAccel);
    }
    ResetPath(aSimTime);
    CreatePath(false);
    ExecutePath(aSimTime);
    return true;
}

bool AFSWaypointMover::TurnToHeading(double aSimTime, double aHeading, double aRadialAccel, WsfPath::TurnDirection aTurnDirection)
{
    Update(aSimTime);
    unpause(aSimTime, true);
    mTarget.mHeading = aHeading;
    mTarget.mTargetType &= ~(WsfPathTarget::cLOCATION | WsfPathTarget::cRELATIVE_TURN);
    mTarget.mTargetType |= WsfPathTarget::cHEADING | WsfPathTarget::cEXTRAPOLATE;
    mTarget.mTime = mTarget.mDistance = 0.0;
    mTarget.mTurnDirection            = (WsfPathTarget::TurnDirection)aTurnDirection;
    if (aRadialAccel > 0.0)
    {
        mPathComputer.GetConstraints().mMaxRadialAccel = std::min(mMoverConstraints.mMaxRadialAccel, aRadialAccel);
    }
    ResetPath(aSimTime);
    CreatePath();
    ExecutePath(aSimTime);
    return true;
}

bool AFSWaypointMover::GetFutureLocationWCS(double aSimTime, double aLocationWCS[])
{
    bool locationValid = false;
    UtVec3d::Set(aLocationWCS, 0.0);
    WsfPathState state;

    // If the specified time is within the time bounds of the currently constructed
    // path then get the future state directly. Otherwise we have to use a more complicated
    // method to build the path from the route and then get the location.

    double relTime = aSimTime - mPathStartTime;
    if (relTime <= mPath.GetDuration())
    {
        mPath.GetState(relTime, state);
        locationValid = true;
    }
    else
    {
        const WsfRoute* routePtr = GetRoute();
        if (routePtr != nullptr)
        {
            WsfPathComputer    pathComputer(mPathComputer);
            WsfPathConstraints currentConstraints(mCurrentConstraints);
            currentConstraints.mIsOnGround = mIsOnGround;
            WsfPathList   path(mPath);
            WsfPathTarget target(mTarget);

            // Iterate through the route and try to find the route segment that includes
            // the requested time.

            unsigned int targetIndex = static_cast<unsigned int>(GetTargetIndex());
            while ((relTime > path.GetDuration()) && (targetIndex < routePtr->GetSize()))
            {
                // Find the index of the new target point.
                const WsfWaypoint& currentTargetPoint = routePtr->GetWaypointAt(targetIndex);
                if (!currentTargetPoint.GetGotoId().IsNull())
                {
                    targetIndex = routePtr->GetWaypointIndexAt(currentTargetPoint.GetGotoId());
                }
                else
                {
                    ++targetIndex;
                }
                if (targetIndex >= routePtr->GetSize())
                {
                    break;
                }
                const WsfWaypoint& targetPoint = routePtr->GetWaypointAt(targetIndex);

                // Find the index of the point after the new target point (for turn on approach)
                unsigned int nextPointIndex = targetIndex + 1;
                if (!targetPoint.GetGotoId().IsNull())
                {
                    nextPointIndex = routePtr->GetWaypointIndexAt(targetPoint.GetGotoId());
                }
                const WsfWaypoint* nextPointPtr = nullptr;
                if (nextPointIndex < routePtr->GetSize())
                {
                    nextPointPtr = &(routePtr->GetWaypointAt(nextPointIndex));
                }

                WsfPathState currentState(path.GetEndState());
                pathComputer.CreateTarget(currentState, currentConstraints, mMoverConstraints, targetPoint, nextPointPtr, target);
                target.mTargetType |= mTargetTypeFlags;

                pathComputer.ComputePath(currentState, target, path);

                // If the target point is a 'TIME_TO_POINT', revise the speed to reach the point at the desired time.
                if ((targetPoint.GetPointType() & WsfWaypoint::cTIME_TO_POINT) && (targetPoint.GetDistanceOrTime() > 0.0))
                {
                    pathComputer.RevisePathHitPointAtTime(target, path);
                }
            }

            // If the desired route segment was found, get the location on the segment.
            if ((targetIndex < routePtr->GetSize()) && (relTime <= path.GetDuration()))
            {
                locationValid = true;
                path.GetState(relTime, state);
            }
        }
    }

    // If a location was determined then convert the location to WCS (after performing terrain
    // clamping if the mover is on the ground...)

    if (locationValid)
    {
        double altitude = state.mAltitude;
        if (mIsOnGround)
        {
            altitude = mAltitudeOffset;
            if (mTerrainPtr != nullptr && mTerrainPtr->IsEnabled())
            {
                float terrainAltitude;
                mTerrainPtr->GetElevInterp(state.mLatitude, state.mLongitude, terrainAltitude);
                altitude += terrainAltitude;
            }
        }
        UtEntity::ConvertLLAToWCS(state.mLatitude, state.mLongitude, altitude, aLocationWCS);
    }
    return locationValid;
}

void AFSWaypointMover::GetCurrentState(double &lon, double &lat, double &alt)
{
    GetPlatform()->GetLocationLLA(lat, lon, alt);
}

void AFSWaypointMover::SetCurrentState(double lon, double lat, double alt)
{
    GetPlatform()->SetLocationLLA(lat, lon, alt);
}

void AFSWaypointMover::GetCurrentOrientationNED(double &heading, double &pitch, double &roll)
{
    GetPlatform()->GetCurrentOrientationNED(heading, pitch, roll);
}

void AFSWaypointMover::SetCurrentOrientationNED(double heading, double pitch, double roll)
{
    GetPlatform()->SetCurrentOrientationNED(heading, pitch, roll);
}

void AFSWaypointMover::GetCurrentVelocityNED(double velNED[3])
{
    GetPlatform()->GetCurrentVelocityNED(velNED);
}

void AFSWaypointMover::SetCurrentVelocityNED(double velNED[3])
{
    GetPlatform()->SetCurrentVelocityNED(velNED);
}

void AFSWaypointMover::SetGuidanceFrom(const WsfWaypoint &aPreviousWaypoint)
{
    UpdateConstraints(aPreviousWaypoint);
}

void AFSWaypointMover::SetGuidanceTo(const WsfWaypoint &aNextWaypoint)
{
    if (aNextWaypoint.GetSpeed() != WsfPath::cDOUBLE_NOT_SET)
    {
        mTarget.mSpeed = aNextWaypoint.GetSpeed();
        mTarget.mTargetType |= WsfPathTarget::cSPEED;
    }

    if (aNextWaypoint.GetAlt() != WsfPath::cDOUBLE_NOT_SET)
    {
        mTarget.mAltitude = aNextWaypoint.GetAlt();
        mTarget.mTargetType |= WsfPathTarget::cALTITUDE;
    }
}

void AFSWaypointMover::AdvanceToNextWaypoint(double aSimTime, const WsfWaypoint &aTarget, const WsfWaypoint *aNextPointPtr)
{
    if (aTarget.GetPointType() & WsfWaypoint::cHEADING_MASK)
    {
        UpdateConstraints(aTarget);
    }
    Update(aSimTime);
    ResetPath(aSimTime);
    CreatePath(aTarget, aNextPointPtr);
    ExecutePath(aSimTime);
}

void AFSWaypointMover::UpdateHeightOfTerrain()
{
    mHeightOfTerrain = 0.0;
    if ((mTerrainPtr != nullptr) && mTerrainPtr->IsEnabled())
    {
        double lat, lon, alt;
        // to fix get platform location
        // GetPlatform()->GetLocationLLA(lat, lon, alt);
        GetCurrentState(lon, lat, alt);
        float terrainAltitude;
        mTerrainPtr->GetElevInterp(lat, lon, terrainAltitude);
        mHeightOfTerrain = (double)terrainAltitude;
    }
}

void AFSWaypointMover::ExecutePath(double aSimTime)
{
    unpause(aSimTime, true);
    // SetComplete();
    RouteChanged();
    mPathStartTime = aSimTime;
    if (IsFinite(mPath.GetDuration()))
    {
        SetCompleteTime(aSimTime + mPath.GetDuration());
    }
}

void AFSWaypointMover::UpdatePosition(double aSimTime)
{
    double lastUpdateTime = GetLastUpdateTime();
    double timeChange     = aSimTime - lastUpdateTime;
    if (timeChange > 0.0/* || (mForceUpdates && timeChange >= 0.0)*/)
    {
        double relTime = aSimTime - mPathStartTime;
        if (relTime <= mPath.GetDuration())
        {
            WsfPathState state;
            mPath.GetState(relTime, state);
            UtEntity& platformEntity = *GetPlatform();
            // assert(state.mLatitude >= -90.0 && state.mLatitude <= 90.0);
            // assert(state.mLongitude >= -180.0 && state.mLongitude <= 180.0);
            // if (mAngleOfAttackPtr != nullptr)
            // {
            //     state.mOrientationNED[1] = mAngleOfAttackPtr->GetPitch(state.mOrientationNED[1],
            //                                                            state.mAltitude,
            //                                                            UtVec3d::Magnitude(state.mVelocityNED));
            // }
            state.CopyToEntity(platformEntity);
        }
        else
        {
            // If we get here, it's an error.  mPath should be computed prior to UpdatePosition()
            // assert(!mPath.Empty());
            // UtEntity& platformEntity = *GetPlatform();
            // mPath.GetEndState().CopyToEntity(platformEntity);
        }
        if (mIsOnGround)
        {
            MoveToGround();
        }
        else if (!(mPitchEnable))
        {
            double heading, pitch, roll;
            // GetPlatform()->GetOrientationNED(heading, pitch, roll);
            // GetPlatform()->SetOrientationNED(heading, 0.0, roll);
            GetCurrentOrientationNED(heading, pitch, roll);
            SetCurrentOrientationNED(heading, 0.0, roll);
        }
    }
    PostMoveUpdate(aSimTime);

    if (mPathComputeTimestep > 0 && (mPathComputeTimestep < aSimTime - mPathStartTime) && mPath.GetDuration() > 0)
    {
        bool                            pathNeedsSegmenting = false;
        const WsfPathList::SegmentList& segments            = mPath.GetSegments();
        for (auto segment : segments)
        {
            if (segment->mIsApproximation)
            {
                pathNeedsSegmenting = true;
                break;
            }
        }
        if (pathNeedsSegmenting)
        {
            ResetPosition(aSimTime);
        }
    }
}

void AFSWaypointMover::HitWaypoint(double aSimTime)
{
    if ((GetTargetIndex() < GetCurrentIndex()) && (fabs(aSimTime - mPathStartTime) < std::numeric_limits<double>::epsilon()))
    {
        // Pause the mover and issue a warning
        // Pause(aSimTime, UtMath::cDOUBLE_MAX);
        // auto out = ut::log::warning() << "Platform cannot execute route while movement is paused.";
        // out.AddNote() << "T = " << aSimTime;
        // out.AddNote() << "Platform: " << GetPlatform()->GetName();
    }
    else
    {
        // Reset the path and proceed to the next waypoint
        mPathStartTime = aSimTime;
        ResetPath(aSimTime);
        WaypointReached(aSimTime);
    }
}

void AFSWaypointMover::ResetPath(double aSimTime)
{
    mPath.Reset();
}

void AFSWaypointMover::CreatePath(const WsfWaypoint &aTargetPoint, const WsfWaypoint *aNextPointPtr)
{
    mPathComputer.CreateTarget(*GetPlatform()->CurrentState(), mCurrentConstraints, mMoverConstraints, aTargetPoint, aNextPointPtr, mTarget);

    CreatePath(false);
}

void AFSWaypointMover::CreatePath(bool aResetDefaults)
{
    if (aResetDefaults)
    {
        mTarget.mTargetType &= ~(WsfPathTarget::cTURN_ON_APPROACH | WsfPathTarget::cRELATIVE_TURN);
    }

    mPathComputer.ConstrainTarget(mTarget, mCurrentConstraints);
    mTarget.mTargetType |= mTargetTypeFlags;

    {
        // This line gets executed in both paths.
        mPathComputer.ComputePath(*GetPlatform()->CurrentState(), mTarget, mPath);
    }
}

void AFSWaypointMover::MoveToGround()
{
    // todo update current state
    mHeightOfTerrain = 0.0;
    if ((mTerrainPtr != nullptr) && mTerrainPtr->IsEnabled())
    {
        double lat, lon, alt;
        // GetPlatform()->GetLocationLLA(lat, lon, alt);
        GetCurrentState(lon, lat, alt);
        float terrainAltitude;
        mTerrainPtr->GetElevInterp(lat, lon, terrainAltitude);
        mHeightOfTerrain = (double)terrainAltitude;
        if (mIsOnGround)
        {
            // GetPlatform()->SetLocationLLA(lat, lon, (double)terrainAltitude + mAltitudeOffset);
            SetCurrentState(lon, lat, (double)terrainAltitude + mAltitudeOffset);
            SetGroundAttitude(lat, lon);
        }
    }
    else if (mIsOnGround)
    {
        double lat, lon, alt;
        // GetPlatform()->GetLocationLLA(lat, lon, alt);
        // GetPlatform()->SetLocationLLA(lat, lon, mAltitudeOffset);
        GetCurrentState(lon, lat, alt);
        SetCurrentState(lon, lat, mAltitudeOffset);
        double yaw, pitch, roll;
        // GetPlatform()->GetOrientationNED(yaw, pitch, roll);
        // GetPlatform()->SetOrientationNED(yaw, 0, 0);
        GetCurrentOrientationNED(yaw, pitch, roll);
        SetCurrentOrientationNED(yaw, 0, 0);
        SetGroundAttitude(lat, lon);
    }
}

void AFSWaypointMover::SetGroundAttitude(double aLatitude, double aLongitude)
{
    // Construct a local coordinate system with the proper orientation.
    double heading, pitch, roll;
    // GetPlatform()->GetOrientationNED(heading, pitch, roll);
    GetCurrentOrientationNED(heading, pitch, roll);
    pitch = 0.0;
    roll  = 0.0;

    // Start by getting the unit normal to the local terrain.
    if (mIsOnRoad && (!mPitchEnable))
    {
    }
    else if ((mTerrainPtr != nullptr) && mTerrainPtr->IsEnabled())
    {
        double sinHeading = sin(heading);
        double cosHeading = cos(heading);

        double localX[3] = {cosHeading, sinHeading, 0.0};
        double localY[3];
        double localZ[3]; // Note: this should be pointing up (-Z)
        mTerrainPtr->GetNormalNED(aLatitude, aLongitude, localZ);
        UtVec3d::Multiply(localZ, -1.0); // Use the normal pointing up

        // Use cross products of the local normal and the heading vector to produce
        // a full NED rotation matrix.  Then extract the euler angles from the matrix.
        UtVec3d::CrossProduct(localY, localZ, localX); // tentative Y = Z cross tentative X
        UtVec3d::CrossProduct(localX, localY, localZ);
        UtVec3d::Normalize(localX);
        UtVec3d::Normalize(localY);

        // Extract the local orientation
        heading = atan2(localX[1], localX[0]);
        pitch   = -atan2(localX[2], sqrt(localX[0] * localX[0] + localX[1] * localX[1]));
        roll    = atan2(localY[2], localZ[2]);

        if (mIsOnRoad)
        {
            roll = 0.0;
        }

        if (!mPitchEnable)
        {
            pitch = 0.0;
        }
    }
    // GetPlatform()->SetOrientationNED(heading, pitch, roll);
    SetCurrentOrientationNED(heading, pitch, roll);
}

void AFSWaypointMover::UpdateConstraints(const WsfWaypoint &aWaypoint)
{
    if (aWaypoint.GetClimbRate() > 0.0)
    {
        mCurrentConstraints.mMaxClimbRate = std::min(mMoverConstraints.mMaxClimbRate, aWaypoint.GetClimbRate());
    }
    else if (aWaypoint.GetClimbRate() == WsfPath::cUSE_DEFAULT)
    {
        mCurrentConstraints.mMaxClimbRate = mDefaultClimbRate;
    }

    if (aWaypoint.GetMaximumFlightPathAngle() > 0.0)
    {
        mCurrentConstraints.mMaxFlightPathAngle =
            std::min(mMoverConstraints.mMaxFlightPathAngle, aWaypoint.GetMaximumFlightPathAngle());
    }
    else if (aWaypoint.GetMaximumFlightPathAngle() == WsfPath::cUSE_DEFAULT)
    {
        mCurrentConstraints.mMaxFlightPathAngle = mMoverConstraints.mMaxFlightPathAngle;
    }

    if (aWaypoint.GetLinearAccel() > 0.0)
    {
        mCurrentConstraints.mMaxLinearAccel = std::min(mMoverConstraints.mMaxLinearAccel, aWaypoint.GetLinearAccel());
    }
    else if (aWaypoint.GetLinearAccel() == WsfPath::cUSE_DEFAULT)
    {
        mCurrentConstraints.mMaxLinearAccel = mDefaultLinearAcceleration;
    }

    if (aWaypoint.GetRadialAccel() > 0.0)
    {
        mCurrentConstraints.mMaxRadialAccel = std::min(mMoverConstraints.mMaxRadialAccel, aWaypoint.GetRadialAccel());
    }
    else if (aWaypoint.GetRadialAccel() == WsfPath::cUSE_DEFAULT)
    {
        mCurrentConstraints.mMaxRadialAccel = mDefaultRadialAcceleration;
    }

    mPathComputer.GetConstraints() = mCurrentConstraints;
}

void AFSWaypointMover::SetCompleteTime(double aSimTime)
{
    if(IsFinite(aSimTime))
    {
        // todo
        mSegmentCompleteTime = aSimTime;
    }
}

void AFSWaypointMover::ResetPosition(double aSimTime)
{
    ResetPath(aSimTime);
    CreatePath(false);
    ExecutePath(aSimTime);
}
