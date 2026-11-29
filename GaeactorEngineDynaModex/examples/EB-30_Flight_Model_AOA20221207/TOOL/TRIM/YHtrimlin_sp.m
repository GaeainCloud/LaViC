T_A = 500;
T_V = 10;
Ze  = -T_A;
Vt0 = Vc2Vat(T_A,T_V);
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
u0      = Vt0*cos(Beta)*cos(Alpha);
v0      = Vt0*sin(Beta);
w0      = Vt0*cos(Beta)*sin(Alpha);
constraint      = 2;

TrmLn.uvw0      = [u0;v0;w0];
TrmLn.xyz0      = [0;0;Ze];
TrmLn.pqr0      = [0;0;0];
TrmLn.euler0    = [phi0;theta0;0];
assignin('base','TrmLn', TrmLn);
%

mdlfilename = 'YH50FixLinModel';
%% 配平
[op_point,op_report,trim_prs] = YHTrim(Vt0,Ze,Gama,phi0,Beta,Nzw,re0,constraint,mdlfilename);
Da          =  op_report.Input(1).u*ir2d;
De          =  op_report.Input(2).u*ir2d;
Dr          =  op_report.Input(3).u*ir2d;
Thr         =  op_report.Input(4).u*1;
aoa        =  op_report.Output(19).y*ir2d;
Trimout = [Da;De;Dr;Thr;trim_prs;aoa];
% i_uvw = [op_report.Outputs(4).y,op_report.Outputs(5).y,op_report.Outputs(6).y];
% i_eu  = [op_report.Outputs(10).y,op_report.Outputs(11).y,op_report.Outputs(12).y];
%% 线化
% sys = YHlinr(op_point,mdlfilename);
% 线性化结果状态方程状态变量为：u v w xe ye ze p q r phi theta psi  
% 线性化结果状态方程状态序号为：1 2 3 4  5  6  7 8 9 10  11    12
% 线性化结果输入操纵顺序为：[Da De Dr Thr]
%% 内回路纵向
% 状态：u w q theta [1 3 8 11]
% 输入：De Thr [2 4]
% 输出：q theta alpha Az Ax  [8 11 19 27 25]
% A_lon = sys.a([1 3 8 11],[1 3 8 11]);
% B_lon = sys.b([1 3 8 11],[2 4]);
% C_lon = sys.c([8 11 19 27 25],[1 3 8 11]);
% D_lon = sys.d([8 11 19 27 25],[2 4]);

% 状态：w q theta [3 8 11]
% 输入：De [2]
% 输出：q theta alpha Az Ax [8 11 19 27]
% A_lon = sys.a([3 8 11],[3 8 11]);
% B_lon = sys.b([3 8 11],[2]);
% C_lon = sys.c([8 11 19 27],[3 8 11]);
% D_lon = sys.d([8 11 19 27],[2]);

% [b,a]     = ss2tf(A_lon,B_lon,C_lon,D_lon,1);
% bon       = ones(6,length(a))*NaN;
% bon(1:4,:)= b(1:4,:);
% bon(6,:)  = a;
% % Ts=tf(bn(3,:),bn(5,:));
% [b,a]     = ss2tf(A_lon,B_lon,C_lon,D_lon,2);
% bon(5,:)  = b(5,:);
% clear a b
%% 内回路横航向
% 状态：v p r phi [2 7 9 10]
% 输入：Da Dr[1 3]
% 输出：p phi r beta Ay [7 9 10 20 26]
% A_lat = sys.a([2 7 9 10],[2 7 9 10]);
% B_lat = sys.b([2 7 9 10],[1 3]);
% C_lat = sys.c([7 10 9 20 26],[2 7 9 10]);
% D_lat = sys.d([7 10 9 20 26],[1 3]);
% % x0_lat   = [];
% [b,a]    = ss2tf(A_lat,B_lat,C_lat,D_lat,1);
% bat       = ones(6,length(a))*NaN;
% bat(1:2,:)= b(1:2,:);
% bat(6,:)  = a;
% [b,a]    = ss2tf(A_lat,B_lat,C_lat,D_lat,2);
% bat(3:5,:)= b(3:5,:);
% clear a b
% tfnd = [bon bat];
%% 操稳全状态线性化模型,用于显示特征根
% [u w q theta v p r phi psi]
% A_Prim = sys.a([7,9,11,2,8,10,12,1,3],[7,9,11,2,8,10,12,1,3]);
% B_Prim = sys.b([7,9,11,2,8,10,12,1,3],[2,3,4,1]); %B_Prim = sys.b([7,8,11,2,9,10,12,1,3],[2,3,4,1]);其中8和9通道调换位置
% C_Prim = sys.c([4,5,6,7,8,9,10,11,12,19,20,22,23],[7,9,11,2,8,10,12,1,3]);
% D_Prim = sys.d([4,5,6,7,8,9,10,11,12,19,20,22,23],[2,3,4,1]);
% X0_Prim = zeros(9,1);
% %% 
% Eig = eig(A_lon);
% figure(1);
% plot(real(Eig), imag(Eig),'*');
% grid on
% xlabel('real')
% ylabel('imag')
%% 耦合CAS回路线性化模型
% 选择直升机耦合内回路状态为：[p q r w u v theta phi psi]
% 选择直升机输入操纵为：[A1 B1 Atr A0]
% 选择直升机耦合内回路观测为：[p q r w u v Vez],aeZ用微分洗出得到
% A_cas   = sys.a([10,11,12,9,7,8,2,1,3],[10,11,12,9,7,8,2,1,3]);
% B_cas   = sys.b([10,11,12,9,7,8,2,1,3],[2,3,4,1]);
% C_cas   = sys.c([7,8,9,6,4,5,15,11,10,12],[10,11,12,9,7,8,2,1,3]);
% D_cas   = sys.d([7,8,9,6,4,5,15,11,10,12],[2,3,4,1]);
% X0_cas  = zeros(9,1);

