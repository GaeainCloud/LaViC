#ifndef AFSIMAIRMOVERV2_H
#define AFSIMAIRMOVERV2_H

#include "AFSim/mover/AFSMoverBase.h"
#include "WsfAirMover.hpp"

/**
 * v2的目的是尝试直接使用sdk提供的各项组件
 * 但是wsfplatform对应的是agent，包含了所有的mover sensor comm等组件，和当前的插件定位不同，并不兼容
 * 若直接使用mover在此处来提出各项功能的话，会出现交叉空对象的问题
 * 所以目前看来针对独立的动力学模块，既不能直接使用mover也不能使用platform，只能先将核心逻辑提取出来做为动力学算法
*/

class AFSimAirMoverV2: public AFSMoverBase
{
public:
    explicit AFSimAirMoverV2();
    ~AFSimAirMoverV2();

    void Update(double aSimTime) override;

    void step(int& i, double& lon, double& lat, double& alt, double& roll, double& pitch, double& azimuth);

    const void update_route();

private:
    std::unique_ptr<WsfAirMover> m_wsf_air_mover;
};

#endif // AFSIMAIRMOVERV2_H
