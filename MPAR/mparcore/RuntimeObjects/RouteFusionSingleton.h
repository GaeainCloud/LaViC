#ifndef ROUTEFUSIONSINGLETON_H
#define ROUTEFUSIONSINGLETON_H


#include <QObject>
#include <QString>
#include "mpar_export_globals.h"
#include <iostream>
#include "MPARGlobals.h"
#include <armadillo>
#include <QVector>
#include <QMap>
#include <QUuid>
#include "concurrentqueue.h"

namespace mpar {

struct MPAR_EXPORT Filter {

    double q = 0.0;
    double r = 0.0;
    double AntAz = 0.0;
    double AntEl = 0.0;
    arma::vec6 M;
    arma::mat66 P;
    double PreTime = 0.0;
    double CurTime = 0.0;

    arma::vec3 X0;
    arma::vec3 Y0;
    arma::vec3 Z0;

    arma::mat33 PX0;
    arma::mat33 PY0;
    arma::mat33 PZ0;

    void reset() {
        q = 0.0;
        r = 0.0;
        AntAz = 0.0;
        AntEl = 0.0;
        M = {0.0,0.0,0.0,0.0,0.0,0.0};
        P = arma::zeros(6, 6);
        PreTime = 0.0;
        CurTime = 0.0;
        X0 = {0.0,0.0,0.0};
        Y0 = {0.0,0.0,0.0};
        Z0 = {0.0,0.0,0.0};
        PX0 = arma::zeros(3, 3);
        PY0 = arma::zeros(3, 3);
        PZ0 = arma::zeros(3, 3);
    }

};

class MPAR_EXPORT OriginalPoint : public QObject {

    Q_OBJECT
public:

    explicit OriginalPoint(QObject* parent);
    virtual ~OriginalPoint() {}
    void from(const OriginalPoint* other);

public:

    double Time = 0.0;
    OriginalPointID ID = 0;
    TargetIDType TargetID = 0;
    double SNR = 0.0;
    double r = 0.0;
    double RadarAz = 0.0;
    double RadarEl = 0.0;
    double az = 0.0;
    double el = 0.0;
    double RErr = 0.0;
    std::complex<double> AErr{0.0,0.0};
    std::complex<double> EErr{0.0,0.0};
    arma::vec3 RealPos{0.0,0.0,0.0};
    arma::vec3 RealPolar{0.0,0.0,0.0};
    arma::vec3 RealVel{0.0,0.0,0.0};

    void reset() {
        Time = 0.0;
        ID = 0;
        TargetID = 0;
        SNR = 0.0;
        r = 0.0;
        RadarAz = 0.0;
        RadarEl = 0.0;
        az = 0.0;
        el = 0.0;
        RErr = 0.0;
        AErr = 0.0;
        EErr = 0.0;
        RealPos = 0.0;
        RealPolar = 0.0;
        RealVel = 0.0;
    }

};

class MPAR_EXPORT OriginalPointList : public QObject {

    Q_OBJECT
public:
    explicit OriginalPointList(QObject* parent = nullptr);
    virtual ~OriginalPointList(){}

    /**
     * @brief appendOriginalPoint
     * 检查opnt中的列表指纹，是否属于当前的列表，如果列表指纹不相等（来自于其他列表的点）
     * 此时要新建一个点然后将其中值复制过来，做深拷贝，如果指纹相等，说明点来自于当前的列表，
     * 直接将数据追加到列表中即可
     * @param opnt
     */
    void createAndAppendOriginalPoint(const OriginalPoint* opnt);

    /**
     * @brief purgeOriginalPointList
     * 将使用列表中的点都转移到回收列表中
     */
    void purgeOriginalPointList();

    /**
     * @brief getOriginalPointListSize
     * @return
     */
    int getOriginalPointListSize();

    /**
     * @brief getOriginalPointListBackOrNull
     * @param backIndex 倒数第几个点，此处backIndex = 0表示倒数第一个，1表示倒数第二个，以此类推
     * @return
     */
    OriginalPoint* getOriginalPointListBackOrNull(int backIndex = 0);
    QList<OriginalPoint*> &getOriginalPoints();

    /**
     * @brief sortAllOriginalPointsBySNR
     * 按照信噪比由高到低的顺序排序
     */
    void sortAllOriginalPointsBySNR();

    void from(OriginalPointList* oplst);
    void trimToLimit(int maxPoints);

    QString listSignature() const;

private:
    QList<OriginalPoint*> originalPoints_;

};

struct MPAR_EXPORT RRPType {
    arma::vec rres;
    arma::mat rrp;
    arma::mat Nscatter;
    arma::mat Length;
    QVector<double> Tind;
    arma::mat Coeff;
    void reset() {
        rres = arma::mat();
        rrp = arma::mat();
        Nscatter = arma::mat();
        Length = arma::mat();
        Tind.clear();
        Coeff = arma::mat();
    }
};

struct MPAR_EXPORT RDMapType {
    arma::mat rres;
    arma::mat fres;
    arma::cx_mat RDData;
    void reset() {
        rres = arma::mat();
        fres = arma::mat();
        RDData = arma::cx_mat();
    }
};

class MPAR_EXPORT RouteFusion : public QObject
{
    Q_OBJECT
public:

    explicit RouteFusion(QObject* parent);

