% 作者：黄思策
% 创建日期：2021/08/26
% 修改日期：2021/09/06
%% ============函数功能==============

% 初始化性能计算GUI运行环境

% =======================================

%% 配置文件路径

% addpath(genpath(cd));


%% 加载数据

global fixero_info mass_info eng_info;

% fixero_info = ImportData( 'Aero_data.txt' );
% mass_info   = ImportData( 'Mass_data.txt' );
% eng_info    = ImportData( 'Eng_data.txt' );

global Parameters;

% 飞机基本参数加载
Parameters.m0 = mass_info.mass0;                                    % 飞机空机质量（带载荷）
Parameters.fuel_max = eng_info.fuel_max;                            % 最大燃油质量
Parameters.fuel_min = eng_info.fuel_min;                            % 最小燃油质量
Parameters.fuel = 1.0 * Parameters.fuel_max;
Parameters.m = Parameters.m0 + Parameters.fuel;                     % 当前飞机重量

Parameters.Ixx = mass_info.Ixx;                                     % 转动惯量
Parameters.Iyy = mass_info.Iyy;
Parameters.Izz = mass_info.Izz;

Parameters.SRef = fixero_info.SRef;                                 % 参考面积
Parameters.LRef = fixero_info.LRef;                                 % 参考弦长
Parameters.BRef = fixero_info.BRef;                                 % 参考翼展
Parameters.CL_max = fixero_info.CL_max;                             % 最大可用升力系数
  
Parameters.power_f_max = eng_info.power_f_max;                      % 发动机最大输出功率,kw
Parameters.rotor_efficiency = eng_info.rotor_efficiency;          % 螺旋桨效率
Parameters.power_e_load = eng_info.power_e_load;                    % 发电效率,w

% 气动数据加载
Parameters.alpha = fixero_info.CL_ALPHA.vx;

Parameters.CL    = fixero_info.CL_ALPHA.data;    % 升力系数
Parameters.CD    = fixero_info.CD_ALPHA.data;    % 阻力系数

% 续航参数（油动）
Parameters.sfc = eng_info.sfc;                      % 巡航耗油率
Parameters.sfcTO = eng_info.sfcTO;                  % 大车耗油率
Parameters.Cf = eng_info.Cf;                        % 可用燃油率

%%
assignin('base','Parameters',Parameters);
disp('性能计算GUI运行环境配置完成...');