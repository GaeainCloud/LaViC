#ifndef UUVUTILITIES_H
#define UUVUTILITIES_H

class UUVUtilities
{
public:
    UUVUtilities();

    static void lonlat2xy(double loni, double lati,
                          double origin_loni,
                          double origin_lati,
                          double &x,
                          double &y);

    static void xy2lonlat(double x, double y,
                          double origin_loni, double origin_lati,
                          double &loni, double &lati);
};

#endif // UUVUTILITIES_H
