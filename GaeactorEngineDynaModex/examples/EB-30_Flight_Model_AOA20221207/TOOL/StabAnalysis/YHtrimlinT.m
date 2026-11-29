r2d = 180/pi;
Va  = 16; % 当量空速
Alt = 0;  % 海拔高度

Ze  = - Alt;
Vc = Va;
Vt0 = Vc2Vat(Alt, Vc); 
phi0    = 0/r2d;
theta0  = 0/r2d;
Gama    = 0/r2d; 
Alpha   = 0.0;
Beta    = 0/r2d;
Nzw     = 1;
re0   	= 0/r2d;
u0      = Vt0*cos(Beta)*cos(Alpha);
v0      = Vt0*sin(Beta);
w0      = Vt0*cos(Beta)*sin(Alpha);
constraint      = 1;

TrmLn.uvw0      = [u0;v0;w0];
TrmLn.xyz0      = [0;0;Ze];
TrmLn.pqr0      = [0;0;0];
TrmLn.euler0    = [phi0;theta0;0];
assignin('base','TrmLn', TrmLn);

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
% 选择直升机输入操纵为：[Da De Dr]
% 选择直升机耦合内回路观测为：[p q r w u v Vez],aeZ用微分洗出得到
A_cas   = sys.a([7,8,9,3,1,2,11,10,12],[7,8,9,3,1,2,11,10,12]); %9*9
B_cas   = sys.b([7,8,9,3,1,2,11,10,12],[1,2,3]); %9*3
C_cas   = sys.c([7,8,9,6,4,5,15,11,10,12],[7,8,9,3,1,2,11,10,12]); %10*9
D_cas   = sys.d([7,8,9,6,4,5,15,11,10,12],[1,2,3]); %10*3
X0_cas  = zeros(9,1);
%% 纵向AP回路线性化模型
% 选择纵向AP回路状态为：[w q theta]
% 选择纵向AP回路操纵为：[De Thr]
% 选择纵向AP回路输出为：[w q theta]
A_cas_lon   = sys.a([3,8,11],[3,8,11]);
B_cas_lon   = sys.b([3,8,11],[2,4]);
C_cas_lon   = sys.c([6,8,11],[3,8,11]);
D_cas_lon   = sys.d([6,8,11],[2,4]);
X0_cas_lon  = zeros(3,1);

A_lon   = sys.a([1,3,8,11],[1,3,8,11]);
B_lon   = sys.b([1,3,8,11],[2,4]);
C_lon   = sys.c([6,8,11],[1,3,8,11]);
D_lon   = sys.d([6,8,11],[2,4]);
X0_lon  = zeros(4,1);
%% 横航向AP回路线性化模型
% 选择横航向AP回路状态为：[v p r phi]
% 选择横航向AP回路操纵为：[Da Dr]
% 选择横航向AP回路观测为：[p r phi psi beta],aeY用微分洗出得到
A_lat   = sys.a([2,7,9,10],[2,7,9,10]);
B_lat   = sys.b([2,7,9,10],[1,3]);
C_lat   = sys.c([7,9,10,12],[2,7,9,10]);
D_lat   = sys.d([7,9,10,12],[1,3]);
X0_lat  = zeros(4,1);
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
alf0  = op_report.Outputs(19).y;
beta0  	= op_report.Outputs(20).y;
qcops0  = op_report.Outputs(25).y;
Vc0     =340*sqrt(5.*((qcops0+1.)^(2./7)-1.));
%Frotor = op_report.Outputs(29).y;
%%
Da          =  op_report.Input(1).u * r2d;
De          =  op_report.Input(2).u * r2d;
Dr          =  op_report.Input(3).u * r2d;
Thr         =  op_report.Input(4).u;
%% 频域分析        
% Cas回路
[num_cas,den_cas]=ss2tf(A_cas,B_cas,C_cas,D_cas,2);
delta_e2q_cas = tf(num_cas(2,:),den_cas);

[num_cas_lon,den_cas_lon]=ss2tf(A_cas_lon,B_cas_lon,C_cas_lon,D_cas_lon,1);
delta_e2q_cas_lon = tf(num_cas_lon(2,:),den_cas_lon);

[num_lon,den_lon]=ss2tf(A_lon,B_lon,C_lon,D_lon,1);
delta_e2q_lon = tf(num_lon(3,:),den_lon);

[num_lon,den_lon]=ss2tf(A_lon,B_lon,C_lon,D_lon,1);
delta_e2u_lon = tf(num_lon(1,:),den_lon);

[num_cas,den_cas]=ss2tf(A_cas,B_cas,C_cas,D_cas,1);
delta_a2p_cas = tf(num_cas(1,:),den_cas);

[num_cas,den_cas]=ss2tf(A_cas,B_cas,C_cas,D_cas,3);
delta_r2r_cas = tf(num_cas(3,:),den_cas);

figure(1)
bode(delta_e2q_cas)
hold on
bode(delta_e2q_cas_lon)
bode(tf(-[8.177 84.78],[1 15.03 56.66]))

figure(2)
bode(delta_e2q_lon)
hold on
bode(delta_e2q_cas_lon)
bode(tf(-[8.177 84.78],[1 15.03 56.66]))

figure(3)
bode(delta_a2p_cas)
hold on
bode(tf(-4.654,[1 28.02]))

figure(4)
bode(delta_r2r_cas)
hold on
bode(tf([-4.654 -0.4105],[1 1.825 2.927]))

%% 
syms wn xi s
eigValue = eig(A_lon);
G = C_lon*inv((s*[1 0 0 0;0 1 0 0;0 0 1 0;0 0 0 1]-A_lon))*B_lon;
[xi, wn] = solve(-wn*xi==real(eigValue(3)),wn*sqrt(1-xi^2)==imag(eigValue(3)),'wn','xi');