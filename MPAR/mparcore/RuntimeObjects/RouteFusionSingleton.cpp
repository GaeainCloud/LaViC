#include "RouteFusionSingleton.h"
#include <armadillo>
#include <algorithm>
#include <cstdlib>

namespace mpar {

namespace {
int lavic_runtime_mpar_route_history_limit()
{
    const char* value = std::getenv("LAVIC_RUNTIME_MPAR_ROUTE_HISTORY_LIMIT");
    if(value && value[0] != '\0')
    {
        char* end = nullptr;
        const long parsed = std::strtol(value, &end, 10);
        if(end != value)
        {
            if(parsed <= 0)
            {
                return 0;
            }
            return static_cast<int>(std::min<long>(parsed, 4096));
        }
    }
    return 256;
}
}

RouteFusionList RouteFusionSingleton::TemporaryRouteLst;
RouteFusionList RouteFusionSingleton::ConfirmRouteLst;
RouteFusionList RouteFusionSingleton::ReserveRouteLst;
moodycamel::ConcurrentQueue<mpar::Radar1st2ndImageParameters> mpar::RouteFusionSingleton::q;

RouteFusion::RouteFusion(QObject *parent)
    : QObject(parent)
    , OriginalPointList_(new OriginalPointList(this))
{

}

void RouteFusion::from(RouteFusion *rf)
{
    this->RouteID_ = rf->RouteID_;
    this->TargetID_ = rf->TargetID_;
    this->AssoState_ = rf->AssoState_;
    this->Filter_ = rf->Filter_;
    this->PredictCenter_ = rf->PredictCenter_;
    this->Threshold_ = rf->Threshold_;
    this->TargetSpeed_ = rf->TargetSpeed_;
    this->VelocityDirection_ = rf->VelocityDirection_;
    this->RadicalSpeed_ = rf->RadicalSpeed_;
    this->FilteredPointLst_ = rf->FilteredPointLst_;
    this->QualityIndex_ = rf->QualityIndex_;

    this->OriginalPointList_->from(rf->OriginalPointList_);

    this->PosEstErr = rf->PosEstErr;
    this->PolarEstErr = rf->PolarEstErr;
    this->VelEstErr = rf->VelEstErr;
    this->EstCov = rf->EstCov;

    this->az = rf->az;
    this->el = rf->el;
    this->DwellCount = rf->DwellCount;
    this->RRPFlag = rf->RRPFlag;
    this->RRP = rf->RRP;
    this->MTDFlag = rf->MTDFlag;
    this->RDMap = rf->RDMap;

    trimRuntimeHistory(lavic_runtime_mpar_route_history_limit());
}

int RouteFusion::AssoStatePartialSumToTail()
{
    auto result = 0;
    for (auto i = 0, n = this->AssoState_.size(); i < n; ++i) {
        result += this->AssoState_.at(i);
    }
    return result;
}


int RouteFusion::AssoStatePartialSumToTail(int backIndex)
{
    auto result = 0;
    for (auto n = this->AssoState_.size(), i = n - backIndex; i < n; ++i) {
        result += this->AssoState_.at(i);
    }
    return result;
}

RouteFusionSingleton &RouteFusionSingleton::instance()
{
    static RouteFusionSingleton instance;
    return instance;
}

RouteFusionList &RouteFusionSingleton::getTemporaryRouteLst()
{
    return TemporaryRouteLst;
}

RouteFusionList &RouteFusionSingleton::getConfirmRouteLst()
{
    return ConfirmRouteLst;
}

RouteFusionList &RouteFusionSingleton::getReserveRouteLst()
{
    return ReserveRouteLst;
}

void RouteFusionSingleton::enqueueParameters(double time, int usage)
{
    const double d2r = arma::datum::pi / 180.0;
    auto& cfmroute = mpar::RouteFusionSingleton::instance().getConfirmRouteLst();
    auto rIds = cfmroute.getRouteIDs();
    for (auto rId : rIds) {
        auto r = cfmroute.getRouteFusionOrNull(rId);
        if (r) {
            auto p = r->OriginalPointList_->getOriginalPointListBackOrNull();
            if (p) {
                auto poscov = arma::norm(arma::vec({r->EstCov(0), r->EstCov(1), r->EstCov(2)}), 2);
                auto velcov = arma::norm(arma::vec({r->EstCov(3), r->EstCov(4), r->EstCov(5)}), 2);
//                std::cout << "enqueue param" << std::endl;
                q.enqueue(std::make_tuple(time,
                                          p->RErr,
                                          p->AErr.real() / d2r,
                                          p->EErr.real() / d2r,
                                          poscov,
                                          velcov,
                                          static_cast<double>(usage)));
            }
        }
    }
}

bool RouteFusionSingleton::tryDequeueRadarEvent(Radar1st2ndImageParameters &item)
{
    return q.try_dequeue(item);
}

int RouteFusionSingleton::queueSize()
{
    return q.size_approx();
}

RouteFusionList::RouteFusionList(QObject *parent)
    : QObject(parent)
{

}

RouteFusionList::~RouteFusionList()
{
    qDeleteAll(routes_);

}

bool RouteFusionList::hasRouteFusion(RouteIDType routeID)
{
    return this->routes_.contains(routeID);
}

RouteFusion *RouteFusionList::getRouteFusionOrNull(RouteIDType routeID)
{
    if (hasRouteFusion(routeID)) {
        return this->routes_.value(routeID);
    } else {
        return nullptr;
    }
}

QList<RouteIDType> RouteFusionList::getRouteIDs()
{
    return this->routes_.keys();
}

void RouteFusionList::removeRouteFusion(RouteIDType routeID)
{
    if (hasRouteFusion(routeID)) {
        auto route = this->routes_.take(routeID);
        delete route;
//        auto rf = this->routes_.take(routeID);
//        rf->reset();
//        this->routesRecycle_.append(rf);
    }
}

RouteFusion* RouteFusionList::createAndAppendRouteFusion(RouteIDType routeID)
{
    if (hasRouteFusion(routeID)) {
        return getRouteFusionOrNull(routeID);
    }
//    auto rf = new RouteFusion(this);
    auto rf = new RouteFusion(nullptr);
    rf->RouteID_ = routeID;
    this->routes_.insert(routeID, rf);
    return rf;
}

OriginalPointList::OriginalPointList(QObject *parent)
    : QObject(parent)
{

}


void OriginalPointList::createAndAppendOriginalPoint(const OriginalPoint *opnt)
{
    auto newOpnt = new OriginalPoint(this);
    newOpnt->from(opnt);
    this->originalPoints_.append(newOpnt);
    trimToLimit(lavic_runtime_mpar_route_history_limit());
}

void OriginalPointList::purgeOriginalPointList()
{
    qDeleteAll(originalPoints_);
    originalPoints_.clear();
}

int OriginalPointList::getOriginalPointListSize()
{
    return this->originalPoints_.size();
}

OriginalPoint *OriginalPointList::getOriginalPointListBackOrNull(int backIndex)
{
    if (backIndex <= 0) {
        if (this->originalPoints_.isEmpty()) {
            return nullptr;
        } else {
            return this->originalPoints_.back();
        }
    } else {
        if (backIndex <= this->originalPoints_.size() - 1) {
            return this->originalPoints_.at(this->originalPoints_.size() - backIndex - 1);
        } else {
            return nullptr;
        }
    }
}

QList<OriginalPoint *> &OriginalPointList::getOriginalPoints()
{
    return this->originalPoints_;
}

void OriginalPointList::sortAllOriginalPointsBySNR()
{
    // sort all original points by SNR by a descending order
    std::sort(this->originalPoints_.begin(), this->originalPoints_.end(), [](OriginalPoint *a, OriginalPoint *b) {
        return a->SNR > b->SNR;
    });
}

void OriginalPointList::from(OriginalPointList *oplst)
{
    purgeOriginalPointList();
    for (auto opnt : oplst->getOriginalPoints()) {
        auto p = new OriginalPoint(this);
        p->from(opnt);
        this->originalPoints_.append(p);
    }
    trimToLimit(lavic_runtime_mpar_route_history_limit());
}

void OriginalPointList::trimToLimit(int maxPoints)
{
    if(maxPoints <= 0)
    {
        return;
    }

    while(this->originalPoints_.size() > maxPoints)
    {
        delete this->originalPoints_.takeFirst();
    }
}

void RouteFusion::trimRuntimeHistory(int maxPoints)
{
    if(maxPoints <= 0)
    {
        return;
    }

    if(this->OriginalPointList_)
    {
        this->OriginalPointList_->trimToLimit(maxPoints);
    }

    if(this->FilteredPointLst_.size() > maxPoints)
    {
        this->FilteredPointLst_.remove(0, this->FilteredPointLst_.size() - maxPoints);
    }

    if(this->RRP.Tind.size() > maxPoints)
    {
        this->RRP.Tind.remove(0, this->RRP.Tind.size() - maxPoints);
    }

    const auto trimColumns = [maxPoints](arma::mat& values) {
        if(values.n_cols > static_cast<arma::uword>(maxPoints))
        {
            values.shed_cols(0, values.n_cols - static_cast<arma::uword>(maxPoints) - 1);
        }
    };

    trimColumns(this->RRP.Nscatter);
    trimColumns(this->RRP.Length);
    trimColumns(this->RRP.Coeff);
}


OriginalPoint::OriginalPoint(QObject *parent)
    : QObject(parent)
{

}

void OriginalPoint::from(const OriginalPoint *other)
{
    this->Time = other->Time;
    this->ID = other->ID;
    this->TargetID = other->ID;
    this->SNR = other->SNR;
    this->r = other->r;
    this->RadarAz = other->RadarAz;
    this->RadarEl = other->RadarEl;
    this->az = other->az;
    this->el = other->el;
    this->RErr = other->RErr;
    this->AErr = other->AErr;
    this->EErr = other->EErr;
    this->RealPos = other->RealPos;
    this->RealPolar = other->RealPos;
    this->RealVel = other->RealVel;
}



}
