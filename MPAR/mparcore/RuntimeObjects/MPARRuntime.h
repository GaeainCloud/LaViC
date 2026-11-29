#ifndef MPARRUNTIME_H
#define MPARRUNTIME_H

#include <QObject>
#include <QList>
#include <armadillo>
#include "MPARGlobals.h"
#include "ParameterSettings/EchoParams.h"
#include "ParameterSettings/JamParams.h"
#include "mpar_export_globals.h"
#include <QByteArray>

namespace mpar {

class RouteFusion;
class Filter;
class OriginalPoint;
class MPARParam;
class RadarExecutionResult;
class ScheduleEvent;
class OriginalPointList;
class TxSigPattern;
class MPAR_EXPORT MPARRuntime : public QObject
{
    Q_OBJECT
public:
    explicit MPARRuntime(QObject *parent);

    /**
     * @brief initialize
     *
     */
    void initialize();

public slots:

    void slot_step_mpar(QByteArray TargetPos,
                        QByteArray TargetVel,
                        QByteArray TargetRCS);

signals:

    void sig_mpar_return();

public:


    /**
     * @brief stepAdvance
     * 注意这个函数是通过直接给定目标位置来计算目标发现的，多多少少违反了因果关系
     * 也就是说，雷达既然是用来发现目标位置的装置，那么不应该通过给定目标位置来计算目标位置
     * 而是通过直接分析回波信号来计算目标位置，stepSignals函数迭代方式就是通过处理信号方式
     * 完成目标位置的发现和判定
     *
     * 但本函数主要用于早起算法验证和精度计算
     *
     * 注意由于目标之间的间距有可能影响雷达分辨目标，因而目标的位置坐标有可能是呈批发送来的
     * @param TargetPos
     * @param TargetVel
     * @param TargetRCS
     */
    void stepAdvance(const arma::mat& TargetPos,
                     const arma::mat& TargetVel,
                     const arma::vec& TargetRCS);

    /**
     * @brief buildTargetSignals
     * 根据目标位置，构造返回信号
     * @param TargetPos
     * @param TargetVel
     * @param TargetRCS
     * @return
     */
    int buildTargetSignals(const arma::mat& TargetPos,
                           const arma::mat& TargetVel,
                           const arma::vec& TargetRCS);

    /**
     * @brief stepAdvanceSignals
     * 通过直接分析回波信号来计算目标位置，stepSignals函数迭代方式就是通过处理信号方式
     * 完成目标位置的发现和判定，处理buildTargetSignals函数返回的目标信号
     */
    void stepAdvanceSignals();

private:

    void BeamRequestClear(int CurSimFrame);

private:


    /**
     * @brief CurrentFilterInitialize
     * %CurrentFilterInitialize  基于当前统计模型的航迹跟踪滤波器初始化
        % 输入参数：
        %   AntAz       雷达天线阵面方位角，rad
        %   AntEl       雷达天线阵面俯仰角，rad
        %   q           状态方程建模误差，m
        %   r           量测误差值，m
        % 输出参数：
        %   Filter      经过初始化处理后的航迹跟踪滤波器(注意:尚未进行起始操作)

     * @param filter
     * @param AntAz
     * @param AntEl
     * @param q
     * @param r
     */
    void CurrentFilterInitialize(mpar::Filter* filter, double AntAz, double AntEl, double q, double r);


    /**
     * @brief CurrentFilterExecution
     *  %CurrentFilterExecution  航迹跟踪滤波器滤波处理
        % 输入参数：
        %   Filter      单目标跟踪滤波器相关状态
        %   Param       单目标跟踪滤波器相关参数
        %   Point       当前关联点迹(信号处理器报告)
        %   Flag        执行标识（预测/更新）
        % 输出参数：
        %   Filter      更新后的单目标跟踪滤波器
     * @param filter
     * @param opnt
     * @param Flag
     */
    void CurrentFilterExecution(mpar::Filter* filter, mpar::OriginalPoint* opnt, const QString& Flag);

