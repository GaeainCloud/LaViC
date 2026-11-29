#ifndef AFSPLATFORM_H
#define AFSPLATFORM_H

#include "instagent_export_globals.h"
#include "WsfPathState.hpp"
#include "WsfVariable.hpp"
#include "UtEntity.hpp"

class INSTAGENT_EXPORT AFSPlatform : public UtEntity
{
public:
    AFSPlatform();

    void UpdateState(UtEntity state);
    WsfPathState* CurrentState() {return &mCurrentState;}

    void GetLocationLLA(double &lat, double &lon, double &alt);
    void SetLocationLLA(double lat, double lon, double alt) override;

    void GetCurrentOrientationNED(double &heading, double &pitch, double &roll);
    void SetCurrentOrientationNED(double heading, double pitch, double roll);

    void GetCurrentVelocityNED(double velNED[3]);
    void SetCurrentVelocityNED(double velNED[3]);

    // void SetLocationWCS(const double aLocationWCS[3]);
    // void SetVelocityWCS(const double aVelocityWCS[3]);
    // void SetAccelerationWCS(const double aAccelerationWCS[3]);
    // void SetOrientationWCS(double aPsiWCS, double aThetaWCS, double aPhiWCS);
    double GetEmptyMass() const { return mEmptyMass; }
    double GetFuelMass() const { return mFuelMass; }
    void SetEmptyMass(double aValue){ mEmptyMass = aValue; }
    void SetFuelMass(double aValue){ mFuelMass = aValue; }

private:
    WsfPathState mCurrentState;
    WsfVariable<double> mEmptyMass   = 0.0; // Platform empty mass (fixed)
    WsfVariable<double> mFuelMass    = 0.0; // Platform fuel mass (variable)
    double mLocationWCS[3];
    double mVelocityWCS[3];
    double mAccelerationWCS[3];

    mutable double mPsiWCS{0.0};   // Radians
    mutable double mThetaWCS{0.0}; // Radians
    mutable double mPhiWCS{0.0};   // Radians
};

#endif // AFSPLATFORM_H