    void from(RouteFusion* rf);
    void trimRuntimeHistory(int maxPoints);

    // 航迹ID
    RouteIDType     RouteID_;
    // 目标ID
    TargetIDType    TargetID_;
    // 关联状态
    QList<int>      AssoState_;
    // 航迹融合数据
    Filter        Filter_;
    // % 预测目标位置[Xt,Yt,Zt]中心值
    arma::vec3 PredictCenter_;
    // % 波门门限值，更合理的情形是针对临时/确认航迹有所差异
    double Threshold_ = 100.0;
    // % 目标飞行速度大小
    double TargetSpeed_ = 0.0;
    // % 目标速度方向(实际上是在XOZ平面内的投影分量)
    double VelocityDirection_ = 0.0;
    // % 径向速度测量值(通过MTD处理获取)
    double RadicalSpeed_ = 0.0;
    // % 它实际上是一个列表，当前仅有一个值
    QVector<arma::vec3> FilteredPointLst_;
    // 质量指数
    double QualityIndex_ = 0.0;
    // % 初始点仅有一个，实际上是一个列表
    OriginalPointList* OriginalPointList_ = nullptr;
    // 位置估计误差
    arma::vec3 PosEstErr{0.0,0.0,0.0};
    // 极坐标位置估计误差
    arma::vec3 PolarEstErr{0.0,0.0,0.0};
    // 速度估计误差
    arma::vec3 VelEstErr{0.0,0.0,0.0};
    // 估计协方差
    arma::vec6 EstCov{0.0,0.0,0.0,0.0,0.0,0.0};
    // 方位角
    double az = 0.0;
    // 俯仰角
    double el = 0.0;
    // 驻留计数
    int32_t DwellCount = 0;
    // RRP标志位
    int32_t RRPFlag = 0;
    // 二维像相关参数
    RRPType RRP;
    // MTD标志位
    int MTDFlag = 0;
    // RDMap
    RDMapType RDMap;

    void reset() {
        RouteID_ = 0;
        TargetID_ = 0;
        AssoState_.clear();
        Filter_.reset();
        PredictCenter_.zeros();
        Threshold_ = 0.0;
        TargetSpeed_ = 0.0;
        VelocityDirection_ = 0.0;
        RadicalSpeed_ = 0.0;
        FilteredPointLst_.clear();
        QualityIndex_ =.0;
        OriginalPointList_->purgeOriginalPointList();
        PosEstErr.zeros();
        PolarEstErr.zeros();
        VelEstErr.zeros();
        EstCov.zeros();
        az = 0.0;
        el = 0.0;
        DwellCount = 0;
        RRPFlag = 0;
        RRP.reset();
        MTDFlag = 0;
        RDMap.reset();
    }

    /**
     * @brief AssoStatePartialSumToTail
     * sum the item integers from `index` to the end
     * @param index
     * @return
     */
    int AssoStatePartialSumToTail();

    /**
     * @brief AssoStatePartialSumToTail
     * sum the item integers from `end - backIndex` to the end
     * @param backIndex
     * @return
     */
    int AssoStatePartialSumToTail(int backIndex);

};

class MPAR_EXPORT RouteFusionList : public QObject
{
    Q_OBJECT
public:
    explicit RouteFusionList(QObject* parent = nullptr);
    virtual ~RouteFusionList();
    bool hasRouteFusion(RouteIDType routeID);

    /**
     * @brief createAndAppendRouteFusion
     * 指定routeID获得RouteFusion，如果已存在，那么直接返回RouteFusion对象，同getRouteFusionOrNull
     * @param routeID
     * @return
     */
    RouteFusion* createAndAppendRouteFusion(RouteIDType routeID);

    /**
     * @brief getRouteFusionOrNull
     * @param routeID
     * @return
     */
    RouteFusion* getRouteFusionOrNull(RouteIDType routeID);

    /**
     * @brief getRouteIDs
     * 获取排序号的航路ID列表
     * @return
     */
    QList<RouteIDType> getRouteIDs();

    /**
     * @brief removeRouteFusion
     * 回收路径融合对象
     * @param routeID
     */
    void removeRouteFusion(RouteIDType routeID);

private:

    QMap<RouteIDType, RouteFusion*> routes_;
//    QList<RouteFusion*> routesRecycle_;
};



class MPAR_EXPORT RouteFusionSingleton
{
public:

    static RouteFusionSingleton& instance();

    RouteFusionList& getTemporaryRouteLst();
    RouteFusionList& getConfirmRouteLst();
    RouteFusionList& getReserveRouteLst();

    void enqueueParameters(double time, int usage);
    bool tryDequeueRadarEvent(Radar1st2ndImageParameters& item);
    int queueSize();

private:

    RouteFusionSingleton() = default;
    ~RouteFusionSingleton() = default;
    RouteFusionSingleton(const RouteFusionSingleton&) = delete;
    RouteFusionSingleton& operator=(const RouteFusionSingleton&) = delete;

private:

    static RouteFusionList TemporaryRouteLst;
    static RouteFusionList ConfirmRouteLst;
    static RouteFusionList ReserveRouteLst;

    static moodycamel::ConcurrentQueue<Radar1st2ndImageParameters> q;
};

}



#endif // ROUTEFUSIONSINGLETON_H
