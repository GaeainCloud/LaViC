#ifndef AFSMOVERBASE_H
#define AFSMOVERBASE_H

#include "instagent_export_globals.h"
#include "WsfRoute.hpp"
#include "UtVec3.hpp"
#include "WsfVariable.hpp"
#include "AFSim/platform/AFSPlatform.h"

class INSTAGENT_EXPORT AFSMoverBase
{
public:
    AFSMoverBase();

    virtual void Update(double aSimTime);
    double GetLastUpdateTime() const {return m_last_update_time;}
    void SetLastUpdateTime(double last_update_time) {m_last_update_time = last_update_time;}

    virtual void pause(double aSimTime, double aUnpauseTime);
    virtual void unpause(double aSimTime, bool interrupt);

    virtual WsfRoute* GetRoute();

    virtual const WsfRoute* GetDefaultRoute() const;

    virtual int RoutePointIndex() const { return 0; }

    virtual bool GoToAltitude(double aSimTime, double aAltitude, double aClimbDiveRate, bool aKeepRoute);

    virtual bool ReturnToRoute(double aSimTime);

    virtual bool GoToClosestPoint(double aSimTime);

    virtual bool GoToLabel(double aSimTime, WsfStringId aLabelId);

    virtual bool GoToLocation(double aSimTime, double aLatitude, double aLongitude, double aAltitude);

    virtual bool GoToSpeed(double aSimTime, double aSpeed, double aLinearAccel, bool aKeepRoute);

    virtual bool TurnToHeading(double aSimTime, double aHeading, double aRadialAccel, WsfPath::TurnDirection aTurnDirection);

    virtual bool TurnToRelativeHeading(double                 aSimTime,
                                       double                 aHeadingChange,
                                       double                 aRadialAccel,
                                       WsfPath::TurnDirection aTurnDirection);

    virtual bool SetRoute(double aSimTime, const WsfRoute& aRoute);

    virtual bool UpdateRoute(double aSimTime, const WsfRoute& aRoute);

    virtual bool UpdateDefaultRoute();

    virtual bool GoToWaypoint(double aSimTime, unsigned int aDestination);

    virtual bool FindAndSetPath(double aSimTime, WsfGeoPoint* aStartPtr, WsfGeoPoint* aEndPtr);

    virtual void ResetPosition(double aSimTime) {}

    virtual bool FlyRates(const UtVec3d& aAngularRates, // radians/sec
                          const UtVec3d& aLongitudinalAccel)
    {
        return false;
    } // meters/sec^2

    virtual bool FlyHeadingSpeedAltitude(double aHeading,  // deg
                                         double aSpeed,    // meters/sec
                                         double aAltitude, // meters
                                         double aMaxGees,  // Gs
                                         double aMaxClimb)
    {
        return false;
    } // meters/sec

    virtual bool TurnInPlaneWithSpeed(const UtVec3d& aPlane, // world coordinates (not body coordinates)
                                      double         aGees,  // Gs
                                      double         aSpeed)
    {
        return false;
    } // meters/sec

    virtual bool TurnInPlaneWithThrottle(const UtVec3d& aPlane, // world coordinates (not body coordinates)
                                         double         aGees,  // Gs
                                         double         aThrottle)
    {
        return false;
    } //[0-3]

    virtual bool FlyVectorWithSpeed(const UtVec3d& aVelocityVector, // world coordinates (not body coordinates)
                                    // (magnitude does not matter, just direction)
                                    double aMaxGees,                // Gs
                                    double aSpeed)
    {
        return false;
    } // meters/sec

    virtual bool FlyVectorWithThrottle(const UtVec3d& aVelocityVector, // world coordinates (not body coordinates)
                                       // (magnitude does not matter, just direction)
                                       double aMaxGees,                // Gs
                                       double aThrottle)
    {
        return false;
    } //[0-3]

    virtual bool ExecuteTriggers(double aSimTime, unsigned int aPointIndex);

    virtual bool GetFutureLocationWCS(double aSimTime, double aLocationWCS[3]);

    virtual double GetThrottlePosition() { return 1.0; }

    virtual double GetSpeed();

protected:
    void SetUpdateTimeTolerance(double aDt) { mUpdateTimeTolerance = aDt; }
    AFSPlatform* GetPlatform() { return &mCurrentPlatform; }

    WsfVariable<double> mUpdateTimeTolerance;

private:
    double m_last_update_time;
    double m_unpause_time;

    AFSPlatform mCurrentPlatform;

};

#endif // AFSMOVERBASE_H
