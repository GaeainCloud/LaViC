#ifndef MPARPARAM_H
#define MPARPARAM_H

#include <QObject>
#include "SimEnvironment.h"
#include "mpar_export_globals.h"
#include <armadillo>
#include <QVector>

namespace mpar {

class BeamArrangeData;
class SubBeamPattern;
class BeamShift;
class FitCoeff;
class RadarAntennaData;
class TxSigPattern;

class MPAR_EXPORT MPARParam : public QObject
{
    Q_OBJECT
public:
    explicit MPARParam(QObject *parent);

    SimEnvironment SimEnv;

    /**
     *
        %--------------------------------
        % 1.2 MPAR战技参数初始化设置
        %--------------------------------
        % 与雷达事件调度密切相关的参数
        MPARParam.ScanPeriod = 4.0; % 预设的MPAR扫描帧周期(s)，需要注意的是，这个值是预期值，在仿真进程中并非固定
        MPARParam.SchedulePeriod = AdvancePeriod; % 事件调度间隔(s)
        MPARParam.MaxTargetCapacity = 200; % 最大目标容量，防止后续数据处理饱和
        MPARParam.DwellTime = 2.0e-3; % 假定单个雷达事件(即波束照射)具有相同的驻留时间(s)

        % 阵列天线相关参数
        MPARParam.FrontInclineAngle = 16.0*d2r; % 雷达天线阵面倾斜角
        MPARParam.AzCoverCenter = 0.0*d2r; % 雷达责任空域的方位角中心点(这里考虑是阵面法向与雷达站部署地正北方向之间的夹角)
        MPARParam.AzCoverRange = 60.0*d2r; % 责任空域的方位角覆盖范围，考虑正负，即全部的方位覆盖范围为2*AzCoverRange
        MPARParam.MaxElCoverAngle = 60.0*d2r; % 责任空域的最大俯仰角
        MPARParam.MinElCoverAngle = 0.0; % 责任空域的最小俯仰角(实际装备可能取负值)

        % 与波位编排相关的参数
        MPARParam.ArrangeMode = 'TRIANGLE'; % 波束编排方式，RECTANGLE或者TRIANGLE，分别代表矩形、三角形波位排列规律
        MPARParam.BeamShape = 'CIRCLE'; % 波束形状，CIRCLE或者ELLIPSE，分别代表圆形、椭圆形
        MPARParam.BeamWidthAz = 2.0*d2r; % 方位波束宽度(与俯仰波束宽度不一定相同)
        MPARParam.BeamWidthEl = 2.0*d2r; % 俯仰波束宽度
        MPARParam.WorkMode = 1; % 雷达工作模式，1-扫描加跟踪(TAS),2-边扫描边跟踪(TWS),3-多目标跟踪(MTT),4-单目标跟踪(STT)

        % 与目标探测相关的参数
        % [注意]：下列参数用于功能级近似，计算对特定RCS目标的探测距离值
        MPARParam.MaxDetectRange = 220.0e3; % 最大探测距离(m)，该取值无任何实际意义，仅作为仿真示意
        MPARParam.ReferenceRCS = 1.0; % 参考目标的RCS值
        MPARParam.nfa = 6; % 对应的虚警概率为1.0e-6

        % 雷达测量相关参数(用于构建量测误差矩阵)
        MPARParam.RangeError = 10.0; % 测距误差，m
        MPARParam.AngleError = 0.02*d2r; % 测角误差，rad
     *
     */

    double ScanPeriod = 4.0; // 预设的MPAR扫描帧周期(s)，需要注意的是，这个值是预期值，在仿真进程中并非固定
    double SchedulePeriod = 200.0e-3; // 事件调度间隔(s)
    int MaxTargetCapacity = 200; // 最大目标容量，防止后续数据处理饱和
    double DwellTime = 2.0e-3; // 假定单个雷达事件(即波束照射)具有相同的驻留时间(s)

    double FrontInclineAngle = 16.0 * SimEnv.d2r; // 雷达天线阵面倾斜角

