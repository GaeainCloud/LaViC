function [EAS,R]=Turn(H,CLmax,W,S,Pmax0,Pelec,eta,phi)
%盘旋性能计算函数，phi为最大限制滚转角，EAS和R分别为当量空速数组和对应的盘旋半径
rho0 = CalDens(0);
rho = CalDens(H);
Vmin=sqrt(9.8*W/cosd(phi)/(0.5*rho*S*CLmax));
V1=Vmin;
V2=60;
V3=V2;
while V2-V1>0.01
    Vmax=(V1+V2)/2;
    CL=9.8*W/cosd(phi)/(0.5*rho*Vmax^2*S);
    K=KCal(CL);
    P=9.8*W/cosd(phi)/K*Vmax/eta;
    if P>(Power(Pmax0,H)-Pelec)*1000
        V2=Vmax;
    else
        V1=Vmax;
    end
    
    if abs(V3-Vmax)<=1
        V2=V3+5;
        V3=V2;
    end
end

EASmin=sqrt(rho*Vmin^2/rho0);
EASmax=sqrt(rho*Vmax^2/rho0);
EAS=ceil(EASmin):floor(EASmax);
V=sqrt(rho0*EAS.^2/rho);
R=V.^2/(9.8*tand(phi));
end



