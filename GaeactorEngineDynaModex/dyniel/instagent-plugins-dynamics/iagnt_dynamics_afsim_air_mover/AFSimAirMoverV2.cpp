#include "AFSimAirMoverV2.h"
#include "WsfRoute.hpp"

AFSimAirMoverV2::AFSimAirMoverV2() {
    WsfWaypoint new_waypoint4;
    new_waypoint4.SetLon(119.92096348829006);
    new_waypoint4.SetLat(23.722155951868103);
    new_waypoint4.SetAlt(1800);
    WsfRoute _route;
    _route.Append(new_waypoint4);

    // 原始的wsfroute中绑定了platform，但实际使用上因为运行逻辑的原因不需要platform，所以暂时不能直接使用
    // m_wsf_air_mover->SetRoute(0, _route);
}

AFSimAirMoverV2::~AFSimAirMoverV2()
{

}

void AFSimAirMoverV2::Update(double aSimTime)
{

}

void AFSimAirMoverV2::step(int &i, double &lon, double &lat, double &alt, double &roll, double &pitch, double &azimuth)
{

}

const void AFSimAirMoverV2::update_route()
{

}