    /**
     * @brief CurrentFilterCore
     * CurrentFilterCore  当前统计模型Kalman滤波处理核心流程(针对X,Y,Z三维分别执行)
     * @param X
     * @param PX
     * @param Z
     * @param Trans
     * @param Phi
     * @param Q2
     * @param R
     * @param scale
     * @param Flag
     * @param rX
     * @param rPX
     */
    void CurrentFilterCore(const arma::vec3& X,
                           const arma::mat33& PX,
                           const double Z,
                           const arma::mat33& Trans,
                           const arma::mat33& Phi,
                           const arma::rowvec& H,
                           const arma::mat33& Q2,
                           const double R,
                           const double scale,
                           const QString& Flag,
                           arma::vec3& rX,
                           arma::mat33& rPX);


    /**
     * @brief CurrentFilterStart
     *  function RouteLst = CurrentFilterStart(RouteLst,ind,PointLst,RMParam)
        %CurrentFilterStart  航迹跟踪滤波器起始操作(至少三点)
        % 输入参数：
        %   RouteLst    所有的临时航迹列表
        %   ind         特定的临时航迹编号
        %   PointLst    探测点迹列表
        %   RMParam     航迹管理相关参数
        % 输出参数：
        %   RouteLst    经过更新之后的临时航迹列表(航迹滤波器已更新)

     * @brief CurrentFilterStart
     * @param route
     * @param pointLst
     */
    void CurrentFilterStart(RouteFusion * route,
                            OriginalPointList* pointLst);


private:


    /**
     * @brief RouteStart
     * %RouteStart     依据输入的探测点迹序列，开始临时航迹起始操作
        % 输入参数：
        %   RouteLst    所有的临时航迹列表
        %   ind         特定的临时航迹编号
        %   PointLst    探测点迹列表
        %   RMParam     航迹管理相关参数
        % 输出参数：
        %   RouteLst    经过更新之后的临时航迹列表
     * @param route
     * @param pointLst
     */
    void RouteStart(RouteFusion * route,
                    OriginalPointList* pointLst);

    /**
     * @brief RouteEnd
     * %RouteEnd 航迹结束操作
        % 输入参数：
        %   Route    待操作航迹
        %   Flag     处理标记
        % 输出参数：
        %   IsEnd    是否执行航迹结束操作
     * @param route
     * @param Flag
     * @return isEnd
     */
    bool RouteEnd(RouteFusion * route,
                  const QString& Flag);

    /**
     * @brief RouteTrack
     * %RouteTrack 航迹跟踪操作
     *
     * @param rf
     * @param Flag     处理类型（预测 PREDICT /更新操作 UPDATE）
     *
     */
    void RouteTrack(mpar::RouteFusion* rf, const QString& Flag);

    /**
     * @brief RouteAssociation
     * 点迹-航迹关联判决操作
     * @param route
     * @param pointLst
     * @return
     */
    bool RouteAssociation(RouteFusion * route,
                          OriginalPointList* pointLst);

    /**
     * @brief RouteConfirm
     * %RouteConfirm 航迹确认操作
        % 输入参数：
        %   Route         待操作航迹
        %   Param         初始化参数（主要是转航迹确认标识位）
        % 输出参数：
        %   IsConfirm     是否转为确认航迹标识位
     * @param route
     * @return
     */
    bool RouteConfirm(RouteFusion * route);


    /**
     * @brief RouteLostTrackDecision
     * %LostTrackDecision 航迹结束操作
        % 输入参数：
        %   Route    待操作航迹
        % 输出参数：
        %   IsEnd    是否执行航迹结束操作


     * @param route
     * @return
     */
    bool LostTrackDecision(RouteFusion * route);

    /**
     * @brief TrackFilterGen
     * @param route
     * @param point
     */
    void TrackFilterGen(RouteFusion * route, OriginalPoint* point);



