%% 选点
% Vt0 = 15;
% Ze = -3000;

%% 初始参数
ir2d    = 180/pi;
phi0    = 0/ir2d;
theta0  = 0/ir2d;
Gama    = 0/ir2d;
Beta    = 0/ir2d;
Nzw     = 1;
re0   	= 0/ir2d;


% 为了能够配平，初始迎角设置不能为常值，需跟速度关联
% Alpha0  = 0.0074*Vt0^2 - 1.1019*Vt0 + 36.886;
Alpha   = 0.0/ir2d;
u0      = Vt0*cos(Beta)*cos(Alpha);
v0      = Vt0*sin(Beta);
w0      = Vt0*cos(Beta)*sin(Alpha);
TrmLn.uvw0      = [u0;v0;w0];
TrmLn.xyz0      = [0;0;Ze];
TrmLn.pqr0      = [0;0;0];
TrmLn.euler0    = [phi0;theta0;0];
assignin('base','TrmLn', TrmLn);
%% 配平
constraint  = 1;
mdlfilename = 'YH50FixLinModel';
% % 首次配平
% [~,op_report,~] = fTrim(Vt0,Ze,Gama,phi0,Beta,Nzw,re0,constraint,mdlfilename);
% % 二次配平
% Alpha   = op_report.Output(19).y;
% u0      = Vt0*cos(Beta)*cos(Alpha);
% v0      = Vt0*sin(Beta);
% w0      = Vt0*cos(Beta)*sin(Alpha);
% TrmLn.uvw0      = [u0;v0;w0];
% assignin('base','TrmLn', TrmLn);
[op_point,op_report,trim_prs] = fTrim(Vt0,Ze,Gama,phi0,Beta,Nzw,re0,constraint,mdlfilename);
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
phi0    = TrmLn.euler0(1);
theta0  = TrmLn.euler0(2);
aex0_g	= -tan(theta0);
aey0_g	= tan(phi0);
gamma0  = op_report.Outputs(22).y;
alf0    = op_report.Outputs(19).y;
beta0  	= op_report.Outputs(20).y;
qcops0  = op_report.Outputs(25).y;
Vc0     =340*sqrt(5.*((qcops0+1.)^(2./7)-1.));
%% 记录数据
Da          =  op_report.Input(1).u*ir2d;
De          =  op_report.Input(2).u*ir2d;
Dr          =  op_report.Input(3).u*ir2d;
Thr         =  op_report.Input(4).u*1.0;
aoa         =  op_report.Output(19).y*ir2d;
ot          = [Da;De;Dr;Thr;trim_prs;aoa];
