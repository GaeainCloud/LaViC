function VTOLtrimlin(CrntPtNum)
global TrmLn globals FlightPhaseConfig

Vt0   	= TrmLn.VVel(CrntPtNum);
Ze      = -TrmLn.VAlt(CrntPtNum);
theta0  = 0/globals.r2d;
Gama    = TrmLn.Vgamma0(CrntPtNum)/globals.r2d; 
Beta    = TrmLn.VBeta0(CrntPtNum)/globals.r2d; 
Nzw     = TrmLn.VNzw(CrntPtNum);
re0    	= TrmLn.Vr0(CrntPtNum)/globals.r2d;
constraint  = TrmLn.Model(CrntPtNum);
%% 防止配平奇异，给一个很小的速度
if(Vt0<=0)
    Vt0     = 0.0001;
end

% Alpha0  = -5.685e-05*Vt0^3 + 0.01612*Vt0^2 - 1.5208*Vt0 + 43.169;
Alpha   = 0/globals.r2d;
u0      = Vt0*cos(Beta)*cos(Alpha);
v0      = Vt0*sin(Beta);
w0      = Vt0*cos(Beta)*sin(Alpha);
TrmLn.uvw0      = [u0;v0;w0];
TrmLn.xyz0      = [0;0;Ze];
TrmLn.pqr0      = [0;0;0];
%% 定常盘旋 默认 滚转角30度配平
if(constraint== 3)
    phi0    = Beta;
else
    phi0    = 0.05;
end
TrmLn.euler0    = [phi0;theta0;0];

assignin('base','TrmLn', TrmLn);
if (FlightPhaseConfig.Value==1)
    mdlfilename = 'MultiCopterLinModel';
elseif(FlightPhaseConfig.Value==2)
    mdlfilename = 'VTOLinModel';
else
    mdlfilename = 'FixedWingLinModel';
end
%% 配平
% 目前该配平函数存在问题，在个别工况点会出现无法配平的现象，如H = 1000, V = 50的情况，但V = 49的工况点确可以配平，
% 目前相关资料较少，原因尚未查明，当前可通过选择合适配平点的方式开展工作。

[op_point,op_report,trim_prs] = UAVTrim(Vt0,Ze,Gama,phi0,Beta,Nzw,re0,constraint,mdlfilename);

%% 设定配平条件
% if (op_report.Input(4).u < 0 || op_report.Input(4).u > 1)
%    display('Trim Failed, Please Reselect operating point!'); 
%    return;
% end

%% 线化
sys = UAVlinearize(op_point,mdlfilename);

% ============================================================================================================================================
% ！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！变动模型后，注意检查状态变量顺序！！！！！！！！！！！！！！！！！！！！！！！！！！！！！
% ============================================================================================================================================


% 线性化结果状态方程状态变量为：u v w   xe ye ze   p q r   phi theta psi
% 线性化结果状态方程状态序号为：1 2 3   4  5  6    7 8 9   10   11   12
% 线性化结果输入操纵顺序为：[Da De Dr Thr]
% %% 纵向解耦CAS回路线性化模型
% % 选择固定翼纵向解耦内回路状态为：[u w q theta]
% % 选择固定翼纵向输入操纵为：[De Thr]
A_cas_lon   = sys.a([1,3,8,11],[1,3,8,11]);
B_cas_lon   = sys.b([1,3,8,11],[2,4]);
TrmLn.X0_cas_lon  = zeros(4,1);
% %% 纵向解耦CAS回路线性化模型
% % 选择固定翼纵向解耦内回路状态为：[v p r phi psi]
% % 选择固定翼纵向输入操纵为：[Da Dr]
A_cas_lat   = sys.a([2,7,9,10,12],[2,7,9,10,12]);
B_cas_lat   = sys.b([2,7,9,10,12],[1,3]);

TrmLn.X0_cas_lat  = zeros(5,1);
%% 操稳全状态线性化模型,用于显示特征根
% [u v w p q r phi theta psi]