    /**
     * @brief RouteQuality
     * %RouteQuality 航迹质量定量计算
        % 输入参数：
        %   Route         待评价航迹
        % 输出参数：
        %   QualityIndex  航迹质量量化取值
     * @param rf, RouteFusion
     * @return
     */
    double RouteQuality(RouteFusion *rf);

private:


    /**
     * @brief RRPProcess
     *

    %RRPProcess   成像处理操作流程
        % 输入参数：
        %   Route       提出成像请求的航迹
        %   Event       当前雷达事件
        %   TargetPos   传入的当前目标运动状态
        %   TargetVel   传入的当前目标运动速度(三维)
        %   TargetRCS   传入的当前目标RCS取值
        %   MPARParam   相控阵雷达战技参数
        % 输出参数：
        %   Route       更新后的航迹状态

    * @param route
    * @param event
    * @param TargetPos
    * @param TargetVel
    * @param TargetRCS
    */
    void RRPProcess(RouteFusion * route,
                    ScheduleEvent * event,
                    const arma::vec3 &TargetPos,
                    const arma::vec3 &TargetVel,
                    const double &TargetRCS);

    /**
        %StretchProcess 对宽带回波信号执行STRETCH处理方法提取一维距离像特征，即全去斜率脉压处理方法
        % 输入参数
        %   nscat        在接收窗内存在的散射点数目
        %   taup         脉冲宽度，单位为s
        %   f0           LFM信号起始频率值，Hz
        %   b            LFM信号调制带宽，单位为Hz
        %   rrec         距离接收窗，单位为m
        %   scat_range   多散射点分布的距离值（落在接收窗中），单位为m
        %   scat_rcs     各散射点对应的RCS值，m^2
        %   winid        采用的窗函数类型
        %   SNR          外部输入的信噪比，dB
        %   Njam         一维距离像干扰执行的次数
        %   Tdelay       每次转发延迟的时间(s)
        % 输出参数采用图形方式来表述
        %   rres         按照预设的距离接收窗，进行离散后的取值
        %   rrp          经过STRETCH处理后的波形，即一维距离像
        %   rrpt         真实空中平台对应的一维距离像(作为对照参考模板)
     *
     */
    void StretchProcess(const int nscat,
                        const double taup,
                        const double f0,
                        const double b,
                        const double rrec,
                        const arma::vec& scat_range,
                        const arma::vec& scat_rcs,
                        const int winid,
                        const double SNR,
                        const int Njam,
                        const double Tdelay,
                        arma::vec& rres,
                        arma::vec& rrp,
                        arma::vec& rrpt);


    /**
     * @brief RRPExtraction
     *
     *
     * %RRPExtraction   依据预设的门限系数，提取距离像相关特征
        % 输入参数
        %  RRP          经过距离像处理后提取出的一维距离像
        %  RRPTem       经过距离像处理后提取出的一维距离像模板(即理论值)
        %  ScaTh        预设的散射中心幅度阈值
        %  RLenTh       预设的径向长度幅度阈值
        %  Rwid         距离接收窗长度值
        % 输出参数
        %  Nscatter     提取出的散射强点个数
        %  RLen         提取出的距离像长度，m
     * @param rrp
     * @param rrpt
     * @param ScaTh
     * @param RLenTh
     * @param rrec
     *
     * @param Nscatter
     * @param RLen
     *
     */
    void RRPExtraction(const arma::vec& rrp,
                       const arma::vec& rrpt,
                       const double ScaTh,
                       const double RLenTh,
                       const double rrec,
                       arma::vec2& Nscatter,
                       arma::vec2& RLen);

