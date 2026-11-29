function AHtrimlin(CrntPtNum)
global TrmLn globals 
globals.r2d = 180/pi;
globals.g0 = 9.8;
globals.Ts = 0.005;
Vt0   	= TrmLn.VVel(CrntPtNum);
Ze      = -TrmLn.VAlt(CrntPtNum);
theta0  = -0/globals.r2d;
Gama    = TrmLn.Vgamma0(CrntPtNum)/globals.r2d; 
Beta    = TrmLn.VBeta0(CrntPtNum)/globals.r2d;
Nzw     = TrmLn.VNzw(CrntPtNum);
re0    	= TrmLn.Vr0(CrntPtNum)/globals.r2d;
constraint  = TrmLn.Model(CrntPtNum);
%% 防止配平奇异，给一个很小的速度
if(Vt0<=0)
    Vt0     = 0.0001;
end

Alpha0  = 0;
Alpha   = Alpha0/globals.r2d;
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
    phi0    = 0;
end
TrmLn.euler0    = [phi0;theta0;0];
% theta0 = 2/57.3;
assignin('base','TrmLn', TrmLn);
assignin('base','globals', globals);
mdlfilename = 'YH50FixLinModel';
 %% 配平
[op_point,op_report,trim_prs] = XCTrim(Vt0,Ze,Gama,phi0,Beta,Nzw,re0,constraint,mdlfilename);
%% 线化
sys = XClinearize(op_point,mdlfilename);
% 线性化结果状态方程状态变量为：u v w xe ye ze p q r phi theta psi  
% 线性化结果状态方程状态序号为：1 2 3 4  5  6  7 8 9 10  11    12
% 线性化结果输入操纵顺序为：[Da De Dr Thr]
%% 操稳全状态线性化模型,用于显示特征根
% [u w q theta v p r phi psi]
A_Prim = sys.a([1,3,8,11,2,7,9,10,12],[1,3,8,11,2,7,9,10,12]);
B_Prim = sys.b([1,3,8,11,2,7,9,10,12],[2,4,3,1]); 
C_Prim = sys.c([4,5,6,7,8,9,10,11,12,19,20,22,23],[1,3,8,11,2,7,9,10,12]);
D_Prim = sys.d([4,5,6,7,8,9,10,11,12,19,20,22,23],[2,4,3,1]);
X0_Prim = zeros(9,1);
%% 耦合CAS回路线性化模型
% 选择直升机耦合内回路状态为：[p q r w u v theta phi psi]
% 选择直升机输入操纵为：[A1 B1 Atr A0]
% 选择直升机耦合内回路观测为：[p q r w v u Vez theta phi psi],aeZ用微分洗出得到
A_cas   = sys.a([7,8,9,3,1,2,11,10,12],[7,8,9,3,1,2,11,10,12]); %9*9
B_cas   = sys.b([7,8,9,3,1,2,11,10,12],[1,2,3]); %9*3
C_cas   = sys.c([7,8,9,6,4,5,15,11,10,12],[7,8,9,3,1,2,11,10,12]); %10*9
D_cas   = sys.d([7,8,9,6,4,5,15,11,10,12],[1,2,3]); %10*3
X0_cas  = zeros(9,1);
%% 纵向AP回路线性化模型
% 选择纵向AP回路状态为：[u w q theta]
% 选择纵向AP回路操纵为：[De Thr]
A_cas_lon   = sys.a([1,3,8,11],[1,3,8,11]);
B_cas_lon   = sys.b([1,3,8,11],[2,4]);
C_cas_lon   = sys.c([4,6,8,11],[1,3,8,11]);
D_cas_lon   = sys.d([4,6,8,11],[2,4]);
X0_cas_lon  = zeros(4,1);
%% 横航向AP回路线性化模型
% 选择横航向AP回路状态为：[v p r phi psi]
% 选择横航向AP回路操纵为：[A1 Atr]
% 选择横航向AP回路观测为：[p q r w u v phi psi Vey ye psd beta],aeY用微分洗出得到
A_cas_lat   = sys.a([2,7,9,10,12],[2,7,9,10,12]);
B_cas_lat   = sys.b([2,7,9,10,12],[1,3]);
C_cas_lat   = sys.c([6,7,9,10],[2,7,9,10,12]);
D_cas_lat   = sys.d([6,7,9,10],[1,3]);
X0_cas_lat  = zeros(4,1);
%% 纵向AP回路线性化模型
% 选择纵向AP回路状态为：[p q r w u v theta xe ze]
% 选择纵向AP回路操纵为：[De Thr]
% 选择纵向AP回路观测为：[p q r w u v theta xe ze Vez alf Vex Gama],aeZ,aeX用微分洗出得到 
A_lon   = sys.a([7,8,9,3,1,2,11,4,5],[7,8,9,3,1,2,11,4,6]);%9*9
B_lon   = sys.b([7,8,9,3,1,2,11,4,6],[1,2,3]); %9*2
C_lon   = sys.c([7,8,9,6,4,5,11,16,18,15,19,13,22],[7,8,9,3,1,2,11,4,6]); %13*9
D_lon   = sys.d([7,8,9,6,4,5,11,16,18,15,19,13,22],[1,2,3]); %13*2
TrmLn.X0_lon  = zeros(9,1);
%% 横航向AP回路线性化模型
% 选择横航向AP回路状态为：[p q r w u v phi psi ye]
% 选择横航向AP回路操纵为：[Da Dr]
% 选择横航向AP回路观测为：[p q r w u v phi psi Vey ye psd beta],aeY用微分洗出得到
A_lat   = sys.a([7,8,9,3,1,2,10,12,6],[7,8,9,3,1,2,10,12,6]); %9*9
B_lat   = sys.b([7,8,9,3,1,2,10,12,6],[1,2,3]); %9*2
C_lat   = sys.c([7,8,9,6,4,5,10,12,14,17,2,20],[7,8,9,3,1,2,10,12,6]); %12*9
D_lat   = sys.d([7,8,9,6,4,5,10,12,14,17,2,20],[1,2,3]); %12*2
TrmLn.X0_lat  = zeros(9,1);
%% 配平结果检出
TrmLn.uvw0      = [op_report.Outputs(4).y;
                   op_report.Outputs(5).y;
                   op_report.Outputs(6).y];
