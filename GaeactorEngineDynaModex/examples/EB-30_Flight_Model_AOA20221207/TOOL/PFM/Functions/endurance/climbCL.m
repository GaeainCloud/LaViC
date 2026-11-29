function [Wout,t_c,distance]=climbCL(H0,H,CL,S,Pmax0,Pelec,sfcTO,eta,W)
%爬升段性能计算函数，采用定攻角爬升策略
Wout=W;
t_c=0;
distance=0;
delta_h=10;
K=KCal(CL);
for iH=H0:delta_h:H;
    irho=CalDens(iH);
    V=sqrt(9.8*Wout/(0.5*irho*S*CL));
    Vvmax=(Power(Pmax0,iH)-Pelec)*(eta*0.9)*1000/(9.8*Wout)-V/K;
    dt=delta_h/Vvmax;
    dFuel=Power(Pmax0,iH)*sfcTO*dt/3600;
    t_c=t_c+dt;
    distance=distance+V*dt;
    Wout=Wout-dFuel;
end
end


