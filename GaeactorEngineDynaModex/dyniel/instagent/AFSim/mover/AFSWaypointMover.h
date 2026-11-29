#ifndef AFSWAYPOINTMOVER_H
#define AFSWAYPOINTMOVER_H

#include "instagent_export_globals.h"
#include "AFSRouteMover.h"
#include "WsfPathComputer.hpp"

class INSTAGENT_EXPORT AFSWaypointMover : public AFSRouteMover
{
public:
    AFSWaypointMover();

    void Update(double aSimTime) override;

    bool GoToAltitude(double aSimTime, double aAltitude, double aClimbDiveRate, bool aKeepRoute) override;

    bool GoToSpeed(double aSimTime, double aSpeed, double aLinearAccel, bool aKeepRoute) override;

    bool TurnToRelativeHeading(double                 aSimTime,
                               double                 aHeadingChange,
                               double                 aRadialAccel,
                               WsfPath::TurnDirection aTurnDirection) override;

    bool TurnToHeading(double aSimTime, double aHeading, double aRadialAccel, WsfPath::TurnDirection aTurnDirection) override;

    bool GetFutureLocationWCS(double aSimTime, double aLocationWCS[3]) override;

    void GetCurrentState(double& lon, double& lat, double& alt);
    void SetCurrentState(double lon, double lat, double alt);
    void GetCurrentOrientationNED(double& heading, double& pitch, double& roll);
    void SetCurrentOrientationNED(double heading, double pitch, double roll);
    void GetCurrentVelocityNED(double velNED[3]);
    void SetCurrentVelocityNED(double velNED[3]);

protected:
    void SetGuidanceFrom(const WsfWaypoint& aPreviousWaypoint) override;

    void SetGuidanceTo(const WsfWaypoint& aNextWaypoint) override;

    void AdvanceToNextWaypoint(double aSimTime, const WsfWaypoint& aTarget, const WsfWaypoint* aNextPointPtr) override;

    double GetHeightOfTerrain() const { return mHeightOfTerrain; }

    void UpdateHeightOfTerrain();

    void SetIsOnGround(bool aIsOnGround) { mIsOnGround = aIsOnGround; }

    virtual void PostMoveUpdate(double aSimTime) {}

    void ExecutePath(double aSimTime);

    void UpdatePosition(double aSimTime) override;

    void HitWaypoint(double aSimTime);

    void ResetPath(double aSimTime);

    void CreatePath(const WsfWaypoint& aTargetPoint, const WsfWaypoint* aNextPointPtr = nullptr);
    void CreatePath(bool aResetDefaults = true);

    void MoveToGround();

    void SetGroundAttitude(double aLatitude, double aLongitude);

    void UpdateConstraints(const WsfWaypoint& aWaypoint);

    void SetCompleteTime(double aSimTime);

    void ResetPosition(double aSimTime) override;

private:
    WsfPathComputer mPathComputer;
    WsfPathList mPath;
    WsfPathList mTotalPath;
    WsfPathTarget mTarget;
    // WsfPathState mCurrentState;

    WsfPathConstraints mMoverConstraints;
    WsfPathConstraints mCurrentConstraints;

    double mHeightOfTerrain;
    double mPathStartTime;
    unsigned int mTargetTypeFlags;

    bool mIsOnGround;
    bool mIsOnRoad;

    double mDefaultRadialAcceleration;
    double mDefaultLinearAcceleration;
    double mDefaultClimbRate;

    double mSegmentCompleteTime;
    bool mHittingWaypoint;

    bool mPitchEnable;
    double mPathComputeTimestep;
};

#endif // AFSWAYPOINTMOVER_H