    double AzCoverCenter = 0.0 * SimEnv.d2r; // 雷达责任空域的方位角中心点(这里考虑是阵面法向与雷达站部署地正北方向之间的夹角)
    double AzCoverRange = 60.0 * SimEnv.d2r; // 责任空域的方位角覆盖范围，考虑正负，即全部的方位覆盖范围为2*AzCoverRange

    double MaxElCoverAngle = 60.0 * SimEnv.d2r; // 责任空域的最大俯仰角
    double MinElCoverAngle = 0.0; // 责任空域的最小俯仰角(实际装备可能取负值)

    QString ArrangeMode = "TRIANGLE"; // 波束编排方式，RECTANGLE或者TRIANGLE，分别代表矩形、三角形波位排列规律
    QString BeamShape = "CIRCLE"; //

    double BeamWidthAz = 2.0 * SimEnv.d2r; // 方位波束宽度(与俯仰波束宽度不一定相同)
    double BeamWidthEl = 2.0 * SimEnv.d2r; // 俯仰波束宽度
    int WorkMode = 1; // 雷达工作模式，1-扫描加跟踪(TAS),2-边扫描边跟踪(TWS),3-多目标跟踪(MTT),4-单目标跟踪(STT)

    double MaxDetectRange = 220.0e3; // 最大探测距离(m)，该取值无任何实际意义，仅作为仿真示意
    double ReferenceRCS = 1.0; // 参考目标的RCS值
    int nfa = 6; // 对应的虚警概率为1.0e-6

    double RangeError = 10.0; // 测距误差，m
    double AngleError = 0.02 * SimEnv.d2r; // 测角误差，rad


    /**
     *
     *
     *
     %----------------------------------------
        % 1.3 相控阵列天线参数设置(模拟和差接收)
        %----------------------------------------
        % [注意]:这里直接采用阵元级合成方法，完成平面天线阵列天线方向图特性建模
        DARAntenna.M = 15; % 平面天线阵列沿着z方向(即纵向)的阵元数目，注意这里的阵列天线坐标系定义！
        DARAntenna.N = 15; % 平面天线阵列沿着y方向(即横向)的阵元数目
        DARAntenna.d1 = 0.5; % 平面天线阵列沿着z方向(即纵向)的阵元间距，单位为lambda
        DARAntenna.d2 = 0.5; % 平面天线阵列沿着y方向(即横向)的阵元间距，单位为lambda
        DARAntenna.Nbits = -1; % 用于量化电平的位数，负数代表理想量化，正整数则表示以2^Nbits位数进行电平量化
        DARAntenna.win = -1; % 用于接收加窗处理的窗函数类型，-1表示不加窗
        DARAntenna.DeltaAngle = 0.1*d2r; % 角度间隔取值，rad
    */

private:

    class DARAntenna {
    private:

        MPARParam* parent_ = nullptr;

    public:

        explicit DARAntenna(MPARParam* parent) : parent_(parent) {}

        int M = 15; // 平面天线阵列沿着z方向(即纵向)的阵元数目，注意这里的阵列天线坐标系定义！
        int N = 15; // 平面天线阵列沿着y方向(即横向)的阵元数目
        double d1 = 0.5; // 平面天线阵列沿着z方向(即纵向)的阵元间距，单位为lambda
        double d2 = 0.5; // 平面天线阵列沿着y方向(即横向)的阵元间距，单位为lambda
        int Nbits = -1; // 用于量化电平的位数，负数代表理想量化，正整数则表示以2^Nbits位数进行电平量化
        int win = -1; // 用于接收加窗处理的窗函数类型，-1表示不加窗
        double DeltaAngle = 0.1 * parent_->SimEnv.d2r; // 角度间隔取值，rad


    };

    /**
     *
        MPARParam.DARAntenna = DARAntenna; % 完成平面阵列天线构建
        MPARParam.IsDARModel = IsDARModel; % 【关键参数】决定了后续处理需要采用何种相控阵天线模型
     *
    */
public:

