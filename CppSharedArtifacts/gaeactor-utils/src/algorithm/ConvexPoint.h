#pragma once
#include "basics.h"

#include "../../gaeactor_utils_global.h"

struct GAEACTOR_UTILS_EXPORT ConvexPoint {
    double x;
    double y;


    ConvexPoint();
    ConvexPoint(double x, double y);
    ConvexPoint(Vec2f position);

    bool operator ==(const ConvexPoint &other) const;
    Vec2f pos() const;
};
