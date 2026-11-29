function [K]=KCal(CL_t)
%升阻比计算函数，CLs为失速升力系数，CLmax为最大可用升力系数

global fixero_info

alphalist = fixero_info.CL_ALPHA.vx;

CLlist    = fixero_info.CL_ALPHA.data;    % 升力系数
CDlist    = fixero_info.CD_ALPHA.data;    % 阻力系数

CDlist = CDlist + 0.0205;  %阻力修正，加入CD0增量

% CLs = max(CLlist);
% CLmax = CLs/1.2^2;            %定义最小平飞速度为失速速度的1.2倍

CD_t = interp1(CLlist,CDlist,CL_t,'linear','extrap');
K=CL_t./CD_t;
end




