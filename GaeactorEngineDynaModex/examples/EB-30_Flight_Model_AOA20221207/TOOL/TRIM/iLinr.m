%% 线化
sys = fLinr(op_point,mdlfilename);
% 线性化结果状态方程状态变量为：u v w xe ye ze p q r phi theta psi  
% 线性化结果状态方程状态序号为：1 2 3 4  5  6  7 8 9 10  11    12
% 线性化结果输入操纵顺序为：[Da De Dr Thr]
%% 纵向
% 状态：u w q theta [1 3 8 11]
% 输入：De Thr [2 4]
% 输出：q theta alpha Az Ax [8 11 19 27 25]
% A_il_lon = sys.a([1 3 8 11],[1 3 8 11]);
% B_il_lon = sys.b([1 3 8 11],[2 4]);
% C_il_lon = sys.c([8 11 19 27 25],[1 3 8 11]);
% D_il_lon = sys.d([8 11 19 27 25],[2 4]);

%   yhy0608
% %% 纵向AP回路线性化模型
% % 选择纵向AP回路状态为：[u w q theta][1,3,8,11]
% % 选择纵向AP回路操纵为：[De Thr]
% % 输出：[v w q theta] [4,6,8,11]
% A_il_lon   = sys.a([1,3,8,11],[1,3,8,11]);
% B_il_lon   = sys.b([1,3,8,11],[2]);
% C_il_lon   = sys.c([4,6,8,11],[1,3,8,11]);
% D_il_lon   = sys.d([4,6,8,11],[2]);



% 状态：w q theta [3 8 11]
% 输入：De [2]
% 输出：q theta alpha Az Ax[8 11 19 27 25]
A_il_lon = sys.a([3 8 11],[3 8 11]);
B_il_lon = sys.b([3 8 11],[2]);
C_il_lon = sys.c([8 11 19 27 25],[3 8 11]);
D_il_lon = sys.d([8 11 19 27 25],[2]);
[b,a]    = ss2tf(A_il_lon,B_il_lon,C_il_lon,D_il_lon);
n        = ones(6,length(a))*NaN;
n(1,:) = b(1,:);
n(6,:)   = a;
%% 横航向
% 状态：v p r phi [2 7 9 10]
% 输入：Dr Thr[3 4]
% 输出：p phi r beta[7 10 9 20]
A_il_lat = sys.a([2 7 9 10],[2 7 9 10]);
B_il_lat = sys.b([2 7 9 10],[3 4]);
C_il_lat = sys.c([7 10 9 20],[2 7 9 10]);
D_il_lat = sys.d([7 10 9 20],[3 4]);
[b,a]    = ss2tf(A_il_lat,B_il_lat,C_il_lat,D_il_lat,1);
% t        = ones(6,length(a))*NaN;
t        = zeros(6,length(a));
t(1,:) = b(1,:);
t(2,:)   = a;
t(5,:) = b(3,:);
t(6,:) = a;


% 状态：v p  phi [2 7  10]
% 输入：Da [1]
% 输出：p phi  beta[7 10  20]
A_il_lat = sys.a([2 7  10],[2 7 10]);
B_il_lat = sys.b([2 7  10],[1]);
C_il_lat = sys.c([7 10  20],[2 7 10]);
D_il_lat = sys.d([7 10  20],[1]);
[b,a]    = ss2tf(A_il_lat,B_il_lat,C_il_lat,D_il_lat);
t(3,1:4) = b(1,:);
t(4,1:4) = a;
n(2,:) = b(2,:);
n(3,:) = a;


% 状态：v r psi [2 9 12]
% 输入：Dr Thr [3 4]
% 输出：r psi beta[9 12 20]
A_il_lat = sys.a([2 9 12],[2 9 12]);
B_il_lat = sys.b([2 9 12],[3 4]);
C_il_lat = sys.c([9 12 20],[2 9 12]);
D_il_lat = sys.d([9 12 20],[3 4]);
[b,a]    = ss2tf(A_il_lat,B_il_lat,C_il_lat,D_il_lat,1);
% t(5,1:4) = b(1,:);
% t(6,1:4) = a;

clear b a;
clear A_il_lon B_il_lon C_il_lon D_il_lon;
clear A_il_lat B_il_lat C_il_lat D_il_lat;
