
Vl = 8.0;
Vr = 20.0;
Ze = -4500;
ot = zeros(6,Vr-Vl+1);

ir2d = 180/pi;
phi0    = 0/ir2d;
theta0  = 0/ir2d;
Gama    = 0/ir2d;
Beta    = 0/ir2d;
Nzw     = 1;
re0   	= 0/ir2d;
constraint      = 1;
mdlfilename = 'YH50FixLinModel';

for i = Vl:1.0:Vr
Vt0 = i;
% 为了能够配平，初始迎角设置不能为常值，需跟速度关联
% Alpha0  = 0.0074*Vt0^2 - 1.1019*Vt0 + 36.886;
Alpha   = 0.0;
u0      = Vt0*cos(Beta)*cos(Alpha);
v0      = Vt0*sin(Beta);
w0      = Vt0*cos(Beta)*sin(Alpha);
TrmLn.uvw0      = [u0;v0;w0];
TrmLn.xyz0      = [0;0;Ze];
TrmLn.pqr0      = [0;0;0];
TrmLn.euler0    = [phi0;theta0;0];
assignin('base','TrmLn', TrmLn);

%% 配平
[~,op_report,~] = XCTrim(Vt0,Ze,Gama,phi0,Beta,Nzw,re0,constraint,mdlfilename);

%% 线化
% sys = XClinearize(op_point,mdlfilename);
% 线性化结果状态方程状态变量为：phi theta psi xe ye ze u   v   w   p   q   r  
% 线性化结果状态方程状态序号为：1    2    3   4  5  6  7   8   9   10  11  12
% 线性化结果输入操纵顺序为：[A0 A1 B1 Atr]

% 线性化结果状态方程状态变量为：u v w xe ye ze p q r phi theta psi  
% 线性化结果状态方程状态序号为：1 2 3 4  5  6  7 8 9 10  11    12
% 线性化结果输入操纵顺序为：[Da De Dr Thr]
%% 

%% 操稳全状态线性化模型,用于显示特征根
% [u w q theta v p r phi psi]
% A_Prim = sys.a([7,9,11,2,8,10,12,1,3],[7,9,11,2,8,10,12,1,3]);
% B_Prim = sys.b([7,9,11,2,8,10,12,1,3],[2,3,4,1]); %B_Prim = sys.b([7,8,11,2,9,10,12,1,3],[2,3,4,1]);其中8和9通道调换位置
% C_Prim = sys.c([4,5,6,7,8,9,10,11,12,19,20,22,23],[7,9,11,2,8,10,12,1,3]);
% D_Prim = sys.d([4,5,6,7,8,9,10,11,12,19,20,22,23],[2,3,4,1]);
% X0_Prim = zeros(9,1);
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
%
% Da          =  op_report.Input(1).u;
% De          =  op_report.Input(2).u;
% Dr          =  op_report.Input(3).u;
% Thr         =  op_report.Input(4).u;
iaoa        =  op_report.Output(19).y;
% aoa         =  iaoa*ir2d;
% ot = [Da;De;Dr;Thr;trim_prs;aoa];
%%
% Eig = eig(A_Prim);
% figure(1);
% plot(real(Eig), imag(Eig),'*');
% grid on
% xlabel('real')
% ylabel('imag')
%% 二次计算
Alpha   = iaoa;
u0      = Vt0*cos(Beta)*cos(Alpha);
v0      = Vt0*sin(Beta);
w0      = Vt0*cos(Beta)*sin(Alpha);
TrmLn.uvw0      = [u0;v0;w0];
TrmLn.xyz0      = [0;0;Ze];
TrmLn.pqr0      = [0;0;0];
TrmLn.euler0    = [phi0;theta0;0];
assignin('base','TrmLn', TrmLn);

%% 配平
[op_point,op_report,trim_prs] = XCTrim(Vt0,Ze,Gama,phi0,Beta,Nzw,re0,constraint,mdlfilename);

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
%
Da          =  op_report.Input(1).u;
De          =  op_report.Input(2).u;
Dr          =  op_report.Input(3).u;
Thr         =  op_report.Input(4).u;
iaoa        =  op_report.Output(19).y;
aoa         =  iaoa*ir2d;

ot(:,i-Vl+1) = [Da;De;Dr;Thr;trim_prs;aoa];

    
end