    DARAntenna dARAntenna = DARAntenna(this); // 完成平面阵列天线构建
    int IsDARModel = 1; // 【关键参数】决定了后续处理需要采用何种相控阵天线模型


    /**
     * % [注意]：下列参数取值无任何实际意义，仅作为仿真示意，可依据实际使用进行调整
     *
     *  % 天线在指向阵面法向时最大增益值(归一化增益值),单位为dB
        AntParam.MaxGain = -0.5; % 这里的增益值不同于天线波束最大增益值
        % 天线在指向阵面法向时第一副瓣增益值,单位为dB
        AntParam.FirstSideLobeGain = -20.0;
        % 天线在指向阵面法向时第一零点处增益值,单位为dB
        AntParam.FirstZeroPointGain = -43.0;
        % 天线在指向阵面法向时第二零点处增益值,单位为dB
        AntParam.SecondZeroPointGain = -60.0;
        % 第一旁瓣之后的增益值用固定常数来进行简化处理，单位为dB
        AntParam.ConstGain = -60.0;
        % 波束指向阵面法向时单波束方向图的半功率点宽度的一半，单位为°
        AntParam.HalfBeamWidthPos = MPARParam.BeamWidthAz/d2r/2.0;
        % 单波束方向图在指向阵面法向时第一次遇到增益最低点的位置，单位为°
        AntParam.FirstZeroPos = 2.6;
        % 单波束方向图的第一旁瓣的峰值所在角度，单位为°
        AntParam.FirstSideLobePos = 3.4;
        % 单波束方向图在指向阵面法向时第二次遇到增益最低点的位置，单位为°
        AntParam.SecondZeroPos = 4.8;
    */


private:

    class AntParam {
    private:

        MPARParam* parent_ = nullptr;

    public:

        explicit AntParam(MPARParam* parent) : parent_(parent) {}

        double MaxGain = -0.5; // 这里的增益值不同于天线波束最大增益值
        double FirstSideLobeGain = -20.0; // 天线在指向阵面法向时第一副瓣增益值,单位为dB
        double FirstZeroPointGain = -43.0; // 天线在指向阵面法向时第一零点处增益值,单位为dB
        double SecondZeroPointGain = -60.0; // 天线在指向阵面法向时第二零点处增益值,单位为dB
        double ConstGain = -60.0; // 第一旁瓣之后的增益值用固定常数来进行简化处理，单位为dB
        double HalfBeamWidthPos = parent_->BeamWidthAz / parent_->SimEnv.d2r / 2.0; // 波束指向阵面法向时单波束方向图的半功率点宽度的一半，单位为°
        double FirstZeroPos = 2.6; // 单波束方向图在指向阵面法向时第一次遇到增益最低点的位置，单位为°
        double FirstSideLobePos = 3.4; // 单波束方向图的第一旁瓣的峰值所在角度，单位为°
        double SecondZeroPos = 4.8; // 单波束方向图在指向阵面法向时第二次遇到增益最低点的位置，单位为°


    };

    /**
     *
        MPARParam.AntParam = AntParam; % 完成天线参数设置
     *
    */
public:

    AntParam antParam = AntParam(this); // 完成天线参数设置

    // MPARParam.MaxGain = MaxGain;
    double MaxGain = 38.0; // 天线最大增益值(单位为dB)


    /**
     *
        %--------------------------------
        % 1.4 信号处理相关参数设置
        %--------------------------------
        MPARParam.TransPower = 560.0e3; % 峰值发射功率，W
        MPARParam.Carrier = 6.0e9; % 工作频率(X波段)，Hz
        MPARParam.TransLoss = 1.8; % 发射机综合损耗值(dB)
        MPARParam.RecLoss = 1.2; % 接收机综合损耗值(dB)
        MPARParam.PropLoss = 1.0; % 大气传输综合损耗值(dB)，后续需采用更为准确的损耗计算模型
        MPARParam.NoiseFactor = 3.05; % 接收机热噪声系数(dB)


    */

private:

    class SignalParam {

    public:

        double TransPower = 560.0e3; // 峰值发射功率，W
        double Carrier = 6.0e9; // 工作频率(X波段)，Hz
        double TransLoss = 1.8; // 发射机综合损耗值(dB)
        double RecLoss = 1.2; // 接收机综合损耗值(dB)
        double PropLoss = 1.0; // 大气传输综合损耗值(dB)，后续需采用更为准确的损耗计算模型
        double NoiseFactor = 3.05; // 接收机热噪声系数(dB)


    };

    /**
 *
    MPARParam.SignalParam = SignalParam; % 完成信号处理参数设置
 *
*/
public:

    SignalParam signalParam = SignalParam(); // 完成信号处理参数设置



    /**
         *
         *  %--------------------------------
            % 1.5 干扰相关参数设置
            %--------------------------------
            % [注意]:更为具体的干扰参数留待后续干扰对抗试验场景中补充添加
            JamParam.TargetID = SelectTarID; % 干扰机部署平台唯一编号(以获取相应的位置、速度等运动状态)
            JamParam.TransPower = 200.0; % 干扰机峰值发射功率，W
            JamParam.TransGain = 10.0; % 干扰机天线发射增益值，dB
            JamParam.TransLoss = 0.8; % 干扰机发射综合损耗，dB
            JamParam.PropLoss = 1.2; % 干扰信号传输损耗值，dB，后续需采用更为准确的损耗计算模型
            JamParam.JammerRF = MPARParam.Carrier; % 干扰机工作中心频率，假设对准雷达工作频率，Hz
            JamParam.OnTime = 5.0; % 干扰机开机时间，s
            JamParam.OffTime = JamParam.OnTime + 50.0; % 干扰机关机时间，s

            % 针对典型干扰样式，有着不同的干扰参数设置，采用统一结构体来描述
            % 初步考虑六种干扰样式，分别为1-宽带噪声压制，2-数字多延时灵巧噪声干扰，3-间歇采样转发干扰(切片干扰)
            % 4-距离波门拖引干扰，5-移频转发干扰(多假目标)，6-拖曳式诱饵干扰，后续逐步添加实现
            JamParam.JamType = 1;
            JamParam.FMBandwidth = 200.0e6; % 干扰信号调制带宽，Hz，主要针对宽带噪声调频信号而言

        */


private:
    class JammerParam {
    private:

        MPARParam* parent_ = nullptr;

    public:



        explicit JammerParam(MPARParam* parent) : parent_(parent) {}

        int TargetID = parent_->SimEnv.SelectTarID; // 干扰机部署平台唯一编号(以获取相应的位置、速度等运动状态)
        double TransPower = 200.0; // 干扰机峰值发射功率，W
        double TransGain = 10.0; // 干扰机天线发射增益值，dB
        double TransLoss = 0.8; // 干扰机发射综合损耗，dB
        double PropLoss = 1.2; // 干扰信号传输损耗值，dB，后续需采用更为准确的损耗计算模型
        double JammerRF = parent_->signalParam.Carrier; // 干扰机工作中心频率，假设对准雷达工作频率，Hz
        double OnTime = 5.0; // 干扰机开机时间，s
        double OffTime = OnTime + 50.0; // 干扰机关机时间，s
        int JamType = 1; // 针对典型干扰样式，有着不同的干扰参数设置，采用统一结构体来描述
        double FMBandwidth = 200.0e6; // 干扰信号调制带宽，Hz，主要针对宽带噪声调频信号而言


    };

    /**
     *
        MPARParam.JammerParam = JammerParam; % 完成干扰参数设置
     *
    */
public:

    JammerParam jammerParam = JammerParam(this); // 完成干扰参数设置

private:

    mpar::BeamArrangeData* BeamArrangeData_ = nullptr;

public:

    void initialize();

    mpar::BeamArrangeData* getBeamArrangeData();

public:

    /**
     * @brief BeamArrangeNum_
     * % 完成波位编排的数目，它是进行后续事件调度的基础
     */
    int BeamArrangeNum_ = 0;

