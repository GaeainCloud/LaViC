#include "MPARParam.h"
#include "BeamArrangeData.h"
#include "RuntimeObjects/BeamEventSingleton.h"

namespace mpar {

MPARParam::MPARParam(QObject *parent)
    : QObject{parent}
    , BeamArrangeData_(new BeamArrangeData(this))
    , RadarAntennaData_(new RadarAntennaData(this))
    , TxSigPattern_(new TxSigPattern(this))
{


}

void MPARParam::initialize()
{
    /**
        %***************************
        % 3.执行波位编排操作流程
        %***************************
        BeamArrangeLst = BeamArrange(MPARParam); % 波位编排是在正弦空间坐标系内完成的，然后映射至雷达站坐标系内(实际执行)
        BeamArrangeNum = length(BeamArrangeLst); % 完成波位编排的数目，它是进行后续事件调度的基础
        MPARParam.BeamArrangeNum = BeamArrangeNum;
     *
     */
    this->BeamArrangeData_->BeamArrange(this);
    this->BeamArrangeNum_ = this->BeamArrangeData_->getBeamArrangeNum();

    // 初始化波束请求和搜索列表
    mpar::BeamEventSingleton::instance().initBeamRequests(this, 0, this);

    // 构建目标跟踪滤波器
    this->TTFParam_.FN_LTIDisc(this->SimEnv.AdvancePeriod);

    // 初始化航迹管理参数(Route Manage)进行完整地赋值
    this->RMParam_.initialize(this);
}

BeamArrangeData *MPARParam::getBeamArrangeData()
{
    return BeamArrangeData_;
}

void MPARParam::RadarAntennaInitialize()
{
    /**
     * 
        % 天线在指向阵面法向时最大增益值,单位非dB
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

        % 求和波束增益时偏转角度系数
        BeamShift.SUMSHIFTCOEFF = 0.3;

        % 求差波束增益时偏转角度系数
        BeamShift.DIFSHIFTCOEFF = 0.8;

        % 和、差波束偏转角度因子
        BeamShift.SHIFTERSUM = BeamShift.SUMSHIFTCOEFF*SubBeamPattern.HalfBeamWidthPos;
        BeamShift.SHIFTERCHA = BeamShift.DIFSHIFTCOEFF*SubBeamPattern.HalfBeamWidthPos;

        % 最后求解单波束方向图拟合的系数
        FitCoeff.A0 = sqrt(2)/2;
        FitCoeff.A1 = SubBeamPattern.FirstZeroPointGain/(sqrt(2)/2)/SubBeamPattern.MaxGain;
        FitCoeff.A2 = SubBeamPattern.FirstZeroPointGain/SubBeamPattern.FirstSideLobeGain;
        FitCoeff.A3 = SubBeamPattern.SecondZeroPointGain/SubBeamPattern.FirstSideLobeGain;
    */

    this->RadarAntennaData_->SubBeamPattern_->MaxGain = std::pow(10, this->antParam.MaxGain / 20.0);
    this->RadarAntennaData_->SubBeamPattern_->FirstSideLobeGain = std::pow(10, this->antParam.FirstSideLobeGain / 20.0);
    this->RadarAntennaData_->SubBeamPattern_->FirstZeroPointGain = std::pow(10, this->antParam.FirstZeroPointGain / 20.0);
    this->RadarAntennaData_->SubBeamPattern_->SecondZeroPointGain = std::pow(10, this->antParam.SecondZeroPointGain / 20.0);
    this->RadarAntennaData_->SubBeamPattern_->ConstGain = std::pow(10, this->antParam.ConstGain / 20.0);
    this->RadarAntennaData_->SubBeamPattern_->HalfBeamWidthPos = this->antParam.HalfBeamWidthPos * this->SimEnv.d2r;
    this->RadarAntennaData_->SubBeamPattern_->FirstZeroPos = this->antParam.FirstZeroPos * this->SimEnv.d2r;
    this->RadarAntennaData_->SubBeamPattern_->FirstSideLobePos = this->antParam.FirstSideLobePos * this->SimEnv.d2r;
    this->RadarAntennaData_->SubBeamPattern_->SecondZeroPos = this->antParam.SecondZeroPos * this->SimEnv.d2r;

    this->RadarAntennaData_->BeamShift_->SUMSHIFTCOEFF = 0.3;
    this->RadarAntennaData_->BeamShift_->DIFSHIFTCOEFF = 0.8;
    this->RadarAntennaData_->BeamShift_->SHIFTERSUM = this->RadarAntennaData_->BeamShift_->SUMSHIFTCOEFF * this->RadarAntennaData_->SubBeamPattern_->HalfBeamWidthPos;
    this->RadarAntennaData_->BeamShift_->SHIFTERCHA = this->RadarAntennaData_->BeamShift_->DIFSHIFTCOEFF * this->RadarAntennaData_->SubBeamPattern_->HalfBeamWidthPos;

    this->RadarAntennaData_->FitCoeff_->A0 = std::sqrt(2) / 2;
    this->RadarAntennaData_->FitCoeff_->A1 = this->RadarAntennaData_->SubBeamPattern_->FirstZeroPointGain / (std::sqrt(2) / 2) / this->RadarAntennaData_->SubBeamPattern_->MaxGain;
    this->RadarAntennaData_->FitCoeff_->A2 = this->RadarAntennaData_->SubBeamPattern_->FirstZeroPointGain / this->RadarAntennaData_->SubBeamPattern_->FirstSideLobeGain;
    this->RadarAntennaData_->FitCoeff_->A3 = this->RadarAntennaData_->SubBeamPattern_->SecondZeroPointGain / this->RadarAntennaData_->SubBeamPattern_->FirstSideLobeGain;


}

RadarAntennaData *MPARParam::getRadarAntennaData()
{
    return this->RadarAntennaData_;
}

void MPARParam::WaveformSelection(const QString &type)
{
    this->TxSigPattern_->select(type);
}

int MPARParam::getMaxEventNum()
{
    return round(this->SchedulePeriod/this->DwellTime);
}

void MPARParam::TTFParam::FN_LTIDisc(double dt) {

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

    %
    % Check number of arguments
    %
    if nargin < 1
        error('Too few arguments');
    end
    if nargin < 2
        L = [];
    end
    if nargin < 3
        Q = [];
    end
    if nargin < 4
        dt = [];
    end

    if isempty(L)
        L = eye(size(F,1));
    end
    if isempty(Q)
        Q = zeros(size(F,1),size(F,1));
    end
    if isempty(dt)
        dt = 1;
    end

    %
    % Closed form integration of transition matrix
    %
    A = expm(F*dt);

    %
    % Closed form integration of covariance
    % by matrix fraction decomposition
    %
    n   = size(F,1);
    Phi = [F L*Q*L'; zeros(n,n) -F'];
    AB  = expm(Phi*dt)*[zeros(n,n);eye(n)];
    Q   = AB(1:n,:)/AB((n+1):(2*n),:);
    * 
    */

    // 1. 初始化
    if (dt <= 0) {
        dt = 1;
    }

    // 2. 计算状态转移矩阵
    arma::mat A = arma::expmat(F * dt);

    // 3. 计算离散过程协方差
    arma::mat Phi = arma::join_cols(
        arma::join_rows(F, L * Q0 * L.t()),
        arma::join_rows(arma::zeros(F.n_rows, F.n_cols), -F.t())
        );

    arma::mat AB = arma::expmat(Phi * dt) * arma::join_cols(arma::zeros(F.n_rows, F.n_cols), arma::eye(F.n_rows, F.n_rows));
    arma::mat Qd = AB.submat(0, 0, F.n_rows - 1, AB.n_cols - 1) / AB.submat(F.n_rows, 0, 2 * F.n_rows - 1, AB.n_cols - 1);

    // 4. 返回结果
    this->PHI = A;
    this->Q = Qd;

}

void MPARParam::RMParam::initialize(MPARParam *parent) {

    this->PHI = parent->TTFParam_.PHI;
    this->Q = parent->TTFParam_.Q;

    // diag([rr^2,rr^2,rr^2]); % 观测协方差矩阵
    auto rr = parent->TTFParam_.rr;
    this->RR = arma::diagmat(arma::vec{rr * rr, rr * rr, rr * rr});

    // % 目标最大容量
    this->TargetCapacity = parent->MaxTargetCapacity;

    // % 与事件调度周期保持一致
    this->Period = parent->SchedulePeriod;

    // % 雷达天线阵面倾斜角
    this->FrontInclineAngle = parent->FrontInclineAngle;

    // % 责任空域的方位角中心点(这里考虑是阵面法向与雷达站所在地正北方向之间的夹角)
    this->AzCoverCenter = parent->AzCoverCenter;

}

void TxSigPattern::select(const QString &type)
{

    if (type == "DFT") {
        PRT = 1.5e-3; // 脉冲重复周期，s
        PW = 50.0e-6; // 脉冲宽度，s
        BW = 1.0e6; // 发射调制带宽，Hz
        Np = 1; // 相参子脉冲数目
        InitPhase = 0.0; // 发射脉冲初始相位，rad
    } else if (type == "VRB") {
        /**
         % 速度跟踪事件需要选用高重频波形，对信号样式进行修改
        PRF = 40.0e3; % 中重频率值
        PRT = 1.0/PRF; % 脉冲重复周期，s
        DutyFactor = 0.1;
        
        TxSig.PRT = PRT;
        TxSig.PW = DutyFactor*PRT; % 脉冲宽度，s
        TxSig.BW = 1.0e6; % 发射调制带宽，Hz
        TxSig.Np = 64; % 相参子脉冲数目
        TxSig.InitPhase = 0.0; % 发射脉冲初始相位，rad
        */
        double PRF = 40.0e3; // 中重频率值
        PRT = 1.0 / 40.0e3; // 脉冲重复周期，s
        double DutyFactor = 0.1;

        this->PRT = PRT;
        this->PW = DutyFactor * PRT; // 脉冲宽度，s
        this->BW = 1.0e6; // 发射调制带宽，Hz
        this->Np = 64; // 相参子脉冲数目
        this->InitPhase = 0.0; // 发射脉冲初始相位，rad

    } else {
        this->PRT = 1.5e-3; // 脉冲重复周期，s
        this->PW = 50.0e-6; // 脉冲宽度，s
        this->BW = 1.0e6; // 发射调制带宽，Hz
        this->Np = 1; // 相参子脉冲数目
        this->InitPhase = 0.0; // 发射脉冲初始相位，rad
    }

}

} // namespace mpar
