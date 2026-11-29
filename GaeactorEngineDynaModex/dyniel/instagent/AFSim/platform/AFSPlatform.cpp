#include "AFSPlatform.h"

AFSPlatform::AFSPlatform() {}

void AFSPlatform::UpdateState(UtEntity state)
{
    double   locWCS[3] = {0, 0, 0};
    double   velWCS[3] = {0, 0, 0};
    double   accWCS[3] = {0, 0, 0};
    double   oriWCS[3] = {0, 0, 0};
    state.GetLocationWCS(locWCS);
    state.GetVelocityWCS(velWCS);
    state.GetAccelerationWCS(accWCS);
    state.GetOrientationWCS(oriWCS[0], oriWCS[1], oriWCS[2]);

    SetLocationWCS(locWCS);
    SetVelocityWCS(velWCS);
    SetAccelerationWCS(accWCS);
    SetOrientationWCS(oriWCS[0], oriWCS[1], oriWCS[2]);
    auto lla = state.GetLocationLLA();
    SetLocationLLA(lla.mLat, lla.mLon, lla.mAlt);
    auto velNED = state.GetVelocityNED();
    SetCurrentVelocityNED(velNED.GetData());
    auto oriNED = state.GetOrientationNED();
    SetCurrentOrientationNED(oriNED.mTheta, oriNED.mPhi, oriNED.mPsi);
}

void AFSPlatform::GetLocationLLA(double &lat, double &lon, double &alt)
{
    mCurrentState.GetLocationLLA(lat, lon, alt);
}

void AFSPlatform::SetLocationLLA(double lat, double lon, double alt)
{
    mCurrentState.mLongitude = lon;
    mCurrentState.mLatitude = lat;
    mCurrentState.mAltitude = alt;
}

void AFSPlatform::GetCurrentOrientationNED(double &heading, double &pitch, double &roll)
{
    heading = mCurrentState.mOrientationNED[0];
    pitch = mCurrentState.mOrientationNED[1];
    roll = mCurrentState.mOrientationNED[2];
}

void AFSPlatform::SetCurrentOrientationNED(double heading, double pitch, double roll)
{
    mCurrentState.mOrientationNED[0] = heading;
    mCurrentState.mOrientationNED[1] = pitch;
    mCurrentState.mOrientationNED[2] = roll;
}

void AFSPlatform::GetCurrentVelocityNED(double velNED[3])
{
    velNED = mCurrentState.mVelocityNED;
}

void AFSPlatform::SetCurrentVelocityNED(double velNED[3])
{
    mCurrentState.mVelocityNED[0] = velNED[0];
    mCurrentState.mVelocityNED[1] = velNED[1];
    mCurrentState.mVelocityNED[2] = velNED[2];
}

// void AFSPlatform::SetLocationWCS(const double aLocationWCS[3])
// {
//     UtVec3d::Set(mLocationWCS, aLocationWCS);
// }

// void AFSPlatform::SetVelocityWCS(const double aVelocityWCS[3])
// {
//     UtVec3d::Set(mVelocityWCS, aVelocityWCS);
// }

// void AFSPlatform::SetAccelerationWCS(const double aAccelerationWCS[3])
// {
//     UtVec3d::Set(mAccelerationWCS, aAccelerationWCS);
// }

// void AFSPlatform::SetOrientationWCS(double aPsiWCS, double aThetaWCS, double aPhiWCS)
// {
//     mPsiWCS   = UtMath::NormalizeAngleMinusPi_Pi(aPsiWCS);
//     mThetaWCS = UtMath::NormalizeAngleMinusPi_Pi(aThetaWCS);
//     mPhiWCS   = UtMath::NormalizeAngleMinusPi_Pi(aPhiWCS);
// }