    /**
     * @brief RRPRecognition
     *
     * %RRPRecognition   距离像识别主程序
        % 输入参数
        %   Nscatter    提取出的散射强点个数(有两维)
        %   RLen        提取出的距离像长度(有两维)，m
        %   RRP         对应的一维距离像，相对幅度值
        %   RRPTem      对应的一维距离像模板，相对幅度值
        % 输出参数
        %   Coeff       对应的关联概率矩阵(共四维)
     * @param Nscatter
     * @param RLen
     * @param rrp
     * @param rrpt
     * @param Coeff
     */
    void RRPRecognition(const arma::vec2& Nscatter,
                        const arma::vec2& RLen,
                        const arma::vec& rrp,
                        const arma::vec& rrpt,
                        arma::vec4& Coeff);



private:


    /**
     * @brief MTDProcess
     *
     *
        %MTDProcess   通过MTD处理提取径向速度操作流程
        % 输入参数：
        %   Route       提出成像请求的航迹
        %   Event       当前雷达事件
        %   TargetPos   传入的当前目标运动状态
        %   TargetVel   传入的当前目标运动速度(三维)
        %   TargetRCS   传入的当前目标RCS取值
        %   MPARParam   相控阵雷达战技参数
        % 输出参数：
        %   Route       更新后的航迹状态
     *
     * @param route
     * @param event
     * @param TargetPos
     * @param TargetVel
     * @param TargetRCS
     */
    void MTDProcess(RouteFusion * route,
                    ScheduleEvent * event,
                    const arma::vec3 &TargetPos,
                    const arma::vec3 &TargetVel,
                    const double &TargetRCS);

private:

    /**
     * %CFARDecision  执行CFAR检测结果定心操作
        % 输入参数
        %  Dec       CFAR检测器输出的原始判决结果
        % 输出参数
        %  IsDetect  目标检测成功标识位
        %  CFARInd   具体对应的序号
     * 
     */
    void CFARDecision(const arma::uvec& Dec,
                      bool& IsDetect,
                      QVector<int>& CFARInd);


    /**
     * %CFARDetector  采用恒虚警检测器来执行检测判决
        %  输入参数：
        %      x－－待处理序列
        %      CFARType－－CFAR算法类型 （0：单元平均CFAR；1：取大，2，取小；3，待补充）
        %      RadarState－－雷达状态（0：正常状态；1：干扰状态）
        %  输出参数：
        %      y－－处理结果
        %      Th－－动态(浮动)门限值
     * 
     */
    void CFARDetector(const arma::vec& x,
                      const int CFARType,
                      const int RadarState,
                      arma::uvec& y,
                      arma::vec& Th);



private:

    /**
     * @brief RadarAntennaInitialize
     * 触发运行静态数据配置包中的雷达天线
    */
    void RadarAntennaInitialize();

    /**
     * @brief RadarAngleDiffSlope
     *
        %RadarAngleDiffSlope     计算对应的测角斜差率
        %输入参数：
        %   BeamAz              雷达波束在天线阵面坐标系内的方位角，rad
        %   BeamEl              雷达波束在天线阵面坐标系内的俯仰角，rad
        %   SubBeamPattern      单个波束方向图相关参数，结构体，
        %   BeamShift           求解和差波束的偏转角度，结构体，
        %   FitCoeff            用于拟合单个波束方向图特性的参数，结构体
        %   MaxGain             天线增益最大值，单位为dB
        %输出参数：
        %   AngleDiff           波束测角差斜率，包括方位差、俯仰差两个通道的
     */
    void RadarAngleDiffSlope(const double BeamAz,
                             const double BeamEl,
                             const double MaxGain,
                             arma::vec2& AngleDiff);

