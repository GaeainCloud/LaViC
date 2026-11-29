function [time,Distance,height]=GlideDistTime(H,EAS,W,S)
%下滑迫降计算函数，H为起始高度，time、Distance和height分别为下滑时间、滑翔距离和海拔高度数组
rho0 = CalDens(0);
CL=9.8*W/(0.5*rho0*EAS^2*S);
K=KCal(CL);
delta_h=10;
time=[];
Distance=[];
t=0;
distance=0;
height=H:-10*delta_h:0;
for iH=H:-delta_h:0
    irho=CalDens(iH);
    V=sqrt(9.8*W/(0.5*irho*S*CL));
    Vv=V/K;
    t=t+delta_h/Vv;
    distance=distance+V*delta_h/Vv;
    if find(height==iH)
        [time]=[time,t];
        [Distance]=[Distance,distance];
    end
end
time(1)=0;
Distance(1)=0;
time=time/3600;
Distance=Distance/1000;
end


