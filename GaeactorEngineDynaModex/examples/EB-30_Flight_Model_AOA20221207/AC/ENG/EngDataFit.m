function [BPwr_k,TSfc_k] =EngDataFit(VPwr_55,Sfc_55,Vthr1,Pwr_58,Sfc_58,Row,TiPwr,Vrpm0)
% VPwr_55       	= [31.6, 39.6, 48.2, 56.1, 62.1, 66.8, 69.9, 72.9];
% Sfc_55          = [314, 301, 292, 286, 284, 283, 284, 286];
N               = length(VPwr_55)+2;
VPwr_55_0      	= ones(1,N)*NaN;
VPwr_55_0       = [interp1(Vthr1(2:end-1),VPwr_55,20,'cubic'),VPwr_55,interp1(Vthr1(2:end-1),VPwr_55,115,'cubic')];
% Pwr_58         	= 84.5;
VPwr_58         = [VPwr_55_0(1:end-1).*(Pwr_58/VPwr_55_0(end)),Pwr_58];
VSfc_55_0       = ones(1,N)*NaN;
VSfc_55_0       = [interp1(Vthr1(2:end-1),Sfc_55,20,'cubic'),Sfc_55,interp1(Vthr1(2:end-1),Sfc_55,115,'cubic')];
% Sfc_58          = 310;
VSfc_58      	= [VSfc_55_0(1:end-1).*(Sfc_58/VSfc_55_0(end)),Sfc_58];

for(i=1:Row-1)
    TPwr2(i,:) 	= TiPwr(i,:).*VPwr_55_0;
    TSfc2(i,:)	= (abs(Vrpm0(i)-4500)*0.2/1000+0.8).*VSfc_55_0;
end

BPwr_k          = [TPwr2;VPwr_58];
TSfc_k          = [TSfc2;VSfc_58];