    /**
     * @brief RadarGainCalculate
        %RadarGainCalculate     计算波束在目标方向的增益
        %输入参数：
        %   BeamAz          雷达波束在天线阵面坐标系内的方位角，rad
        %   BeamEl          雷达波束在天线阵面坐标系内的俯仰角，rad
        %   TargetAz        目标在指向方位坐标系下的方位偏差角，rad
        %   TargetEl        目标在指向方位坐标系下的俯仰偏差角，rad
        %       SubBeamPattern  单个波束方向图相关参数，结构体，
        %       BeamShift       求解和差波束的偏转角度，结构体，
        %       FitCoeff        用于拟合单个波束方向图特性的参数，结构体
        %   MaxGain         天线增益最大值，单位为dB
        %   nFlag           用于计算增益的标识位（0或1）
        %输出参数：
        %   Gain            波束(即雷达)在目标方向处的增益值，三维矢量，即和、方位差、俯仰差三通道增益值，非dB形式

     */
    arma::vec3 RadarGainCalculate(const double BeamAz,
                                  const double BeamEl,
                                  const double TargetAz,
                                  const double TargetEl,
                                  const double MaxGain,
                                  const int nFlag);


    /**
     * @brief 
        %SubBeamGainCalculate     计算子波束在目标方向处的增益值
        %输入参数：
        %   SubAlpha        子波束在方位向上的偏差角，rad
        %   SubBeta         子波束在俯仰向上的偏差角，rad
        %   TargetAlpha     目标在指向方位坐标系下的方位偏差角，rad
        %   TargetBeta      目标在指向方位坐标系下的俯仰偏差角，rad
        %   BeamAlpha       主波束在阵面方位坐标系下的方位偏差角，rad
        %   BeamBeta        主波束在阵面方位坐标系下的俯仰偏差角，rad
        %   SubBeamPattern  单个波束方向图相关参数，结构体，
        %   FitCoeff        用于拟合单个波束方向图特性的参数，结构体
        %输出参数：
        %   Gain            子波束在目标方向处的增益值，非dB形式
     */
    double SubBeamGainCalculate(const double SubAlpha,
                                const double SubBeta,
                                const double TargetAlpha,
                                const double TargetBeta,
                                const double BeamAlpha,
                                const double BeamBeta);


    void RadarExecution(BeamRequestOptions option,
                        mpar::ScheduleEvent * event,
                        const arma::mat& TargetPos,
                        const arma::mat& TargetVel,
                        const arma::vec& TargetRCS);

    /**
     * @brief RadarSignalProcess
     * @param TarPos, % 转换为球坐标系，便于后续执行测量解算操作
     * @param TargetRCS
     * @param beamPos
     * @param dwelltime
     * @param IsJam
     * @param TransmiteTime
     */
    void RadarSignalProcess(const arma::vec3& TarPos,
                            const double TargetRCS,
                            const arma::rowvec& beamPos,
                            const double dwelltime,
                            const int IsJam,
                            const double TransmiteTime,
                            bool& IsDetected,
                            arma::vec& snr,
                            arma::mat& MeasPos,
                            arma::cx_mat& AErr,
                            arma::mat& Sig,
                            arma::vec& Eva);



private:

    /**
        %JamPowerCalculate     计算接收干扰功率
        %输入参数：
        %   param       输入计算参数，详见结构体定义
        %输出参数：
        %   RxPower     计算得到的三通道干扰功率取值
        %   RxGain      三通道的接收增益值
     * 
     */
    void JamPowerCalculate(arma::vec3& RxPower,
                           arma::vec3& RxGain);



private:

    // 距离函数

    /**
        function Dis = DistanceBetweenPoints(Point,Origin)
        %DistanceBetweenPoints      计算两个探测点迹之间的欧氏距离
        % 输入参数：
        %   Point       第一个探测点
        %   Origin      第二个探测点(认为是计算原点)
        % 输出参数：
        %   Dis         两个探测点迹之间的欧氏距离
        % 获取雷达站球坐标系下的坐标
        CoordPt1 = [Point.r, Point.RadarAz, Point.RadarEl]';
        Ogn = [Origin.r, Origin.RadarAz, Origin.RadarEl]';

        % 将其转换至雷达站直角坐标系内
        Coord1 = zeros(3,1);
        Coord1(1) = CoordPt1(1)*cos(CoordPt1(3))*cos(CoordPt1(2));
        Coord1(2) = CoordPt1(1)*sin(CoordPt1(3));
        Coord1(3) = CoordPt1(1)*cos(CoordPt1(3))*sin(CoordPt1(2));

        CoordOgn = zeros(3,1);
        CoordOgn(1) = Ogn(1)*cos(Ogn(3))*cos(Ogn(2));
        CoordOgn(2) = Ogn(1)*sin(Ogn(3));
        CoordOgn(3) = Ogn(1)*cos(Ogn(3))*sin(Ogn(2));

        % 计算两点的欧氏距离
        Dis = norm(Coord1-CoordOgn);

        end
    */
    double DistanceBetweenPoints(OriginalPoint * Point, OriginalPoint *Origin);

