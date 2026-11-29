function [Wout,t_c,distance]=climbV(H0,H,V,S,Pmax0,Pelec,sfcTO,eta,W)
%爬升段性能计算函数，采用定速爬升策略
Wout=W;
t_c=0;
distance=0;
delta_h=10;
for iH=H0:delta_h:H;
    irho=CalDens(iH);
    CL=9.8*Wout/(0.5*irho*V^2*S);
    K=KCal(CL);
    Vvmax=(Power(Pmax0,iH)-Pelec)*(eta*0.9)*1000/(9.8*Wout)-V/K;
    dt=delta_h/Vvmax;
    dFuel=Power(Pmax0,iH)*sfcTO*dt/3600;
    t_c=t_c+dt;
    distance=distance+V*dt;
    Wout=Wout-dFuel;
end
end


