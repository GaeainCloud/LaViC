function [VMIN,VMAX]=FlightEnvelope(Hlim,CLmax,W,S,Pmax0,Pelec,eta)
%飞行包线计算函数，Hlim为海拔高度数组，VMIN和VMAX为不同海拔高度下对应的最小和最大平飞速度
n = length(Hlim);
VMIN = zeros(n,1);
VMAX = zeros(n,1);
for i=1:length(Hlim)
    irho=CalDens(Hlim(i));
    Vmin=sqrt(9.8*W/(0.5*irho*S*CLmax));
    VMIN(i) = Vmin;
    V1=Vmin;
    V2=50;
    V3=V2;
    while V2-V1>0.01
        Vmax=(V1+V2)/2;
        CL=9.8*W/(0.5*irho*Vmax^2*S);
        K=KCal(CL);
        P=9.8*W/K*Vmax/eta;
        if P>(Power(Pmax0,Hlim(i))-Pelec)*1000
            V2=Vmax;
        else
            V1=Vmax;
        end
        
        if abs(V3-Vmax)<=1
            V2=V3+5;
            V3=V2;
        end
    end
    VMAX(i) = Vmax;
end
end


