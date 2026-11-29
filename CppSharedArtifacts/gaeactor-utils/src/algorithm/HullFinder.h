#pragma once

#include "ConvexHull.h"
#include "ConvexPointSet.h"
#include "../../gaeactor_utils_global.h"

enum HullAlgoState { SORT_DONE, CANDIDATE_ADDED, CANDIDATE_POPED, FINISHED };

struct GAEACTOR_UTILS_EXPORT HullState {
  HullAlgoState state = SORT_DONE;
  std::stack<const ConvexPoint *> candiates;
  const ConvexPoint *pointThatCausedPop = nullptr;
  ConvexHull hull;
  int step = 0;

  static HullState CandidateAdded(std::stack<const ConvexPoint *> candiates, int step);
  static HullState CandidatePoped(std::stack<const ConvexPoint *> candiates,
      const ConvexPoint *point, int step);
  static HullState SortDone( int step);
  static HullState HullFound(ConvexHull hull);
private:
  HullState() = default;
};

class GAEACTOR_UTILS_EXPORT ConvexHullHelper
{
public:
  ConvexHullHelper();
  ~ConvexHullHelper();
  static ConvexHull findConvexHull(ConvexPointSet *pointSet);
  static HullState findConvexHullStep(ConvexPointSet *pointSet, int simulateUntilStep);
};
