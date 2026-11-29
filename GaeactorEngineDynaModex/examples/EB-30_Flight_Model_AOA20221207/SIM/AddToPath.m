%% ###############################函数申明#################################
% function AddToPath
%#############################函数功能说明#################################
% 在MATLAB工作路径上增加ARCTURUS工作所需路径
% 包括仿真控制、性能分析、操稳评估、非线性仿真、测试及各系统子路径
%###############################输入说明###################################
% 暂无
%###############################输出说明###################################
% 各种功能所需配置
%###############################编辑信息###################################
%作者：薛松柏
%创建日期：2017年06月17日；
%修改日期：2017年06月17日；
%% ###########################输入检查及处理#################################
%无
%% ###############################程序正文##################################
% 获取当前路径
current_path    = cd;
file_path = current_path;
file_path(end-3:end) = [];

addpath(current_path);
addpath([file_path,'/SIM/BUS']);
addpath([file_path,'/SIM/LoadTargetLLA']);
addpath([file_path,'/SIM/LoadHomeLLA']);

addpath([file_path,'/LIB']);

addpath([file_path,'/GNC']);
addpath([file_path,'/GNC/CODE']);
addpath([file_path,'/GNC/CODE/MAT']);
addpath([file_path,'/GNC/CODE/MAT/CL_CODE']);
addpath([file_path,'/GNC/CODE/MAT/VMC_CODE']);

addpath([file_path,'/AC']);
addpath([file_path,'/AC/ACT']);
addpath([file_path,'/AC/ACT/DAT']);
addpath([file_path,'/AC/AERO']);
addpath([file_path,'/AC/AERO/DAT']);
addpath([file_path,'/AC/ROTOR']);
addpath([file_path,'/AC/ROTOR/DAT']);
addpath([file_path,'/AC/ENG']);
addpath([file_path,'/AC/ENG/DAT']);
addpath([file_path,'/AC/MASS']);
addpath([file_path,'/AC/MASS/DAT']);
addpath([file_path,'/AC/ENV']);
addpath([file_path,'/AC/ENV/DAT']);
addpath([file_path,'/AC/NAV']);
addpath([file_path,'/AC/NAV/DAT']);
addpath([file_path,'/AC/CONFIG']);
addpath([file_path,'/AC/CONFIG/DAT']);
addpath([file_path,'/AC/GND']);
addpath([file_path,'/AC/GND/DAT']);
addpath([file_path,'/AC/MSSL']);
addpath([file_path,'/AC/MSSL/DAT']);
addpath([file_path,'/AC/EO']);
addpath([file_path,'/AC/EO/DAT']);
addpath([file_path,'/AC/SENS/DAT']);
addpath([file_path,'/AC/SENS']);
addpath([file_path,'/AC/ROCKET']);
addpath([file_path,'/AC/ROCKET/DAT']);
addpath([file_path,'/AC/BUS']);

addpath([file_path,'/TOOL']);
addpath([file_path,'/TOOL/rass']);
addpath([file_path,'/TOOL/rass/rass']);
addpath([file_path,'/TOOL/SERIAL_MODEL']);
addpath([file_path,'/TOOL/PFM']);
addpath([file_path,'/TOOL/TRIM']);
addpath([file_path,'/TOOL/TRIM/DAT']);
addpath([file_path,'/TOOL/DESIGN_UI']);
% addpath([file_path,'/TOOL/PwrRevised']);
addpath([file_path,'/TOOL/SteerFitted']);
addpath([file_path,'/TOOL/StabAnalsis']);
addpath([file_path,'/TOOL/UDP_MODEL']);

clear current_path
assignin('base','file_path',file_path)
%% ###########################输出检查及处理#################################
%无
display('**********************************************************');
display('平台路径配置完成!');
display('**********************************************************');
%% ################################退出操作#################################
%无