% X0_cas  = [op_report.States(2).x;op_report.States(3).x(3);op_report.States(3).x(1:2)];
%% 纵向AP回路线性化模型
% 选择纵向AP回路状态为：[p q r w u v theta xe ze]
% 选择纵向AP回路操纵为：[B1 A0]
% 选择纵向AP回路观测为：[p q r w u v theta xe ze Vez alf Vex gamma],aeZ,aeX用微分洗出得到 
% A_lon   = sys.a([10,11,12,9,7,8,2,4,6],[10,11,12,9,7,8,2,4,6]);
% B_lon   = sys.b([10,11,12,9,7,8,2,4,6],[2,3,4,1]);
% C_lon   = sys.c([7,8,9,6,4,5,11,16,18,15,19,13,22],[10,11,12,9,7,8,2,4,6]);
% D_lon   = sys.d([7,8,9,6,4,5,11,16,18,15,19,13,22],[2,3,4,1]);
% X0_lon  = zeros(9,1);
% X0_lon  = [op_report.States(2).x;op_report.States(3).x(3);...
%            op_report.States(3).x(1:2);op_report.States(1).x(2);...
%            op_report.States(4).x(1);op_report.States(4).x(3);];
%% 横航向AP回路线性化模型
% 选择横航向AP回路状态为：[p q r w u v phi psi ye]
% 选择横航向AP回路操纵为：[A1 Atr]
% 选择横航向AP回路观测为：[p q r w u v phi psi Vey ye psd beta],aeY用微分洗出得到
% A_lat   = sys.a([10,11,12,9,7,8,1,3,5],[10,11,12,9,7,8,1,3,5]);
% B_lat   = sys.b([10,11,12,9,7,8,1,3,5],[2,3,4,1]);
% C_lat   = sys.c([7,8,9,6,4,5,10,12,14,17,23,20],[10,11,12,9,7,8,1,3,5]);
% D_lat   = sys.d([7,8,9,6,4,5,10,12,14,17,23,20],[2,3,4,1]);
% X0_lat  = zeros(9,1);
% X0_lat  = [op_report.States(2).x;op_report.States(3).x(3);...
%            op_report.States(3).x(1:2);op_report.States(1).x(1);...
%            op_report.States(1).x(3);op_report.States(4).x(2);];
%% 配平结果检出
% TrmLn.uvw0      = [op_report.Outputs(4).y;
%                    op_report.Outputs(5).y;
%                    op_report.Outputs(6).y];
% TrmLn.xyz0      = [0;0;Ze];
% TrmLn.pqr0      = [op_report.Outputs(7).y;
%                    op_report.Outputs(8).y;
%                    op_report.Outputs(9).y;];
% TrmLn.euler0    = [op_report.Outputs(10).y
%                    op_report.Outputs(11).y
%                    op_report.Outputs(12).y];
% phi0    = TrmLn.euler0(1);
% theta0  = TrmLn.euler0(2);
% aex0_g	= -tan(theta0);
% aey0_g	= tan(phi0);
% gamma0  = op_report.Outputs(22).y;
% alf0    = op_report.Outputs(19).y;
% beta0  	= op_report.Outputs(20).y;
% qcops0  = op_report.Outputs(25).y;
% Vc0     =340*sqrt(5.*((qcops0+1.)^(2./7)-1.));
