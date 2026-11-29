#ifndef AFSROUTEMOVER_H
#define AFSROUTEMOVER_H

#include "instagent_export_globals.h"
#include "AFSMoverBase.h"
#include "WsfRouteComputer.hpp"
#include "WsfTerrain.hpp"

class INSTAGENT_EXPORT AFSRouteMover: public AFSMoverBase
{
public:

    AFSRouteMover();
    void Update(double aSimTime) override;

protected:
    virtual void SetGuidanceFrom(const WsfWaypoint& aPreviousWaypoint) = 0;

    virtual void SetGuidanceTo(const WsfWaypoint& aNextWaypoint) = 0;

    virtual void AdvanceToNextWaypoint(double aSimTime, const WsfWaypoint& aTarget, const WsfWaypoint* aNextPointPtr) = 0;

    virtual void UpdatePosition(double aSimTime) = 0;

    virtual void WaypointReached(double aSimTime);

    WsfRouteComputer* GetRouteComputer() const { return mRouteComputerPtr; }
    void              SetRouteComputer(WsfRouteComputer* aRouteComputerPtr);

    WsfRoute* GetRoute() override { return &mRoute; }

    // const WsfRoute* GetDefaultRoute() const override { return &mDefaultRoute; }

    int  GetTargetIndex() const { return mTargetIndex; }
    void SetTargetIndex(int aIndex) { mTargetIndex = aIndex; }
    int GetCurrentIndex() const { return mCurrentIndex; }


    // override
    bool GoToLabel(double aSimTime, WsfStringId aLabelId) override;

    bool GoToWaypoint(double aSimTime, unsigned int aDestination) override;

    bool GoToClosestPoint(double aSimTime) override;

    void RouteChanged();

    bool IsSwitchingPoints() { return mProcessPointStage != -1; }

protected:
    double mAltitudeOffset;
    wsf::Terrain* mTerrainPtr;

protected:
    void DoAdvanceToNextWaypoint(double aSimTime);
    int GetNextWaypointIndex(int aPointIndex);
    bool ProcessNextPoint(double aSimTime);
    bool ProcessNextPointStage(double aSimTime);

    void ExecuteEndOfPath(double aSimTime, const WsfWaypoint& aEndPoint);

private:
    WsfRoute mRoute;
    int mTargetIndex;
    int mCurrentIndex;
    int mProcessPointStage;
    WsfPath::EndPath mEndOfPath;
    WsfRouteComputer* mRouteComputerPtr;

    mutable double mUnpauseTime;

    bool mUpdating;
};

#endif // AFSROUTEMOVER_H
