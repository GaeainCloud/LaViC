function [ALF0,DE0,T0,u0,w0] = Func_TrimLong_Climb(V0,Theta_V,Nn)
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
%%%%%%%%                      配平点计算                  %%%%%%%%%
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
%Wang Chao
%2014.05.22

%% 数据初始化
global aero;
global mass;
% Mass       = evalin('base','Mass');
% g          = evalin('base','g');

Mass = mass.m;
g    = 9.81;

% 平衡条件方程组
    function F = myfun(x)
        F = [Func_AeroCoef_Cz(x(1),0,0,0,x(2),x(2)) +  CW*cosd(Theta_V+x(1))*Nn;
            Func_AeroCoef_Cx(x(1),0,0,0,x(2),x(2)) + x(3)/qbar/aero.SRef - CW*sind(Theta_V+x(1))*Nn;
            Func_AeroCoef_Cm(x(1),0,0,0,x(2),x(2));];
    end

rho  = 1.225;
      
        
%% fsolve法        
if (length(V0) == 1)
    qbar = 1/2*rho*V0^2;
    CW   = Mass*g/qbar/aero.SRef;

    x0 = [0 0 0];
    options=optimset('Display','off');
    x = fsolve(@myfun,x0,options);

    if (x(3)<0||x(1)<aero.CX_ALPHA_BASE.vx(1)||x(1)>8)
        ALF0 = NaN;
        DE0  = NaN;
        T0 = NaN;
        u0 = NaN;
        w0 = NaN;
    else
        ALF0 = x(1);
        DE0  = x(2);
        T0 = x(3);
        u0 = V0*cosd(ALF0);
        w0 = V0*sind(ALF0);
    end
else
    ALF0 = zeros(1,length(V0));
    DE0  = zeros(1,length(V0));
    T0   = zeros(1,length(V0));
    u0   = zeros(1,length(V0));
    w0   = zeros(1,length(V0));
    i4    = 1;
    for V = V0
        qbar = 1/2*rho*V^2;
%                 CT_Max = Thrust_Max*Num_T/qbar/AeroRef.S;
        CW   = Mass*g/qbar/aero.SRef;

        x0 = [0 0 0];
        options=optimset('Display','off');
        x = fsolve(@myfun,x0,options);

        if (x(3)<0||x(1)<aero.CX_ALPHA_BASE.vx(1)||x(1)>8)
            ALF0(i4) = NaN;
            DE0(i4)  = NaN;
            T0(i4) = NaN;
            u0(i4) = NaN;
            w0(i4) = NaN;
        else
            ALF0(i4) = x(1);
            DE0(i4)  = x(2);
            T0(i4) = x(3);
            u0(i4) = V*cosd(ALF0(i4));
            w0(i4) = V*sind(ALF0(i4));
        end
        i4 = i4+1;
    end
end
end

%需要改进：1、去掉V只有一个数的部分
%         2、修改fsolve对结果的判断方法，见Func_TrimSpecial
%         3、航迹倾角名称改为gamma
%         4、配平输入加入法向过载


















