%% 初始化线化配平模块
% TrimLinInit
global TrmLn CtrlDev_State trimlin_states FigHdl globals
%中继型  1
%侦察型  2
%袭扰震慑型  3
%消耗诱饵型  4
%打击型  5
TrmLn.Conf          = 1;

% 配平海拔高度，单位:m
% TrmLn.Alt           = PFM.EcoAltMin;
% 配平海拔速度，单位:m/s
% TrmLn.Vel           = PFM.EcoVelMin;
% 最大允许选点数
TrmLn.MaxTrimPts    = 40;
% 选点疏密程度,0：最少(5个点)，1最多(TrmLn.MaxTrimPts)
TrmLn.AutoPtDens    = 0;
% 当前已有配平点数
TrmLn.NTrimPts      = 0;
% 当前配平状态
trimlin_states      = 0;% 已选点=1，未完全配平=2，已完全配平=3；
% 当控制律设计状态
CtrlDev_State       = 0;% 未完全配平=0，完全配平=1，增益已加载=2，可开始调参=3

% 配平模式1
% 1，1g平飞
% 2，定常盘旋
% 3,俯冲
TrmLn.constraint    = 1;

% 当前点号
TrmLn.CrntPtNum     = 0;
% 选点模式初始化：0手动选点，1自动选点
TrmLn.PtPkMode      = 0;
%% 配平输入存储空间
% 法向过载
TrmLn.Model         = zeros(TrmLn.MaxTrimPts,1);
TrmLn.VVel          = NaN(TrmLn.MaxTrimPts,1);
TrmLn.VAlt          = NaN(TrmLn.MaxTrimPts,1);
TrmLn.Vgamma0     	= zeros(TrmLn.MaxTrimPts,1);
TrmLn.VNzw          = ones(TrmLn.MaxTrimPts,1);
TrmLn.VBeta0     	= zeros(TrmLn.MaxTrimPts,1);
TrmLn.Vr0           = zeros(TrmLn.MaxTrimPts,1);
%% 申请配平结果存储空间
% 配平线化状态0，未配平线化，1已配平，2已经线化
% TrmLn.VTrimLinState = zeros(TrmLn.MaxTrimPts,1);
TrmLn.VTrimPhi      = NaN(TrmLn.MaxTrimPts,1);
TrmLn.VTrimTheta 	= TrmLn.VTrimPhi;
TrmLn.VTrimPrs   	= TrmLn.VTrimPhi;
TrmLn.VTrimDaCmd    = TrmLn.VTrimPhi;
TrmLn.VTrimDeCmd	 = TrmLn.VTrimPhi;
TrmLn.VTrimDrCmd 	 = TrmLn.VTrimPhi;
TrmLn.VTrimThrCmd 	 = TrmLn.VTrimPhi;
TrmLn.VVc0      	= TrmLn.VTrimPhi;
TrmLn.VAlpha0    	= TrmLn.VTrimPhi;
%% 申请线化结果存储空间
TrmLn.TA_prim     	= zeros(9,9,TrmLn.MaxTrimPts);
TrmLn.Teig_prim   	= NaN(9,1,TrmLn.MaxTrimPts);
TrmLn.TA_cas     	= zeros(9,9,TrmLn.MaxTrimPts);
TrmLn.TB_cas     	= zeros(9,3,TrmLn.MaxTrimPts);
TrmLn.TC_cas     	= zeros(10,9,TrmLn.MaxTrimPts);
TrmLn.TD_cas      	= zeros(10,3,TrmLn.MaxTrimPts);
TrmLn.TA_lon    	= zeros(9,9,TrmLn.MaxTrimPts);
TrmLn.TB_lon     	= zeros(9,3,TrmLn.MaxTrimPts);
TrmLn.TC_lon     	= zeros(13,9,TrmLn.MaxTrimPts);
TrmLn.TD_lon      	= zeros(13,3,TrmLn.MaxTrimPts);
TrmLn.TA_lat     	= zeros(9,9,TrmLn.MaxTrimPts);
TrmLn.TB_lat      	= zeros(9,3,TrmLn.MaxTrimPts);
TrmLn.TC_lat     	= zeros(12,9,TrmLn.MaxTrimPts);
TrmLn.TD_lat    	= zeros(12,3,TrmLn.MaxTrimPts);
%% 配平线化约束品质边界
TrmLn.TrimPhiMax	= 6; % deg
TrmLn.TrimThetaMax	= 6; % deg
TrmLn.TrimPrsMax	= 1e-6;
TrmLn.BndTrimDaCmd   = [];
TrmLn.BndTrimDeCmd   = [];
TrmLn.BndTrimDrCmd   = [];
TrmLn.BndTrimThrCmd   = [];
TrmLn.BndPZ_real    = [];
TrmLn.BndPZ_img     = [];
TrmLn.BndKsi        = 0.707;
TrmLn.BndWn         = 4; % rad
%% 申请绘图句柄存储空间
FigHdl.Pts          = zeros(TrmLn.MaxTrimPts,1);
FigHdl.TrimTheta    = zeros(TrmLn.MaxTrimPts,1);
FigHdl.TrimPhi      = zeros(TrmLn.MaxTrimPts,1);
FigHdl.TrimPrs      = zeros(TrmLn.MaxTrimPts,1);
FigHdl.TrimDaCmd     = zeros(TrmLn.MaxTrimPts,1);
FigHdl.TrimDeCmd     = zeros(TrmLn.MaxTrimPts,1);
FigHdl.TrimDrCmd     = zeros(TrmLn.MaxTrimPts,1);
FigHdl.TrimThrCmd     = zeros(TrmLn.MaxTrimPts,1);
FigHdl.PZMap      = zeros(TrmLn.MaxTrimPts,1);
%% 写入基础空间
assignin('base','TrmLn', TrmLn);
assignin('base','FigHdl', FigHdl);
assignin('base','CtrlDev_State', CtrlDev_State);
assignin('base','globals', globals);