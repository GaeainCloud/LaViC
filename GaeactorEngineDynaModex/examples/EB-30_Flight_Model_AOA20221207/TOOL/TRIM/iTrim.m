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
constraint  = 1; % 配平状态
[op_point,op_report,trim_prs] = fTrim(Vt0,Ze,Gama,phi0,Beta,Nzw,re0,constraint,mdlfilename);

%% 记录数据
Da          =  op_report.Input(1).u*ir2d;
De          =  op_report.Input(2).u*ir2d;
Dr          =  op_report.Input(3).u*ir2d;
Thr         =  op_report.Input(4).u*1.0;
aoa         =  op_report.Output(19).y*ir2d;
ot          = [Da;De;Dr;Thr;trim_prs;aoa];
% clear Da De Dr Thr trim_prs aoa;
