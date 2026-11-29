function [V,EAS,Vv]=Glide(Hlim,VMIN,VMAX,H,S,W)
%下滑计算函数，Hlim为海拔高度数组，VMIN和VMAX为不同海拔高度下对应的最小和最大平飞速度
rho0 = CalDens(0);
rho = CalDens(H);
num=find(Hlim==H,1);
EASmin=sqrt(rho*VMIN(num)^2/rho0);
EASmax=VMAX(1);
EAS=round(EASmin):round(EASmax);
V=sqrt(rho0*EAS.^2/rho);
CL=9.8*W./(0.5*rho*V.^2*S);
K=KCal(CL);
Vv=V./K;
end
