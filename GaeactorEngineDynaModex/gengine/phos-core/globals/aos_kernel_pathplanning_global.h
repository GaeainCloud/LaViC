#ifndef AOS_KERNEL_PATHPLANNING_H
#define AOS_KERNEL_PATHPLANNING_H

#include <armadillo>
#include <QList>
#include <QMap>
#include "aos_kernel_global_base.h"
namespace aos {

enum PathPointInOutFieldFeature {
    PathPointStart = -1000,
    PathPointPreEnteringField = -101,
    PathPointEnteringField = -100,
    PathPointNeutral = 0,
    PathPointInFieldGeneral = 1,
    PathPointOutFieldArcCenter = 2,
    PathPointExitingField = 100,
    PathPointPostExitingField = 101,
    PathPointEnd = 1000
};

struct PathPointInOutFieldFeatureName
        : public QMap<PathPointInOutFieldFeature, QString> {

    PathPointInOutFieldFeatureName() {

        operator[](PathPointStart) = "Start";
        operator[](PathPointPreEnteringField) = "PreEntering";
        operator[](PathPointEnteringField) = "Entering";
        operator[](PathPointNeutral) = "Neutral";
        operator[](PathPointInFieldGeneral) = "InFieldGeneral";
        operator[](PathPointOutFieldArcCenter) = "ArcCenter";
        operator[](PathPointExitingField) = "Exiting";
        operator[](PathPointPostExitingField) = "PostExit";
        operator[](PathPointEnd) = "End";
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(PathPointInOutFieldFeatureName , ppnt_io_field_features_name)

struct PathPointInOutFieldFeatureHelper
        : public QMap<QString, PathPointInOutFieldFeature> {

    PathPointInOutFieldFeatureHelper() {

        operator[]("Start") = PathPointStart;
        operator[]("PreEntering") = PathPointPreEnteringField;
        operator[]("Entering") = PathPointEnteringField;
        operator[]("Neutral") = PathPointNeutral;
        operator[]("InFieldGeneral") = PathPointInFieldGeneral;
        operator[]("ArcCenter") = PathPointOutFieldArcCenter;
        operator[]("Exiting") = PathPointExitingField;
        operator[]("PostExit") = PathPointPostExitingField;
        operator[]("End") = PathPointEnd;

    }

    static QStringList list() {
        QStringList l;
        l << "Start"
          << "PreEntering"
          << "Entering"
          << "Neutral"
          << "InFieldGeneral"
          << "ArcCenter"
          << "Exiting"
          << "PostExit"
          << "End"
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(PathPointInOutFieldFeatureHelper , ppnt_io_field_features_helper)

enum PathPointInOutFieldTurnDirection {

    PathPointAntiClockWise = -1,
    PathPointNoBackAndForth = 0,
    PathPointClockWise = 1
};


struct PathPointFeaturePack {

    PathPointInOutFieldFeature iofeat = aos::PathPointNeutral;
    PathPointInOutFieldTurnDirection  backforthdir;
    arma::rowvec extpnt;
    double offset;

    PathPointFeaturePack(PathPointInOutFieldFeature iof,
                         PathPointInOutFieldTurnDirection bafd,
                         arma::rowvec extpnt,
                         double offset)
        : iofeat(iof)
        , backforthdir(bafd)
        , extpnt(extpnt)
        , offset(offset)
    {}
    PathPointFeaturePack(const PathPointFeaturePack& ppfp)
        : iofeat(ppfp.iofeat)
        , backforthdir(ppfp.backforthdir)
        , extpnt(ppfp.extpnt)
        , offset(ppfp.offset)
    {}
    PathPointFeaturePack& operator=(const PathPointFeaturePack& ppfp) {
        this->iofeat = ppfp.iofeat;
        this->backforthdir = ppfp.backforthdir;
        this->extpnt = ppfp.extpnt;
        this->offset = ppfp.offset;
        return *this;
    }
};

struct PathPlanned {

    /**
     * path points
     */
    arma::mat path;
    /**
     * waypoint in/out field features,
     *          -1: entering field
     *           0: neutural
     *           1: exiting field
     *          waypoint rotational direction features
     *        featpacks size equals number of path points
     */
    QList<aos::PathPointFeaturePack> featpacks;

    PathPlanned() {}

    PathPlanned(arma::mat path,
                QList<aos::PathPointFeaturePack> featpacks)
        : path(path)
        , featpacks(featpacks)
    {}
    PathPlanned(const PathPlanned& pp)
        : path(pp.path)
        , featpacks(pp.featpacks)
    {}
    PathPlanned& operator=(const PathPlanned& pp) {
        this->path = pp.path;
        this->featpacks = pp.featpacks;
        return *this;
    }
};

}

#endif // AOS_KERNEL_PATHPOINT_H
