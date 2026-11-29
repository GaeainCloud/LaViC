#ifndef AFSBRAWLERMOVER_H
#define AFSBRAWLERMOVER_H

#include "AFSim/mover/AFSMoverBase.h"
#include "BrawlerMover.hpp"
#include "WsfRoute.hpp"
#include "WsfFuel.hpp"

class AFSBrawlerMover: public AFSMoverBase, public BrawlerMover
{
public:
    AFSBrawlerMover();
    ~AFSBrawlerMover() override;

    void init();

    void Update(double aSimTime) override;

    void step(int& i, double& lon, double& lat, double& alt, double& roll, double& pitch, double& azimuth);

    int shift_mode(int mode,
                   const std::vector<double> &params,
                   bool performImmediately);

    void InitializeMover();

    void DeleteMover() override;
    bool FlyRates(const UtVec3d& aAngularRates,                // radians/sec
                  const UtVec3d& aLongitudinalAccel) override; // meters/sec^2

    bool FlyHeadingSpeedAltitude(double aHeading,            // deg
                                 double aSpeed,              // meters/sec
                                 double aAltitude,           // meters
                                 double aMaxGees,            // meters/sec^2
                                 double aMaxClimb) override; // meters/sec

    bool TurnInPlaneWithSpeed(const UtVec3d& aPlane,   // world coordinates (not body coordinates), meters
                              double         aGees,    // meters/sec^2
                              double         aSpeed) override; // meters/sec

    bool TurnInPlaneWithThrottle(const UtVec3d& aPlane,      // world coordinates (not body coordinates)
                                 double         aGees,       // meters/sec^2
                                 double         aThrottle) override; //[0-3]

    bool FlyVectorWithSpeed(const UtVec3d& aVelocityVector,
                            double aMaxGees,                // meters/sec^2
                            double aSpeed) override;        // meters/sec

    bool FlyVectorWithThrottle(const UtVec3d& aVelocityVector,
                               double aMaxGees,                // meters/sec^2
                               double aThrottle) override;     //[0-3]
    //@}

    bool ProjectForward(double delta, UtEntity& projected);

    WsfRoute* GetRoute() override { return &mRoute; }

    int RoutePointIndex() const override { return mCurrentRouteIndex; }

    bool GoToLocation(double aSimTime, double aLatitude, double aLongitude, double aAltitude) override;

    bool TurnToHeading(double                 aSimTime,
                       double                 aHeading,     // radians
                       double                 aRadialAccel, // meters/second^2
                       WsfPath::TurnDirection aTurnDirection) override;

    bool GoToSpeed(double aSimTime,
                   double aSpeed, // meters/sec
                   double aLinearAccel,
                   bool   aKeepRoute) override;

    bool GoToAltitude(double aSimTime,
                      double aAltitude, // meters
                      double aClimbDiveRate,
                      bool   aKeepRoute) override;

    bool TurnToRelativeHeading(double                 aSimTime,
                               double                 aHeadingChange,
                               double                 aRadialAccel,
                               WsfPath::TurnDirection aTurnDirection) override;

    // support route control
    bool ReturnToRoute(double aSimTime) override;

    bool UpdateRoute(double aSimTime, const WsfRoute& aRoute) override;

    bool GoToClosestPoint(double aSimTime) override;
    bool GoToLabel(double aSimTime, WsfStringId aLabelId) override;

    bool GoToWaypoint(double aSimTime, unsigned int aDestination) override;

    double GetThrottlePosition() override;

    bool Slice(double aDesiredHeading, double aDesiredAltitude, double aDesiredMach);

    bool Prlvl(double aDesiredHeading, double aDesiredMach);

    bool Prlvlg(double aDesiredHeading, double aDesiredMach, double aDesiredgees);

    void SetMaxThrottle(double aThrottle);

protected:
    double ReasonableClimbRate(double desiredSpeed);

protected:
    WsfFuel* mFuelPtr;           //!< Pointer to a fuel object on the platform

    WsfRoute mRoute;             //!< The route the mover will follow
    bool     mFlyingRoute;       //!< Flag indicating the mover is following its defined route
    int      mCurrentRouteIndex; //!< Index of the current spot in the route

private:

    const double m_step_time = 0.5;
    enum WorkingMode
    {
        E_GoToAltitude = 1,
        E_GoToSpeed = 2,
        E_TurnToHeading = 3,
        E_NewHeading = 20,
        E_NewHeadings = 21,
        E_AttachedIdle = 999
    };
    bool m_path_build;
    std::mutex shift_mode_mutex_;
    std::mutex step_mutex_;

    double m_current_simtime;
};

#endif // AFSBRAWLERMOVER_H
