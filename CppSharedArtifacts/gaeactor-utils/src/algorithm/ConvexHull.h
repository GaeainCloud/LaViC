#pragma once
#include <vector>
#include <stack>
#include <string>

#include "../../gaeactor_utils_global.h"
#include "ConvexPoint.h"

class GAEACTOR_UTILS_EXPORT ConvexHull {
    typedef std::vector<const ConvexPoint*>::iterator PointIter;
    typedef std::vector<const ConvexPoint*>::const_iterator CPointIter;

public:
	ConvexHull();
    explicit ConvexHull(std::stack<const ConvexPoint*> hull);


    void addPoint(const ConvexPoint& point);
	void clear();

	int getSize() const;
    const ConvexPoint* getPoint(int index) const;

    bool containsPoint(const ConvexPoint& point) const;

	~ConvexHull();
	std::string String() const;

    std::vector<const ConvexPoint*> points;

};

