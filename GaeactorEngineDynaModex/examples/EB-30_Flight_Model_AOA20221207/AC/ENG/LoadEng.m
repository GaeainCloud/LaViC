%% ###############################函数申明#################################
% function LoadEng
%#############################函数功能说明#################################
% 加载发动机数据库
%###############################输入说明###################################
% 暂无
%###############################输出说明###################################
% 发动机参数信息
%###############################编辑信息###################################
%作者：薛松柏
%创建日期：2017年06月20日；
%修改日期：2017年06月20日；
%% ###########################输入检查及处理#################################
%无
%% ###############################程序正文##################################
% 加载机身气动数据
[eng_info] = ImportData( 'Eng_data.txt' );
%% 转速、高度、功率需求反计算油门需求
eng_info.Thr_rpm_alt_pwr.vx     = linspace(3,84.5,10);             % pwr
eng_info.Thr_rpm_alt_pwr.vy     = eng_info.Pwr_rpm_thr_alt.vx;      % rpm
eng_info.Thr_rpm_alt_pwr.vz     = eng_info.Pwr_rpm_thr_alt.vz;      % alt
for k=1:eng_info.Pwr_rpm_thr_alt.nz
    alt     = eng_info.Thr_rpm_alt_pwr.vz(k);
    for j=1:eng_info.Pwr_rpm_thr_alt.nx 
        rpm     = eng_info.Thr_rpm_alt_pwr.vy(j);
        for i=1:10
            pwr     = eng_info.Thr_rpm_alt_pwr.vx(i);
            eng_info.Thr_rpm_alt_pwr.data(i,j,k)   = InterpNormThr(rpm, alt, pwr,eng_info);
        end
    end
end
%% 补充发动机热模型参数，后续固化后可写入接口文件
% 发动机整体比热比J/(kg.C°)
eng_info.HeatCapRatio   = 4200;
% 发动机整体等价热质量,kg
eng_info.HeatMass       = 10;
% 发动机热机效率
eng_info.k_eff_eng      = 0.4;
% 发动机整机综合散热系数
eng_info.k_rada         = 1000;
% 滑油箱温度系数，由排温折合
eng_info.k_gear_temp	= 0.4;
% 滑油压力,MPa
eng_info.EngGearPres    = 0.6;
% 怠速转速，rpm
eng_info.rpm_idle       = 3600;
% 怠速功率输出，W
eng_info.pwr_idle       = 5000;
% 发动机状态初始化
% 当前状态
eng_info.State0         = 1;
% 当前燃油量
eng_info.FuelMass0      = 20;
%% ###########################输出检查及处理#################################
%无
assignin('base','eng_info', eng_info);
display('发动机参数数据库加载完成!');
%% ################################退出操作#################################
%无