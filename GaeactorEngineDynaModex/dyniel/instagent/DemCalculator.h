#ifndef DEMCALCULATOR_H
#define DEMCALCULATOR_H

#include "DemserviceStandalone.h"
#include "instagent_export_globals.h"

class INSTAGENT_EXPORT DemCalculator
{
public:

    static double get_elevation(double lon, double lat);

    /**
     * @brief get_canonical_height
     * 根据当前的ref，来转换hgt的值
     * @param lon
     * @param lat
     * @param hgt, the input height to convert
     * @param refcur, current height reference
     * @param refconvert2, convert-to height
     *          0 - convert to absolute height
     *          1 - convert to relative height
     * @return converted height
     *
     *
     */
    static double get_canonical_height(double lon,
                                       double lat,
                                       double hgt,
                                       int refcur,
                                       int refconvert2);

    static void init_demservice_elevation_path(const QString& abspath);

private:

    static void _init_demservice_standalone_if_not_initialized_();

    static DemserviceStandalone* demservice_standalone_;
};

#endif // DEMCALCULATOR_H
