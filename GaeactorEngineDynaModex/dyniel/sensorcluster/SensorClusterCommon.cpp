#include "SensorClusterCommon.h"
#include <stdexcept>
#include <iostream>
#include <chrono>

namespace snscr {

std::default_random_engine SensorClusterCommon::rd_generator_(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count());

QString SensorClusterCommon::get_plugins_dir(const QString &plugin_category_name)
{
    return QString("./apps/DynaModex/%1/plugins").arg(plugin_category_name);
}

QString SensorClusterCommon::get_plugins_path(const QString &plugin_full_name)
{
    QString prefix = "";
    QString suffix = ".dll";
#if defined (Q_OS_WIN)
    suffix = ".dll";
#elif defined (Q_OS_MAC)
    prefix = "lib";
    suffix = ".dylib";
#elif defined (Q_OS_LINUX)
    prefix = "lib";
    suffix = ".so";
#else
#error "Current aos-kernel only runnable on Win/Mac/Linux systems."
#endif

    // e.g. sensorcluster_xxxxx -> sensorcluster

    QString str = plugin_full_name;
    QString extracted = str.left(str.indexOf("_"));
    return get_plugins_dir(extracted) + "/" + prefix + plugin_full_name + suffix;
}

double SensorClusterCommon::get_swelling_iii_rcs(double RCS0)
{
    auto rand_01 = [](){
        auto epsilon = std::numeric_limits<double>::min();
        epsilon = fabs(epsilon);
        std::uniform_real_distribution<double> u(epsilon, 1.0 - epsilon);
        return static_cast<double>(u(rd_generator_));
    };


    auto func_SwellingIII = [](double r, double x){
        // saturate in 0~1
        r = std::min(1.0, std::max(0.0, r));
        return 2 * x + log(r) + log(1 + 2 * x);
    };

    // root finding of func_SwellingIII
    // search root by Newton-Raphson method
    auto fzero = [&func_SwellingIII, &rand_01](double x0){
        double x = x0;
        double r = rand_01();
        double residual = func_SwellingIII(r, x);
        while (std::abs(residual) > 1e-6) {
            auto derivative = 2 + 1 / (1 + 2 * x);
            x = x - residual / derivative;
            residual = func_SwellingIII(r, x);
        }
        return x;
    };

    double RCS = fzero(0.001);
    RCS = RCS * RCS0;
    return RCS;
}

void SensorClusterCommon::throw_message_error(const QString &errmsg)
{
    std::cerr << errmsg.toStdString() << std::endl;
}


}
