function [V,EAS,Vv]=Climb(Hlim,VMIN,VMAX,H,S,Pmax0,Pelec,eta,W)
%爬升计算函数，Hlim为海拔高度数组，VMIN和VMAX为不同海拔高度下对应的最小和最大平飞速度
rho0 = CalDens(0);
rho = CalDens(H);
num=find(Hlim==H,1);
EASmin=sqrt(rho*VMIN(num)^2/rho0);
EASmax=sqrt(rho*VMAX(num)^2/rho0);
EAS=round(EASmin):round(EASmax);
V=sqrt(rho0*EAS.^2/rho);
CL=9.8*W./(0.5*rho*V.^2*S);
K=KCal(CL);
Vv=(Power(Pmax0,H)-Pelec)*(eta*0.9)*1000/(9.8*W)-V./K;
Vv(Vv<0)=0;
end
