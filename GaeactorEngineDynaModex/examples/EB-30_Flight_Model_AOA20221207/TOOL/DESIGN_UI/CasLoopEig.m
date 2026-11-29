function CasLoopEig(CrntPtNum)
%#############################函数功能说明#################################
% function CasLoopEig 求取增稳回路闭环特征根
%###############################输入说明###################################
% 调参设计点
%###############################输出说明###################################
% 纵向、横向解耦CAS回路闭环特征根
%###############################编辑信息###################################
%作者：谢瑞强 周文杰
%创建日期：2018年04月25日；
%修改日期：2017年05月10日；
%% ###############################程序正文#########################

global TrmLn globals cl_param
% 导入增益进行插值处理
cl_param   	= evalin('base', 'cl_param');

%%%%%%%%%%%%%%%%%%%%% 线性化模型的定义 %%%%%%%%%%%%%%%
% 线性化结果状态方程状态变量为：phi theta psi xe ye ze u   v   w   p   q   r  
% 线性化结果状态方程状态序号为：1    2    3   4  5  6  7   8   9   10  11  12
% 线性化结果输入操纵顺序为：[A0 A1 B1 Atr]
%% 求取纵横向闭环系统举证（暂且未考虑高低通滤波器的增益）
%% CAS_LON 
% 状态方程状态变量为：u w q theta；输入操纵顺序为：[B1 A0]；
% 根据CAS_PIT模块的控制律结构，推导主控制增益矩阵；
% 注意：因为模型线性化求取ＡＢＣＤ矩阵时，控制输入的单位是rad，所以控制增稳的控制量必须保证单位是rad；
Klon_CAS =[0, 0, -cl_param.gains.kq*12*globals.d2r, -cl_param.gains.kqI*12*globals.d2r;...
          0, -cl_param.gains.kVez*cl_param.gains.knZ*globals.d2r*1.6, 0, 0];
TrmLn.TAbar_cas_lon(:,:,CrntPtNum) = TrmLn.TA_cas_lon(:,:,CrntPtNum) - TrmLn.TB_cas_lon(:,:,CrntPtNum) * Klon_CAS;

%% CAS_LAT
% 状态方程状态变量为：v　p　r　phi　psi；输入操纵顺序为：[A1 Atr]；
% 主控制增益矩阵,忽略垂向加速度增益控制
Klat_CAS =[0, -cl_param.gains.kp*12*globals.d2r, 0,  -cl_param.gains.kpI*12*globals.d2r, 0;...
    0, 0, cl_param.gains.kr*15*globals.d2r, 0, cl_param.gains.krI*(1-cl_param.gains.kVcPsi)*15*globals.d2r];
TrmLn.TAbar_cas_lat(:,:,CrntPtNum) = TrmLn.TA_cas_lat(:,:,CrntPtNum) - TrmLn.TB_cas_lat(:,:,CrntPtNum) * Klat_CAS;

%% 求取特征根
TrmLn.Teig_CasLoop_lon(:,:,CrntPtNum)= eig(TrmLn.TAbar_cas_lon(:,:,CrntPtNum));
TrmLn.Teig_CasLoop_lat(:,:,CrntPtNum)= eig(TrmLn.TAbar_cas_lat(:,:,CrntPtNum));
%
assignin('base','TrmLn', TrmLn);
end