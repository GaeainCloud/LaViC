#include "DemCalculator.h"
#include <qdir.h>

DemserviceStandalone* DemCalculator::demservice_standalone_ = nullptr;
QString abs_path = "";

double DemCalculator::get_elevation(double lon, double lat)
{
    _init_demservice_standalone_if_not_initialized_();
    return demservice_standalone_->getElevation(lon, lat);
}

double DemCalculator::get_canonical_height(double lon, double lat,
                                           double hgt,
                                           int refcur,
                                           int refpref)
{
    if (refcur == refpref) {
        return hgt;
    }
    if (refcur == 0 && refpref == 1) {
        // 绝对高度转化为相对高度
        auto hgtdem = get_elevation(lon, lat);
        return hgtdem - hgt;
    } else if (refcur == 1 && refpref == 0) {
        auto hgtdem = get_elevation(lon, lat);
        return hgtdem + hgt;
    } else {
        return hgt;
    }
}

void DemCalculator::init_demservice_elevation_path(const QString &abspath)
{
    if(!QDir(abs_path).exists()){
        return;
    }
    abs_path = abspath;
    if (demservice_standalone_ == nullptr) {
        auto& ds = DemserviceStandalone::getInstance();

        ds.initializeElevationPath(abs_path);
        demservice_standalone_ = &ds;

    } else {
        demservice_standalone_->initializeElevationPath(abs_path);
    }
}

void DemCalculator::_init_demservice_standalone_if_not_initialized_()
{
    if (demservice_standalone_ == nullptr) {
        auto& ds = DemserviceStandalone::getInstance();
        // C:\Users\aossci\PhugiaOS\common\demData\HGT
        if(abs_path.isEmpty()){
            ds.initializeElevationPath(QString("%1/PhugiaOS/common/demData/HGT").arg(QDir::homePath()));
            demservice_standalone_ = &ds;
        } else if(QDir(abs_path).exists()) {
            ds.initializeElevationPath(abs_path);
            demservice_standalone_ = &ds;
        }
    }
}