A_Prim = sys.a([1,2,3,7,8,9,10,11,12],[1,2,3,7,8,9,10,11,12]); %9*9
B_Prim = sys.b([1,2,3,7,8,9,10,11,12],[1,2,3,4]);

% [u w q theta v p r phi psi]

% A_Prim = sys.a([1,3,8,11,2,7,9,10,12],[1,3,8,11,2,7,9,10,12]); %9*9
% B_Prim = sys.b([1,3,8,11,2,7,9,10,12],[2,3,4,1]);
% C_Prim = sys.c([4,5,6,7,8,9,10,11,12,19,20,22,23],[1,3,8,11,2,7,9,10,12]);
% D_Prim = sys.d([4,5,6,7,8,9,10,11,12,19,20,22,23],[2,3,4,1]);
% X0_Prim = zeros(9,1);
%% 耦合CAS回路线性化模型
% 选择固定翼耦合内回路状态为：[p q r w u v theta phi psi]
% % 选择固定翼输入操纵为：[Da De Dr]
% 选择固定翼耦合内回路观测为：[p q r w u v Vez theta phi psi],aeZ用微分洗出得到
A_cas   = sys.a([7,8,9,3,1,2,11,10,12],[7,8,9,3,1,2,11,10,12]); %9*9
B_cas   = sys.b([7,8,9,3,1,2,11,10,12],[1,2,3]); %9*3
C_cas   = sys.c([7,8,9,6,4,5,15,11,10,12],[7,8,9,3,1,2,11,10,12]); %10*9
D_cas   = sys.d([7,8,9,6,4,5,15,11,10,12],[1,2,3]); %10*3
TrmLn.X0_cas  = zeros(9,1);
%% 纵向AP回路线性化模型
% 选择纵向AP回路状态为：[p q r w u v theta xe ze]
% 选择纵向AP回路操纵为：[De Thr]
% 选择纵向AP回路观测为：[p q r w u v theta xe ze Vez alf Vex Gama],aeZ,aeX用微分洗出得到 
A_lon   = sys.a([7,8,9,3,1,2,11,4,6],[7,8,9,3,1,2,11,4,6]); %9*9
B_lon   = sys.b([7,8,9,3,1,2,11,4,6],[1,2,3]); %9*2
C_lon   = sys.c([7,8,9,6,4,5,11,16,18,15,19,13,22],[7,8,9,3,1,2,11,4,6]); %13*9
D_lon   = sys.d([7,8,9,6,4,5,11,16,18,15,19,13,22],[1,2,3]); %13*2
TrmLn.X0_lon  = zeros(9,1);
%% 横航向AP回路线性化模型
% 选择横航向AP回路状态为：[p q r w u v phi psi ye]
% 选择横航向AP回路操纵为：[Da Dr]
% 选择横航向AP回路观测为：[p q r w u v phi psi Vey ye],aeY用微分洗出得到
A_lat   = sys.a([7,8,9,3,1,2,10,12,5],[7,8,9,3,1,2,10,12,5]); %9*9
B_lat   = sys.b([7,8,9,3,1,2,10,12,5],[1,2,3]); %9*2
C_lat   = sys.c([7,8,9,6,4,5,10,12,14,17,23,20],[7,8,9,3,1,2,10,12,5]); %12*9
D_lat   = sys.d([7,8,9,6,4,5,10,12,14,17,23,20],[1,2,3]); %12*2
TrmLn.X0_lat  = zeros(9,1);
%% 配平结果检出
TrmLn.uvw(:,:,CrntPtNum)      = [op_report.Outputs(4).y;
                   op_report.Outputs(5).y;
                   op_report.Outputs(6).y];
TrmLn.xyz(:,:,CrntPtNum)      = [0;0;Ze];
TrmLn.pqr(:,:,CrntPtNum)      = [op_report.Outputs(7).y;
                   op_report.Outputs(8).y;
                   op_report.Outputs(9).y;];
TrmLn.euler(:,:,CrntPtNum)    = [op_report.Outputs(10).y
                   op_report.Outputs(11).y
                   op_report.Outputs(12).y];