    /**
     * % 采用统计模型来模拟目标RCS变化
        RCS0 = 1.0; % 空中平台平均RCS值，m^2
        RCSType = 2; % 0-随机抖动，1-SwellingI/SwellingII模型，2-SwellingIII/SwellingIV模型
        % TargetRCS = zeros(1,TargetNum); % 后续根据时间变化动态生成各目标的RCS值

     * 
     */
    double RCS0 = 1.0; // 空中平台平均RCS值，m^2
    int RCSType = 2; // 0-随机抖动，1-SwellingI/SwellingII模型，2-SwellingIII/SwellingIV模型

    /**
     *  %-----------------------------------------
        % 【新增】与空中平台距离像相关的参数设置
        %-----------------------------------------
        RRPParam.BW = 1.0e9; % 陆基雷达采用的信号带宽，Hz
        RRPParam.WLen = 15.0; % 空中平台的长度，m
        RRPParam.ScatRange = [-10.0,-8.0,-7.5,-5.0,-3.0,-1.5,0.0,2.0,3.0,5.0];
        RRPParam.ScatRCS = [0.5,0.6,0.8,1.0,0.5,0.8,1.2,1.0,0.8,0.5]; % 注意这里是相对幅度值
        RRPParam.Nscat = length(RRPParam.ScatRange); % 距离像散射点个数
        RRPParam.ScatTh = 0.6; % 散射中心幅度阈值
        RRPParam.RLenTh = 0.45; % 径向长度幅度阈值
        MPARParam.RRPParam = RRPParam;
     * 
     */
private:
    class RRPParam {
    public:
        double BW = 1.0e9; // 陆基雷达采用的信号带宽，Hz
        double WLen = 15.0; // 空中平台的长度，m
        arma::vec ScatRange = {-10.0,-8.0,-7.5,-5.0,-3.0,-1.5,0.0,2.0,3.0,5.0};
        arma::vec ScatRCS = {0.5,0.6,0.8,1.0,0.5,0.8,1.2,1.0,0.8,0.5}; // 注意这里是相对幅度值
        int Nscat = ScatRange.size(); // 距离像散射点个数
        double ScatTh = 0.6; // 散射中心幅度阈值
        double RLenTh = 0.45; // 径向长度幅度阈值
    };

public:
    RRPParam RRPParam_;

    /**
     *  %***************************************
        % 4. 执行航迹管理(数据处理)相关初始化
        %***************************************
     *  
     */
    /*% 构建目标跟踪滤波器
        F = [0 1 0 0 0 0;0 0 0 0 0 0;0 0 0 1 0 0;0 0 0 0 0 0;0 0 0 0 0 1;0 0 0 0 0 0];
        q = 0.05; % 建模噪声误差值
        L = [0 0 0;1 0 0;0 0 0;0 1 0;0 0 0;0 0 1];
        rr = 20.0; % 量测误差值(代表雷达测量/定位误差)，m

        % 将微分方程表示的状态方程进行离散化，得到状态方程
        % 考虑了事件调度周期(即推进步长)
        [PHI,Q] = FN_LTIDisc(F,L,diag([q q q]),AdvancePeriod);
     */
private:
    struct TTFParam
    {

    private:
        arma::mat F = {{0, 1, 0, 0, 0, 0},
                   {0, 0, 0, 0, 0, 0},
                   {0, 0, 0, 1, 0, 0},
                   {0, 0, 0, 0, 0, 0},
                   {0, 0, 0, 0, 0, 1},
                   {0, 0, 0, 0, 0, 0}};
        double q = 0.05; // 建模噪声误差值
        arma::mat L = {{0, 0, 0},
                    {1, 0, 0},
                    {0, 0, 0},
                    {0, 1, 0},
                    {0, 0, 0},
                    {0, 0, 1}};



        // % 状态矩阵协方差矩阵
        arma::mat Q0 = arma::diagmat(arma::vec{q, q, q});

    public:

        arma::mat PHI; // % 状态矩阵
        arma::mat Q;   // % 计算结果
        double rr = 20.0; // 量测误差值(代表雷达测量/定位误差)，m

        /**
            %LTI_DISC  Discretize LTI ODE with Gaussian Noise
            %
            % Syntax:
            %   [A,Q] = lti_disc(F,L,Qc,dt)
            %
            % In:
            %   F  - NxN Feedback matrix
            %   L  - NxL Noise effect matrix        (optional, default identity)
            %   Qc - LxL Diagonal Spectral Density  (optional, default zeros)
            %   dt - Time Step                      (optional, default 1)
            %
            % Out:
            %   A - Transition matrix
            %   Q - Discrete Process Covariance
            %
            % Description:
            %   Discretize LTI ODE with Gaussian Noise. The original
            %   ODE model is in form
            %
            %     dx/dt = F x + L w,  w ~ N(0,Qc)
            %
            %   Result of discretization is the model
            %
            %     x[k] = A x[k-1] + q, q ~ N(0,Q)
            %
            %   Which can be used for integrating the model
            %   exactly over time steps, which are multiples
            %   of dt.

            % History:
            %   11.01.2003  Covariance propagation by matrix fractions
            %   20.11.2002  The first official version.
            %
            % Copyright (C) 2002, 2003
            %
            % $Id: lti_disc.m 111 2007-09-04 12:09:23Z ssarkka $
            %
            % This software is distributed under the GNU General Public 
            % Licence (version 2 or later); please refer to the file 
            % Licence.txt, included with the software, for details.

            function [A,Q] = FN_LTIDisc(F,L,Q,dt)
         * 
         */
        void FN_LTIDisc(double dt);




    };
public:
    TTFParam TTFParam_;