TrmLn.xyz0      = [0;0;Ze];
TrmLn.pqr0      = [op_report.Outputs(7).y;
                   op_report.Outputs(8).y;
                   op_report.Outputs(9).y;];
TrmLn.euler0    = [op_report.Outputs(10).y
                   op_report.Outputs(11).y
                   op_report.Outputs(12).y];
% qcops0          = op_report.Outputs(28).y;           
Vat             = op_report.Outputs(24).y;
Vc0             = Vat2Vc(TrmLn.VAlt(CrntPtNum),Vat);
% PwrRqmt     = op_report.Outputs(27).y*0.001;
%% 配平结果放入对应存储空间
TrmLn.VTrimDaCmd(CrntPtNum)            =  op_report.Input(1).u*globals.r2d;
TrmLn.VTrimDeCmd(CrntPtNum)            =  op_report.Input(2).u*globals.r2d;
TrmLn.VTrimDrCmd(CrntPtNum)            =  op_report.Input(3).u*globals.r2d;
TrmLn.VTrimThrCmd(CrntPtNum)            =  op_report.Input(4).u;
TrmLn.VTrimPhi(CrntPtNum)     = TrmLn.euler0(1)*globals.r2d;
TrmLn.VTrimTheta(CrntPtNum)   = TrmLn.euler0(2)*globals.r2d;
TrmLn.VTrimPsi(CrntPtNum)     = TrmLn.euler0(3)*globals.r2d;
% TrmLn.VTrimAlpha(CrntPtNum)   = op_report.Outputs(19).y;
TrmLn.VAlpha0(CrntPtNum)   = op_report.Outputs(19).y;
TrmLn.VVc0(CrntPtNum)         = abs(Vc0);
TrmLn.gamma0         = op_report.Outputs(22).y;
TrmLn.Alpha0         = op_report.Outputs(19).y;
TrmLn.beta0          = op_report.Outputs(20).y;
%% 申请配平精度存储空间
TrmLn.VTrimPrs(CrntPtNum)   	= trim_prs;
%% 配平结果存储
TrmLn.TA_prim(:,:,CrntPtNum)	= A_Prim;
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