qcops0          = op_report.Outputs(28).y;           
Vc0             = 340*sqrt(5.*((qcops0+1.)^(2./7)-1.));
% PwrRqmt     = op_report.Outputs(27).y*0.001;
%% 配平结果放入对应存储空间
TrmLn.VTrimDaCmd(CrntPtNum)            =  op_report.Input(1).u;
TrmLn.VTrimDeCmd(CrntPtNum)            =  op_report.Input(2).u;
TrmLn.VTrimDrCmd(CrntPtNum)            =  op_report.Input(3).u;
TrmLn.VTrimThrCmd(CrntPtNum)            =  op_report.Input(4).u;
TrmLn.VTrimPhi(CrntPtNum)     = op_report.Outputs(10).y*globals.r2d;
TrmLn.VTrimTheta(CrntPtNum)   = op_report.Outputs(11).y*globals.r2d;
TrmLn.VTrimPsi(CrntPtNum)     = op_report.Outputs(12).y*globals.r2d;
% TrmLn.VTrimAlpha(CrntPtNum)   = op_report.Outputs(19).y;
TrmLn.VAlpha0(CrntPtNum)   = op_report.Outputs(19).y;
TrmLn.VVc0(CrntPtNum)         = abs(Vc0);
TrmLn.gamma0(CrntPtNum)         = op_report.Outputs(22).y;
TrmLn.Alpha0(CrntPtNum)         = op_report.Outputs(19).y;
TrmLn.beta0(CrntPtNum)          = op_report.Outputs(20).y;
TrmLn.FAero(CrntPtNum)          = op_report.Outputs(29).y;
TrmLn.FMotor(CrntPtNum)         = op_report.Outputs(30).y;
TrmLn.FMotor_1(CrntPtNum)       = op_report.Outputs(31).y;
TrmLn.FMotor_2(CrntPtNum)       = op_report.Outputs(32).y;

    
%% 申请配平精度存储空间
TrmLn.VTrimPrs(CrntPtNum)   	= trim_prs;
%% 配平结果存储
TrmLn.TA_prim(:,:,CrntPtNum)	= A_Prim;
TrmLn.TB_prim(:,:,CrntPtNum)    = B_Prim;
TrmLn.Teig_prim(:,:,CrntPtNum)= eig(A_Prim);
TrmLn.TA_cas(:,:,CrntPtNum)	= A_cas;
TrmLn.TB_cas(:,:,CrntPtNum)	= B_cas;
TrmLn.TC_cas(:,:,CrntPtNum)	= C_cas;
TrmLn.TD_cas(:,:,CrntPtNum)	= D_cas;
TrmLn.TA_cas_lon(:,:,CrntPtNum)	= A_cas_lon;
TrmLn.TB_cas_lon(:,:,CrntPtNum)	= B_cas_lon;
TrmLn.TA_cas_lat(:,:,CrntPtNum)	= A_cas_lat;
TrmLn.TB_cas_lat(:,:,CrntPtNum)	= B_cas_lat;
TrmLn.Teig_cas_lon(:,:,CrntPtNum)= eig(A_cas_lon);
TrmLn.Teig_cas_lat(:,:,CrntPtNum)= eig(A_cas_lat);
TrmLn.TA_lon(:,:,CrntPtNum)	= A_lon;
TrmLn.TB_lon(:,:,CrntPtNum)	= B_lon;
TrmLn.TC_lon(:,:,CrntPtNum)	= C_lon;
TrmLn.TD_lon(:,:,CrntPtNum)	= D_lon;
TrmLn.TA_lat(:,:,CrntPtNum)	= A_lat;
TrmLn.TB_lat(:,:,CrntPtNum)	= B_lat;
TrmLn.TC_lat(:,:,CrntPtNum)	= C_lat;
TrmLn.TD_lat(:,:,CrntPtNum)	= D_lat;

%% 配平结果写入base基本空间
assignin('base','TrmLn', TrmLn);