    /**
         function Distance = RouteDistance(Point,Route,Param)
        %RouteDistance 计算探测点迹至特定航迹的统计距离
        % 输入参数：
        %   Point     观测点迹
        %   Route     待评价航迹
        %   Param     初始化参数
        % 输出参数：
        %   Distance  探测点迹至特定航迹的统计距离
    */
    double RouteDistance(OriginalPoint * Point, RouteFusion *Route);


private:

    void PostProcessSRB();
    void PostProcessCRB(ScheduleEvent * event);
    void PostProcessTRB(ScheduleEvent * event);
    void PostProcessLRB(ScheduleEvent * event);
    void PostProcessRRB(ScheduleEvent * event,
                        const arma::mat &TargetPos,
                        const arma::mat &TargetVel,
                        const arma::vec& TargetRCS);
    void PostProcessVRB(ScheduleEvent * event,
                        const arma::mat &TargetPos,
                        const arma::mat &TargetVel,
                        const arma::vec& TargetRCS);
    void PostProcessIRB();

private:

    RouteFusion* TemporaryRouteCreate(OriginalPoint * point);

    /**
     * @brief ConfirmRouteCreate
     * 深度构造全新Route，然后从route做深拷贝数据提取复制
     * @param route
     * @return
     */
    RouteFusion* ConfirmRouteCreate(RouteFusion *route);


private:

    /**
     * @brief 主要用于更新ScheduleEventSingleton中的ScheduleEvent
     *
     * @param simTime
     */
    void schedule(double simTime);

public:

    /**
     * @brief mparparam_
     * 雷达静态配置参数
     */
    MPARParam* mparparam_ = nullptr;

private:

    class GlobalValues {

    private:
        /**
         * @brief simTime_
         * 仿真时间，单位秒
         */
        double gSimTime_ = 0.0;
        double gSimTimeDelta_ = 0.1;

        // % 当前仿真总推进次数，它是执行各分系统解算的重要依据
        int gCurSimFrame_ = 0;

        // % 临时航迹的唯一标识号(全局唯一)
        int gTempRouteID_ = 1;

        // % 确认航迹的唯一标识号(全局唯一)
        int gConfirmRouteID_ = 1;

        // % 点迹的唯一标识号(在每个调度帧周期后将进行重置)
        UUID gUUID_ = 0;

    public:

        /**
         * @brief initSimTime
         * @param simTime, T0 time, AdvancePeriod by default.
         * @param dSimTime, dT time, AdvancePeriod by default.
         */
        void initSimTime(double simTime, double dSimTime);

        double gSimTime() const;
        int gCurSimFrame() const;
        int gTempRouteID() const;
        int gConfirmRouteID() const;
        UUID gUUID() const;

        void incSimTime();
        void incTempRouteID();
        void incConfirmRouteID();
        void incCurSimFrame();
        void incUUID();

    };


    GlobalValues gValues_;


    // 主回波信号数据包
    EchoParams* MajorEchoParams_ = nullptr;

    // 干扰回波信号数据包
    JamParams* JamParams_ = nullptr;

    // RRP回波信号数据包
    EchoParams* RRPEchoParams_ = nullptr;


public:

    double getSimTime();


};


}



#endif // MPARRUNTIME_H
