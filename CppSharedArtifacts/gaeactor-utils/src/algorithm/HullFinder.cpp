#include "ConvexHull.h"
#include "HullFinder.h"
#include "ConvexPoint.h"
#include "ConvexPointSet.h"
#include "utils.h"
#include <assert.h>
#include <iostream>
//#include <iostream>

const bool USE_CUSTOM_ALGO_FIX = true;
//
//			 ___0__
//        __/      \__
//       /     x      \
//		4______________1
//
// If this pattern is generated, and on position x both points 2 and 3 are
// placed (exact same coordinates),
// Graham's scan fails. We provided a simple fix that recognises this situation
// and doesn't put (3) on the
// convex hull.
// This fix can be activated/deactivated with the given flag

const float EPS = 0.00001f;

ConvexHull ConvexHullHelper::findConvexHull(ConvexPointSet *pointSet) {

  int pointCount = pointSet->getSize();

  pointSet->sortPointsByAngle();

  if (pointCount <= 3) { // The points are already a convex hull
    ConvexHull hull;
    for (int i = 0; i < pointCount; ++i) {
      hull.addPoint(*pointSet->getPoint(i));
    }
    if (pointCount > 0) {
      hull.addPoint(*pointSet->getPoint(0));
    }
    return hull;
  }

  std::stack<const ConvexPoint *> candiates;

  const ConvexPoint *prev;
  const ConvexPoint *now;

  candiates.push(pointSet->getLastPoint());
  candiates.push(pointSet->getReferencePoint()); // Is always the first (idx 0)
  // element in the point set

  for (int i = 1; i < pointCount;) {
    const ConvexPoint *point = pointSet->getPoint(i);

    now = candiates.top();
    candiates.pop();
    prev = candiates.top();
    candiates.push(now);

    if (isCCW(prev->pos(), now->pos(), point->pos())) {
      if (point->pos() == now->pos() && USE_CUSTOM_ALGO_FIX) {
        std::cout << "I saved your algorithm" << std::endl;
      } else {
        candiates.push(point);
      }
      ++i;
    } else {
      candiates.pop();
    }
  }

  ConvexHull hull(candiates);
  return hull;
}

HullState ConvexHullHelper::findConvexHullStep(ConvexPointSet *pointSet, int simulateUntilStep) {

  int step = 0;

  int pointCount = pointSet->getSize();

  pointSet->sortPointsByAngle();

  //++step;
  if (step++ == simulateUntilStep) // sort done -> update numbers
  {
    return HullState::SortDone(step);
  }

  if (pointCount <= 3) { // The points are already a convex hull
    ConvexHull hull;
    for (int i = 0; i < pointCount; ++i) {
      hull.addPoint(*pointSet->getPoint(i));
    }
    if (pointCount > 0) {
      hull.addPoint(*pointSet->getPoint(0));
    }
    return HullState::HullFound(hull);
  }

  std::stack<const ConvexPoint *> candiates;

  const ConvexPoint *prev;
  const ConvexPoint *now;

  candiates.push(pointSet->getLastPoint());
  candiates.push(pointSet->getReferencePoint()); // Is always the first (idx 0)
                                                 // element in the point set

  //++step;
  if (step++ == simulateUntilStep) // break print candidates
  {
    return HullState::CandidateAdded(candiates, step);
  }

  for (int i = 1; i < pointCount;) {
    const ConvexPoint *point = pointSet->getPoint(i);

    now = candiates.top();
    candiates.pop();
    prev = candiates.top();
    candiates.push(now);

    if (isCCW(prev->pos(), now->pos(), point->pos())) {
      candiates.push(point);
      // std::cout << "adding " << i << std::endl;
      ++i;

      //++step;
      if (step++ == simulateUntilStep) // break print candidates
      {
        return HullState::CandidateAdded(candiates, step);
      }
    } else {
      //++step;
      if (step++ == simulateUntilStep) // break print candidates
      {
        return HullState::CandidatePoped(candiates, point, step);
      }
      // std::cout << "pop" << std::endl;
      candiates.pop();
    }
  }
  ConvexHull hull(candiates);
  return HullState::HullFound(hull);
}

// Hull state
HullState HullState::CandidateAdded(std::stack<const ConvexPoint *> candiates,
                                    int step) {
  HullState state;
  state.state = CANDIDATE_ADDED;
  state.candiates = candiates;
  state.step = step;
  return state;
}

HullState HullState::CandidatePoped(std::stack<const ConvexPoint *> candiates,
                                    const ConvexPoint *point, int step) {
  HullState state;
  state.state = CANDIDATE_POPED;
  state.candiates = candiates;
  state.pointThatCausedPop = point;
  state.step = step;
  return state;
}

HullState HullState::SortDone(int step) {
  HullState state;
  state.state = SORT_DONE;
  state.step = step;
  return state;
}

HullState HullState::HullFound(ConvexHull hull) {
  HullState state;
  state.hull = hull;
  state.state = FINISHED;
  return state;
}

// HullState::HullState()
//{
//}
