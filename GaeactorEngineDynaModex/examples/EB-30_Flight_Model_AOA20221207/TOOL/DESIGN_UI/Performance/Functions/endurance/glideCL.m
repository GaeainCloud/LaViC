function [Wout,distance]=glideCL(H,H0,CL,Vv,S,Pmax0,Pelec,sfc,eta,W)
%下滑段性能计算函数，采用定攻角下滑策略
Wout=W;
distance=0;
delta_h=10;
K=KCal(CL);
for iH=H:-delta_h:H0
    irho=CalDens(iH);
    V=sqrt(9.8*Wout/(0.5*irho*S*CL));
    P=9.8*Wout*(V/K-Vv);
    P=P/eta/1000+Pelec;
    [~,Pmin]=Power(Pmax0,iH);
    if P<Pmin
        P=Pmin;
    end
    dFuel=P*delta_h/Vv/3600*sfc;
    distance=distance+V*delta_h/Vv;
    Wout=Wout-dFuel;
end
end


