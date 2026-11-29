%% 线化
sys = fLnrz(op_point,mdlfilename);
% 线性化结果状态方程状态变量为：u v w xe ye ze p q r phi theta psi  
% 线性化结果状态方程状态序号为：1 2 3 4  5  6  7 8 9 10  11    12
% 线性化结果输入操纵顺序为：[Da De Dr Thr]
%% 内回路纵向
% 状态：w q theta
% 输入：De Thr
% 输出：q theta alpha Ax Az
A_il_lon = sys.a([3 8 11],[3 8 11]);
B_il_lon = sys.b([3 8 11],[2 4]);
C_il_lon = sys.c([8 11 19 25 27],[3 8 11]);
D_il_lon = sys.d([8 11 19 25 27],[2 4]);
% x0_lon   = [];
[b a]    = ss2tf(A_il_lon,B_il_lon,C_il_lon,D_il_lon,1);
n        = ones(6,length(a))*NaN;
n(1:4,:) = b([1,2,3,5],:);
n(6,:)   = a;
[b a]    = ss2tf(A_il_lon,B_il_lon,C_il_lon,D_il_lon,2);
n(5,:)   = b(4,:);
%% 内回路横航向
% 状态：v p r phi
% 输入：Da Dr
% 输出：p r phi beta Ay
A_il_lat = sys.a([2 7 9 10],[2 7 9 10]);
B_il_lat = sys.b([2 7 9 10],[1 3]);
C_il_lat = sys.c([7 9 10 20 26],[2 7 9 10]);
D_il_lat = sys.d([7 9 10 20 26],[1 3]);
% x0_lat   = [];
[b a]    = ss2tf(A_il_lat,B_il_lat,C_il_lat,D_il_lat,1);
t        = ones(6,length(a))*NaN;
t(1:2,:) = b([1,3],:);
t(6,:)   = a;
[b a]    = ss2tf(A_il_lat,B_il_lat,C_il_lat,D_il_lat,2);
t(3:5,:) = b([2,4,5],:);

