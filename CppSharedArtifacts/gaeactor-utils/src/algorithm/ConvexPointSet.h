#ifndef COVEXPOINTSET_H
#define COVEXPOINTSET_H

#include <vector>
#include <string>

#include "ConvexPoint.h"
#include "../../gaeactor_utils_global.h"

class GAEACTOR_UTILS_EXPORT ConvexPointSet
{
    typedef std::vector<const ConvexPoint*>::iterator PointIter;
    const ConvexPoint* referencePoint;				// bottom/right-most point; Is updated everytime the ConvexPointSet is modified
	
    PointIter getPointIter(const ConvexPoint* point);

    bool updateReferencePoint(const ConvexPoint& newPoint);

public:
    std::vector<const ConvexPoint*> points;

    typedef bool PointComperator(const ConvexPoint* a, const ConvexPoint* b);

    ConvexPointSet();

    bool addPoint(const ConvexPoint& point);
    bool removePoint(const ConvexPoint& point);

	//bool addPoints(std::vector<const Point*> points);
	void clear();

	void sortPoints(PointComperator comperator);
	void sortPointsByAngle();

	int getSize() const;
    const ConvexPoint* getPoint(int index) const;
    const ConvexPoint* getLastPoint() const;
    const ConvexPoint* getReferencePoint() const;


	//void findConvexHull();


	std::string String() const;

    ~ConvexPointSet();
};
#endif
