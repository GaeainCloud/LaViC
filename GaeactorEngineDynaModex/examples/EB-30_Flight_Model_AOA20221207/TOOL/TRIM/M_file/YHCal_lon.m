Vt0 = 11;
Ze  = -500;

ir2d = 180/pi;
phi0    = 0/ir2d;
theta0  = 0/ir2d;
Gama    = 0/ir2d; 
% 为了能够配平，初始迎角设置不能为常值，需跟速度关联
% Alpha0  = 0.0074*Vt0^2 - 1.1019*Vt0 + 36.886;
Alpha   = 0/ir2d;
Beta    = 0/ir2d;
Nzw     = 1;
re0   	= 0/ir2d;
constraint      = 1;

TrmLon.x0     = 0.0;
TrmLon.z0     = Ze;
TrmLon.V0     = Vt0;
TrmLon.aoa0   = Alpha;
TrmLon.q0     = 0.0;
TrmLon.pitch0 = 0.0;
assignin('base','TrmLon', TrmLon);

mdlfilename = 'YH10Linr_lon';
%% 配平
[op_point,op_report,trim_prs] = YHTrim_lon(Vt0,Ze,Gama,phi0,Beta,Nzw,re0,constraint,mdlfilename);
Da          =  0.0;
De          =  op_report.Input(1).u*ir2d;
Dr          =  0.0;
Thr         =  op_report.Input(2).u*1;
iaoa        =  op_report.Output(19).y;
aoa         =  iaoa*ir2d;
Trimout = [Da;De;Dr;Thr;trim_prs;aoa];
% i_uvw = [op_report.Outputs(4).y,op_report.Outputs(5).y,op_report.Outputs(6).y];
% i_eu  = [op_report.Outputs(10).y,op_report.Outputs(11).y,op_report.Outputs(12).y];
%% 线化
% sys = YHlinr_lon(op_point,mdlfilename);
% 线性化结果状态方程状态变量为：V aoa q theta xe ze
% 线性化结果状态方程状态序号为：1  2  3   4   5  6  
% 线性化结果输入操纵顺序为：[De Thr]
%% 内回路纵向
A_lon_p = [-0.0932 7.5362 0 -9.7922;
           -0.1617 -5.3904 1 0;
           0.0115 -10.1599 -3.7764 0;
           0 0 1 0];
B_lon_p = [-0.5142 3.6681;
           -0.7744 -0.0089;
           -39.5786 -0.1116;
           0 0];
% 状态：V aoa q theta [1 2 3 4]
% 输入：De Thr [1 2]
% 输出：q theta alpha Az Ax  [8 11 19 27 25]
% lon_A = sys.a([1 2 3 4],[1 2 3 4]);
% lon_B = sys.b([1 2 3 4],[1 2]);
% lon_C = sys.c([8 11 19 27 25],[1 2 3 4]);
% lon_D = sys.d([8 11 19 27 25],[1 2]);
[b,a]     = ss2tf(A_lon_p,B_lon_p,lon_C,lon_D,1);
bdn       = ones(5,length(a))*NaN;
bdn(1:4,:)= b(1:4,:);
bdn(5,:)   = a;
Gs=tf(bdn(3,:),bdn(5,:));
% [b,a]     = ss2tf(lon_A,lon_B,lon_C,lon_D,2);
% bdp       = ones(2,length(a))*NaN;
% bdp(1,:)  = b(5,:);
% bdp(2,:)  = a;

% 状态：aoa q theta [2 3 4]
% 输入：De [1]
% 输出：q theta alpha Az [8 11 19 27]
% lon_A = sys.a([2 3 4],[2 3 4]);
% lon_B = sys.b([2 3 4],[1]);
% lon_C = sys.c([8 11 19 27],[2 3 4]);
% lon_D = sys.d([8 11 19 27],[1]);
% [b,a]     = ss2tf(lon_A,lon_B,lon_C,lon_D);
% bde       = ones(5,length(a))*NaN;
% bde(1:4,:)= b(1:4,:);
% bde(5,:)  = a;

%% 
Eig_lon_A = eig(lon_A);
figure(1);
plot(real(Eig_lon_A), imag(Eig_lon_A),'*');
grid on
xlabel('real')
ylabel('imag')

lg=logspace(-2,2,401);
figure(1);
bode(Hs,'r*');
grid on;
hold on;
bode(Gs,'b')
legend('MATLAB线化结果','公式线化结果')

figure(2);
bode(Hs,'r*');
grid on;
hold on;
bode(Ts,'b')
legend('航迹-机体系模型线化结果','机体-机体系模型线化结果')
