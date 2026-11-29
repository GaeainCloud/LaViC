function [Pmax,Pmin]=Power(Pmax0,H)
%发动机高度特性函数，输入值Pmax0为海平面最大持续功率
rho0=CalDens(0);
rho=CalDens(H);
ratio=rho/rho0;
Pmax=Pmax0*(ratio-0.117)/0.883;
Pmin=0.1*Pmax;
end