    /**
     * 
        % 对航迹管理参数(Route Manage)进行完整地赋值
        RMParam.PHI = PHI; % 状态矩阵
        RMParam.Q = Q; % 状态矩阵协方差矩阵
        RMParam.H = [1 0 0 0 0 0;0 0 1 0 0 0;0 0 0 0 1 0]; % 观测矩阵(进行了简化，直接取位置分量为观测值)
        RMParam.RR = diag([rr^2,rr^2,rr^2]); % 观测协方差矩阵
        RMParam.TargetCapacity = MPARParam.MaxTargetCapacity; % 目标最大容量
        RMParam.Temp2ConfirmWindow = 8;  % 临时转确认窗口6/8
        RMParam.Temp2ConfirmThreshold = 6; % 临时转确认准则>=6/8
        RMParam.Confirm2ReserveWindow = 8;  % 确认转保留窗口3/8
        RMParam.Confirm2ReserveThreshold = 3; % 确认转保留准则<=3/8
        RMParam.TempDeleteWindow = 5;  % 临时航迹删除3/5
        RMParam.TempDeleteThreshold = 3; % 临时航迹删除<3/5
        RMParam.Vmin = 100; % 目标最小速度(m/s)，作为航迹起始的一个判决依据
        RMParam.Vmax = 600; % 目标最大速度(m/s)
        RMParam.BiasThreshold = 0.1; % 用于航迹起始判决的容差范围取值
        RMParam.G0 = 200.0; % 用于执行点迹-航迹关联判决的相对距离门限值(m)
        RMParam.G1 = 500.0; % 用于执行点迹-航迹关联判决的相对距离门限值(m)
        RMParam.Gmin = 0.6; % 临时航迹转至确认航迹的航迹质量门限值
        RMParam.ConfirmNum = 3; % 临时航迹转至确认航迹的航迹点数门限值，还可以考虑用关联状态进行判决
        RMParam.Period = MPARParam.SchedulePeriod; % 与事件调度周期保持一致
        RMParam.MaxEventGenBRNum = 5; % 单个雷达执行事件运行产生的最大波束请求数目
        RMParam.MaxEventLastFrame = 10; % 单个雷达事件最大允许存在帧数
        RMParam.FrontInclineAngle = MPARParam.FrontInclineAngle; % 雷达天线阵面倾斜角
        RMParam.AzCoverCenter = MPARParam.AzCoverCenter; % 责任空域的方位角中心点(这里考虑是阵面法向与雷达站所在地正北方向之间的夹角)

     */
private:
    struct RMParam {
        arma::mat PHI; // 状态矩阵
        arma::mat Q; // 状态矩阵协方差矩阵
        arma::mat H = {{1, 0, 0, 0, 0, 0},
                       {0, 0, 1, 0, 0, 0},
                       {0, 0, 0, 0, 1, 0}}; // 观测矩阵(进行了简化，直接取位置分量为观测值)
        arma::mat RR = arma::diagmat(arma::vec{20.0*20.0, 20.0*20.0, 20.0*20.0}); // 观测协方差矩阵
        int TargetCapacity = 200; // 目标最大容量
        int Temp2ConfirmWindow = 8;  // 临时转确认窗口6/8
        int Temp2ConfirmThreshold = 6; // 临时转确认准则>=6/8
        int Confirm2ReserveWindow = 8;  // 确认转保留窗口3/8
        int Confirm2ReserveThreshold = 3; // 确认转保留准则<=3/8
        int TempDeleteWindow = 5;  // 临时航迹删除3/5
        int TempDeleteThreshold = 3; // 临时航迹删除<3/5
        double Vmin = 100; // 目标最小速度(m/s)，作为航迹起始的一个判决依据
        double Vmax = 600; // 目标最大速度(m/s)
        double BiasThreshold = 0.1; // 用于航迹起始判决的容差范围取值
        double G0 = 200.0; // 用于执行点迹-航迹关联判决的相对距离门限值(m)
        double G1 = 500.0; // 用于执行点迹-航迹关联判决的相对距离门限值(m)
        double Gmin = 0.6; // 临时航迹转至确认航迹的航迹质量门限值
        int ConfirmNum = 3; // 临时航迹转至确认航迹的航迹点数门限值，还可以考虑用关联状态进行判决
        double Period = 100.0e-3; // 与事件调度周期保持一致
        int MaxEventGenBRNum = 5; // 单个雷达执行事件运行产生的最大波束请求数目
        int MaxEventLastFrame = 10; // 单个雷达事件最大允许存在帧数
        double FrontInclineAngle = 0.0; // 雷达天线阵面倾斜角
        double AzCoverCenter = 0.0; // 责任空域的方位角中心点(这里考虑是阵面法向与雷达站所在地正北方向之间的夹角)

        void initialize(MPARParam* parent);

    };

public:

    RMParam RMParam_;


private:

    RadarAntennaData* RadarAntennaData_ = nullptr;   

public:
    
    void RadarAntennaInitialize();

    RadarAntennaData* getRadarAntennaData();
    
public:

    TxSigPattern* TxSigPattern_ = nullptr;

    /**
     * 
     * %WaveformSelection     根据当前目标距离设置恰当的探测信号样式
        %输入参数：
        %   Type        波束请求类型
                        DFT : % 默认类型；根据当前目标距离，设置恰当的探测信号样式
                        VRB : % 速度跟踪；速度跟踪事件需要选用高重频波形，对信号样式进行修改
        %   Range       当前目标距离
        %   Ts          时间资源(固定为2ms)
        %输出参数：
        %   TxSig       发射信号样式，结构体
     * 
     * 
    */
    void WaveformSelection(const QString& type = "DFT");

public:

    /**
     * @brief getMaxEventNum
     * compute the maximum event number
     * @return
     */
    int getMaxEventNum();



};  // end of class MPARParam



class MPAR_EXPORT SubBeamPatterna : public QObject {

    Q_OBJECT
public:

    explicit SubBeamPatterna(QObject* parent) : QObject(parent) {}

public:

    /**
     * % 天线在指向阵面法向时最大增益值,单位非dB
        SubBeamPattern.MaxGain = 10^(InitParam.MaxGain/20.0);

        % 天线在指向阵面法向时第一副瓣增益值,单位非dB
        SubBeamPattern.FirstSideLobeGain = 10^(InitParam.FirstSideLobeGain/20.0);

        % 天线在指向阵面法向时第一零点处增益值,单位非dB
        SubBeamPattern.FirstZeroPointGain = 10^(InitParam.FirstZeroPointGain/20.0);

        % 天线在指向阵面法向时第二零点处增益值,单位非dB
        SubBeamPattern.SecondZeroPointGain = 10^(InitParam.SecondZeroPointGain/20.0);

        % 第一旁瓣之后的增益值用固定常数来进行简化处理，单位非dB
        SubBeamPattern.ConstGain = 10^(InitParam.ConstGain/20.0);

        % 波束指向阵面法向时单波束方向图的半功率点宽度的一半，单位为rad
        SubBeamPattern.HalfBeamWidthPos = InitParam.HalfBeamWidthPos*d2r;

        % 单波束方向图在指向阵面法向时第一次遇到增益最低点的位置，单位为rad
        SubBeamPattern.FirstZeroPos = InitParam.FirstZeroPos*d2r;

        % 单波束方向图的第一旁瓣的峰值所在角度
        SubBeamPattern.FirstSideLobePos = InitParam.FirstSideLobePos*d2r;

        % 单波束方向图在指向阵面法向时第二次遇到增益最低点的位置，单位为rad
        SubBeamPattern.SecondZeroPos = InitParam.SecondZeroPos*d2r;
    */

    double MaxGain;
    double FirstSideLobeGain;
    double FirstZeroPointGain;
    double SecondZeroPointGain;
    double ConstGain;
    double HalfBeamWidthPos;
    double FirstZeroPos;
    double FirstSideLobePos;
    double SecondZeroPos;
        
};


class MPAR_EXPORT BeamShift : public QObject {

    Q_OBJECT
public:

    explicit BeamShift(QObject* parent) : QObject(parent) {}

public:

    double SUMSHIFTCOEFF = 0.3;
    double DIFSHIFTCOEFF = 0.8;
    double SHIFTERSUM = 0.0;
    double SHIFTERCHA = 0.0;

};

class MPAR_EXPORT FitCoeff : public QObject {

    Q_OBJECT
public:

    explicit FitCoeff(QObject* parent) : QObject(parent) {}

public:
    double A0 = 0.0;
    double A1 = 0.0;
    double A2 = 0.0;
    double A3 = 0.0;

};

class MPAR_EXPORT RadarAntennaData : public QObject {

    Q_OBJECT
public:

    explicit RadarAntennaData(QObject* parent) 
        : QObject(parent)
        , SubBeamPattern_(new SubBeamPatterna(this))
        , BeamShift_(new BeamShift(this))
        , FitCoeff_(new FitCoeff(this))
        {

        }

public:

    SubBeamPatterna* SubBeamPattern_ = nullptr;
    BeamShift* BeamShift_ = nullptr;
    FitCoeff* FitCoeff_ = nullptr;



};


class MPAR_EXPORT TxSigPattern : public QObject {

    Q_OBJECT
public:

    explicit TxSigPattern(QObject* parent): QObject(parent) {}

    void  select(const QString& type = "DFT");

public:

/**
 * % 根据当前目标距离，设置恰当的探测信号样式
    TxSig.PRT = 1.5e-3; % 脉冲重复周期，s
    TxSig.PW = 50.0e-6; % 脉冲宽度，s
    TxSig.BW = 1.0e6; % 发射调制带宽，Hz
    TxSig.Np = 1; % 相参子脉冲数目
    TxSig.InitPhase = 0.0; % 发射脉冲初始相位，rad
 * 
*/

    double PRT = 1.5e-3; // 脉冲重复周期，s
    double PW = 50.0e-6; // 脉冲宽度，s
    double BW = 1.0e6; // 发射调制带宽，Hz
    int Np = 1; // 相参子脉冲数目
    double InitPhase = 0.0; // 发射脉冲初始相位，rad

};


}







#endif // MPARPARAM_H
