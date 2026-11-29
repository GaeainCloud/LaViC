#include "heightevent_earth_horizontal.h"
#include "HeightEventCommon.h"
#include <armadillo>

heightevent_earth_horizontal::heightevent_earth_horizontal(QObject *parent)
    : hgtevt::HeightEventBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

heightevent_earth_horizontal::~heightevent_earth_horizontal()
{
}

hgtevt::HeightEventBase *heightevent_earth_horizontal::create_plugin(QObject *parent)
{
    heightevent_earth_horizontal* t(new heightevent_earth_horizontal(parent));
    return t;
}

bool heightevent_earth_horizontal::is_agent_B_in_agent_A_alpha_height_scope(double alon,
                                                                            double alat,
                                                                            double ahgt,
                                                                            int aref,
                                                                            double a_scope_radius_limit,
                                                                            double blon,
                                                                            double blat,
                                                                            double bhgt,
                                                                            int bref,
                                                                            double& lower_height_limit)
{

    if (ahgt < 0.0) {
        // 如果释放场在地表以下，此时被发现目标位置高度要低于地表高度，才能发现
        return bhgt < ahgt;
    }

    lower_height_limit = 0.0;

    /**
     *
     *
     * 受地球半径曲率影响，A和B之间的水平距离越远，那么距离地面盲区的空间越大
     *
     *
     *
     *
     *    A
     *    | \  .
     *    |  \    .
     *    |   \      .
     *    |    \        .      r
     *    |     \          .
     *    OGGGGGGGGGGGGGGGGGS.
     *    |--B--|            G1.
     *                        G1 .
     *                         G1  .
     *           EARTH          G1   .
     *                           G1    .
     *                            G1     .
     *                            G1-------.
     *                            G1   H   |
     *
     *    图中G都表示地面
     *    S表示视线可见地表肩点
     *    H表示被地平线遮挡的隐藏区的高度
     */

    // 场释放Agent A高度是ahgt，地平线可见视线域地表相切点s，距离Agent A的水平距离为s
    const double earth_radius = 6371000.0;
    const double a_radius = earth_radius + ahgt;
    double acosf = earth_radius / a_radius;
    if (acosf >= 1.0) {
        acosf = 1.0;
    }
    if (acosf <= -1.0) {
        acosf = -1.0;
    }
    const double ar = acos(acosf);
//    // 在Agent A所在高度到肩点上方的大圆距离
//    const double sagnta = ar * a_radius;
    // 在地平线上的肩点到Agent A的大圆距离
    // 上图中的S点到O点的大圆距离
    const double sground = ar * earth_radius;

    // 计算Agent A和Agent B之间的水平经纬度大圆距离
    auto r = hgtevt::HeightEventCommon::compute_bigcircle_distance_in_meters(alon, alat, blon, blat);
    auto rgeo = hgtevt::HeightEventCommon::compute_geo_distance(alon, alat, ahgt, blon, blat, bhgt);

    // 如果Agent B在Agent A的无地平线遮挡范围内
    if (r <= sground) {
        // 如果Agent B的高度地平线且地理距离小于发现范围就会被高度发现
        return bhgt >= 0 && rgeo < a_scope_radius_limit;
    } else {
        // 超出Agent A的无地平线肩点大圆距离
        // G1 弧线距离
        const double r1 = r - sground;
        // G1 弧线距离对应的弧度
        const double r1r = r1 / earth_radius;
        // 如果r1r超过PI/2，那么Agent B无论如何也无法被发现
        if (r1r >= arma::datum::pi / 2.0) {
            return false;
        }
        // 计算超出Agent B所在位置的遮挡高度下限
        const double br = earth_radius / cos(r1r);
        const double bhgtlowlimit = br - earth_radius;
        lower_height_limit = bhgtlowlimit;
        // 如果Agent B的高度低于遮挡高度下限且地理距离小于发现范围，那么Agent B不会被发现
        return bhgt >= bhgtlowlimit && rgeo < a_scope_radius_limit;
    }

}

