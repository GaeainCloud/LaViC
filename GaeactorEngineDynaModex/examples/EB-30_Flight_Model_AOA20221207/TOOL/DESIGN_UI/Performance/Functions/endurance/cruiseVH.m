function [profile,P0,P9]=cruiseVH(H0,H,EAS,Vv,S,Pmax0,Pelec,sfc,sfcTO,eta,W0,Wfuel,C_f)
%续航性能计算函数，定高定速巡航模式。P0和P9分别为满油和空油状态的巡航轴功率
rho0 = CalDens(0);
rho = CalDens(H);
V = sqrt(rho0*EAS^2/rho);
[W,t_c,distance] = climbV(H0,H,V,S,Pmax0,Pelec,sfcTO,eta,W0);
distance2=distance;
time2=t_c/3600;

W1=W;
delta_t=0.01;   %单位小时
t1=0;
t2=20;
t3=t2;
while t2-t1>0.001
    t=(t1+t2)/2;
    W=W1;
    for i=0:t/delta_t
        CL=9.8*W/(0.5*rho*V^2*S);
        K=KCal(CL);
        P=9.8*W/K*V/eta/1000;
        dFuel=(P+Pelec)*delta_t*sfc;
        W=W-dFuel;
    end
    distance3=distance2+V*t*3600;
    
    [Wout,distance]=glideV(H,H0,V,Vv,S,Pmax0,Pelec,sfc,eta,W);
    W=Wout;
    distance4=distance3+distance;
    
    fc=(W0-W)/C_f;
    if fc<Wfuel
        t1=t;
    else
        t2=t;
    end
    
    if abs(t-t3)<=1
        t2=t3+5;
        t3=t2;
    end

end

distance2=distance2/1000;
distance3=distance3/1000;
distance4=distance4/1000;
time3=time2+t;
time4=time3+(H-H0)/Vv/3600;

profile=[0         H0 0
         distance2 H  time2
         distance3 H  time3
         distance4 H0 time4];

CL0=9.8*W0/(0.5*rho*V^2*S);
K0=KCal(CL0);
P0=9.8*W0/K0*V/eta;
CL9=9.8*(W0-Wfuel)/(0.5*rho*V^2*S);
K9=KCal(CL9);
P9=9.8*(W0-Wfuel)/K9*V/eta; 
end

