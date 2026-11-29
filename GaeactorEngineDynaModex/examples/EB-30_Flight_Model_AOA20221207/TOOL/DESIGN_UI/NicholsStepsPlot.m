function NicholsStepsPlot(mdlname,Outputs,NicholsAxes,StepsAxes,PLotStye)
warning off;
persistent isfirst_in LA1 LA2 phi1 
if(isempty(isfirst_in))
% 画2.3db的圆,m=magnitude of closed loop
    Lm      = 2.3; 
    m       = 10^(Lm/20);
    phi1    = -999:1:1000;
    phi     = phi1*pi/180;
    LA1     = NaN(1,2000);
    LA2     = NaN(1,2000);
    for i=1:2000
        delt        = sqrt((cos(phi(i))^2+m^(-2)-1));
        if delt>0
            A1      = (cos(phi(i))- delt)/(m^(-2)-1);
            A2      = (cos(phi(i))+ delt)/(m^(-2)-1);
            if A1>=0
                LA1(i) 	= 20*log10(A1);
            end
            if A2>=0
                LA2(i) 	= 20*log10(A2);
            end
        end
    end
    isfirst_in  = 0;
end
% set the control loop on
TagSwitch      = 0;    
assignin('base','TagSwitch',TagSwitch);
set(gcf,'CurrentAxes',NicholsAxes);
% linearize the model
[A,B,C,D]       = linmod(mdlname);
Model_sys       = ss(A,B,C,D);

% assignin('base','Model_sys',Model_sys);
% stable analysis


[Gm,Pm,Wg,Wp]   = margin(Model_sys(1,1));


% plot the nichols bode
% axes(NicholsAxes);
% cla;
if PLotStye==0
    nichols(NicholsAxes,Model_sys(1,1),{0.01, 10000});
    grid on
    hold on;
 	plot(phi1,LA1,'.r');
    plot(phi1,LA2,'.r');
    hold off;
elseif PLotStye==1
    bode(NicholsAxes,Model_sys(1,1),{0.01, 10000});
    grid on
else
   error('no such mode is surported');
    % rlocus(NicholsAxes,Model_sys(1,1));grid on
end
% nichols(NicholsAxes,Model_sys,{0.01, 100});grid on
title(['\fontsize{8}\bf','Gm=',num2str(20*log10(Gm)),'dB',...
    '(w=',num2str(Wg),'rad)','  ',' Pm=',num2str(Pm),'deg',...
    '(w=',num2str(Wp),'rad)']);
%% set the control loop off 时域仿真
TagSwitch      = 1;
assignin('base','TagSwitch',TagSwitch);
% simulation
sim(mdlname);
% 根据不同的Loop绘制时域曲线
N   = length(Outputs);
if(N>length(StepsAxes))
    error(['输出数量超限，最大为',num2str(N)]);
end
% DrawVars = evalin('base', 'DrawVars');
% DrawVars(abs(DrawVars)<1e-2)=0;
for i=1:N-2
%     set(gcf,'CurrentAxes',StepsAxes{i});
    axes(StepsAxes{i});
    CurrAxes(i) = StepsAxes{i};
    cla;
    plot(tout,DrawVars(:,i),'b');
    axis auto;
    xlabel(Outputs{i});
    grid on;    
end
% 多个图形同步X缩放；
linkaxes(CurrAxes,'x');
