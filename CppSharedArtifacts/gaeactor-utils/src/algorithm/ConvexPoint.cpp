#include "ConvexPoint.h"
#include <math.h>

ConvexPoint::ConvexPoint()
    : x(0)
    , y(0) {
}


ConvexPoint::ConvexPoint(double x, double y)
    : x(x)
    , y(y) {
}

ConvexPoint::ConvexPoint(Vec2f position)
    : x(position.x)
    , y(position.y) {
}

bool ConvexPoint::operator ==(const ConvexPoint &other) const
{
    if(this == &other)
        return true;
    return ((fabs(x - other.x)<0.00001f) & (fabs(y - other.y)<0.00001f));
}

Vec2f ConvexPoint::pos() const {
    return Vec2f(x, y);
}
