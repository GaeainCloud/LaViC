
#include <sqlite3.h>
#include <iostream>
#include <QCoreApplication>

#include "HeightEventFactory.h"
#include "HeightEventBase.h"
#include "HeightEventCommon.h"

#include "matplot/matplot.h"

int main(int argc, char *argv[]) {

    QCoreApplication app(argc, argv);

    int i = 0;
    std::cin >> i;

    {
        auto hev = hgtevt::HeightEventFactory::build_heightevent_by_index(0);
        assert(hev);
        std::cout << "Load HeightEvent plugin #0 succeeded." << std::endl;
        hev = hgtevt::HeightEventFactory::build_heightevent_by_index(255);
        assert(hev);
        std::cout << "Load HeightEvent plugin #255 succeeded." << std::endl;
    }

    {
        auto hev = hgtevt::HeightEventFactory::build_heightevent_by_index(0);
        assert(hev);

        auto alon = 103.0;
        auto alat = 30.0;
        auto ahgt = 0.5;

        auto blon = 103.1;
        auto blat = 30.0;
        auto bhgt = 20;
        auto radius_limit = 20000; // 20km
        auto lower_limit = 0.0;
        auto hgt_col = hev->is_agent_B_in_agent_A_alpha_height_scope(alon, alat, ahgt, 0, radius_limit,
                                                                     blon, blat, bhgt, 0, lower_limit);

        assert(hgt_col);

        std::cout << "Seen" << std::endl;

        blon = 104.0;
        blat = 30.0;
        bhgt = 691.0;
        radius_limit = 100000; // 100km
        hgt_col = hev->is_agent_B_in_agent_A_alpha_height_scope(alon, alat, ahgt, 0, radius_limit,
                                                                     blon, blat, bhgt, 0, lower_limit);

        assert(hgt_col);

        std::cout << "Seen" << std::endl;

        std::vector<double> lower_limits_dist;
        std::vector<double> lower_limits;

        for (auto ilon = 103.1; ilon < 104.0; ilon += 0.001) {
            radius_limit = 100000; // 100km
            hgt_col = hev->is_agent_B_in_agent_A_alpha_height_scope(alon, alat, ahgt, 0, radius_limit,
                                                                    ilon, blat, bhgt, 0, lower_limit);
            auto dist = hgtevt::HeightEventCommon::compute_bigcircle_distance_in_meters(alon, alat, ilon, blat);
            lower_limits_dist.push_back(dist);
            lower_limits.push_back(lower_limit);
        }

#ifdef lower_limit_plot
        matplot::plot(lower_limits_dist, lower_limits);
        matplot::show();
#endif

    }

    {
        auto hev = hgtevt::HeightEventFactory::build_heightevent_by_index(0);
        assert(hev);

        auto alon = 103.0;
        auto alat = 30.0;
        auto ahgt = 1000;

        auto blon = 104.0;
        auto blat = 30.0;
        auto bhgt = 691.0;
        auto radius_limit = 100000; // 100km

        std::vector<double> lower_limits_dist;
        std::vector<double> lower_limits;
        double lower_limit = 0.0;

        for (auto ilon = 103.1; ilon < 104.0; ilon += 0.001) {
            radius_limit = 100000; // 100km
            hev->is_agent_B_in_agent_A_alpha_height_scope(alon, alat, ahgt, 0, radius_limit,
                                                                    ilon, blat, bhgt, 0, lower_limit);
            auto dist = hgtevt::HeightEventCommon::compute_bigcircle_distance_in_meters(alon, alat, ilon, blat);
            lower_limits_dist.push_back(dist);
            lower_limits.push_back(lower_limit);
        }

#ifdef lower_limit_plot
        matplot::plot(lower_limits_dist, lower_limits);
        matplot::show();
#endif

    }

    {
        // beneath the ground
        auto hev = hgtevt::HeightEventFactory::build_heightevent_by_index(1);
        assert(hev);

        auto alon = 103.0001;
        auto alat = 30.0;
        auto ahgt = 200.0;

        auto blon = 103.0002;
        auto blat = 30.0;
        auto bhgt = -232.0;
        auto radius_limit = 5000; // 5km

        auto lower_limit = 0.0;
        auto seen  = hev->is_agent_B_in_agent_A_alpha_height_scope(alon, alat, ahgt, 0, radius_limit,
                                                      blon, blat, bhgt, 0, lower_limit);

        assert(seen);

        std::cout << "Seen" << std::endl;


    }

    return 0;
}
