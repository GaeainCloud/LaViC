function [Wout,distance]=glideV(H,H0,V,Vv,S,Pmax0,Pelec,sfc,eta,W)
%下滑段性能计算函数，采用定速下滑策略
Wout=W;
distance=0;
delta_h=10;
for iH=H:-delta_h:H0
    irho=CalDens(iH);
    CL=9.8*Wout/(0.5*irho*V^2*S);
    K=KCal(CL);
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


