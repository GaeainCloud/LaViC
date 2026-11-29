function [profile,TAS,P0,P9]=cruiseCLH(H0,H,EAS,Vv,S,Pmax0,Pelec,sfc,sfcTO,eta,W0,Wfuel,C_f)
%续航性能计算函数，定高定攻角巡航模式。P0和P9分别为满油和空油状态的巡航轴功率
rho0 = CalDens(0);
rho = CalDens(H);
CL = 9.8*W0/(0.5*rho0*EAS^2*S);
K = KCal(CL);
[W,t_c,distance]=climbCL(H0,H,CL,S,Pmax0,Pelec,sfcTO,eta,W0);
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
    distance=distance2;
    TAS=[];
    for i=0:t/delta_t
        V=sqrt(9.8*W/(0.5*rho*S*CL));
        P=9.8*W/K*V/eta/1000;
        dFuel=(P+Pelec)*delta_t*sfc;
        distance=distance+V*delta_t*3600;
        W=W-dFuel;
        [TAS]=[TAS,V];
    end
    distance3=distance;
    [Wout,distance]=glideCL(H,H0,CL,Vv,S,Pmax0,Pelec,sfc,eta,W);
    distance4=distance3+distance;
    W=Wout;
    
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

V=sqrt(9.8*W0/(0.5*rho*S*CL));
P0=9.8*W0/K*V/eta;
V=sqrt(9.8*(W0-Wfuel)/(0.5*rho*S*CL));
P9=9.8*(W0-Wfuel)/K*V/eta;
end

