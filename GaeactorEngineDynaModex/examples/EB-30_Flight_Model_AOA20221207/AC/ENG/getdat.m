clear all
Vrpm0   = [2500 3000 3500 4000 4500 5000 5500];
Row     = length(Vrpm0);
Vthr0   = [20 30 40 50 60 70 80 90 100];
Colum  	= length(Vthr0);

TTor    = [59.75 70.08 75.97 77.2 77.3 77.45 78.4 78.72 79.42;
        54.94 64.9 72.76 77.9 85.37 84.69 86.67 86.75 87.12;
        49.55 60.49 70.52 79.51 86.67 90.74 93.17 94.86 99.59;
        45.64 54.69 69.51 71.15 80.37 85.23 88.89 95.19 100.08;
        40.86 53.99 69.05 80.74 88.19 89.92 95.43 97.37 106.01;
        36.46 50.91 63.7 74.69 82.1 90.33 98.15 101.07 106.83;
        32.63 46.54 58.31 67.98 78.11 86.26 91.4 99.47 104.59 ;];

TTor_115 	= ones(Row,Colum+1)*NaN;
for(i=1:Row)   
	TTor_115(i,1:end-1)     = TTor(i,:);
    TTor_115(i,end)         = interp1(Vthr0,TTor(i,:),115,'cubic');
end

TPwr    = ones(size(TTor_115))*NaN;
for(i=1:Row)
%     TTor(i,:)=TTor(i,:)./TTor(end,:);
    TPwr(i,:)=TTor_115(i,:)*Vrpm0(i)*2*pi/60*0.001;
end
% 获取相对系数
TiPwr    = ones(size(TPwr))*NaN;
for(i=1:Row)
    TiPwr(i,:)=TPwr(i,:)./TPwr(end,:);
end
%%
Valt        = [0,1000,2000,3000,4000,5000,6000,7000,8000];
N_alt       = length(Valt);
Vrpm1       = [2500 3000 3500 4000 4500 5000 5500 5800];
Row         = length(Vrpm1);
Vthr1       = [20 30 40 50 60 70 80 90 100 115];
Colum       = length(Vthr1);

TPwr1     	= ones(Row,Colum)*NaN;
BPwr    	= ones(Row,Colum,N_alt)*NaN;
BSfc      	= ones(Row,Colum,N_alt)*NaN;



%% 按照等比例原则生成其余转速功率
VPwr_55       	= [31.6, 39.6, 48.2, 56.1, 62.1, 66.8, 69.9, 72.9];
Sfc_55          = [314, 301, 292, 286, 284, 283, 284, 286];
Pwr_58         	= 84.5;
Sfc_58         	= 310;
% N               = length(VPwr_55)+2;
% VPwr_55_0      	= ones(1,N)*NaN;
% VPwr_55_0       = [interp1(Vthr1(2:end-1),VPwr_55,20,'cubic'),VPwr_55,interp1(Vthr1(2:end-1),VPwr_55,115,'cubic')];
% Pwr_58         	= 84.5;
% VPwr_58         = [VPwr_55_0(1:end-1).*(X/VPwr_55_0(end)),X];
% VSfc_55_0       = ones(1,N)*NaN;
% VSfc_55_0       = [interp1(Vthr1(2:end-1),Sfc_55,20,'cubic'),Sfc_55,interp1(Vthr1(2:end-1),Sfc_55,115,'cubic')];
% Sfc_58         	= 310;
% VSfc_58         = [VSfc_55_0(1:end-1).*(X/VSfc_55_0(end)),X];
% 
% for(i=1:Row-1)
%     TPwr2(i,:) 	= TiPwr(i,:).*VPwr_55_0;
%     TSfc2(i,:)	= (abs(Vrpm0(i)-4500)*0.2/1000+0.8).*VSfc_55_0;
% end
[BPwr(:,:,1),BSfc(:,:,1)] =EngDataFit(VPwr_55,Sfc_55,Vthr1,Pwr_58,Sfc_58,Row,TiPwr,Vrpm0);
%% 按照等比例原则生成其余转速功率
VPwr_55         = [30.0,37.6,45.7,53.2,59.0,64.6,68.7,72.6];
Sfc_55          = [312,299,290,285,282,283,284,287];
Pwr_58         	= 84.5;
Sfc_58         	= 310;
[BPwr(:,:,2),BSfc(:,:,2)] =EngDataFit(VPwr_55,Sfc_55,Vthr1,Pwr_58,Sfc_58,Row,TiPwr,Vrpm0);
%% 按照等比例原则生成其余转速功率
VPwr_55         = [28.4,35.7,43.4,50.5,56.1,62.4,67.4,72.3];
Sfc_55          = [310,298,289,283,281,282,284,287];
Pwr_58         	= 84.5;
Sfc_58         	= 310;
[BPwr(:,:,3),BSfc(:,:,3)] =EngDataFit(VPwr_55,Sfc_55,Vthr1,Pwr_58,Sfc_58,Row,TiPwr,Vrpm0);
%% 按照等比例原则生成其余转速功率
VPwr_55         = [27.0,33.9,41.2,48.0,53.4,60.4,66.2,71.8];
Sfc_55          = [309,296,288,282,280,282,285,288];
Pwr_58         	= 84.5;
Sfc_58         	= 310;
[BPwr(:,:,4),BSfc(:,:,4)] =EngDataFit(VPwr_55,Sfc_55,Vthr1,Pwr_58,Sfc_58,Row,TiPwr,Vrpm0);
%% 按照等比例原则生成其余转速功率
VPwr_55         = [25.7,32.2,39.2,45.7,50.8,58.4,64.8,71.1];
Sfc_55          = [308,295,287,281,279,282,286,290];
Pwr_58         	= 84.5;
Sfc_58         	= 310;
[BPwr(:,:,5),BSfc(:,:,5)] =EngDataFit(VPwr_55,Sfc_55,Vthr1,Pwr_58,Sfc_58,Row,TiPwr,Vrpm0);
%% 按照等比例原则生成其余转速功率
VPwr_55         = [24.4,30.6,37.3,43.5,48.4,56.5,63.5,70.3];
Sfc_55          = [307,294,286,281,278,282,287,292];
Pwr_58         	= 83.6;
Sfc_58         	= 312;
[BPwr(:,:,6),BSfc(:,:,6)] =EngDataFit(VPwr_55,Sfc_55,Vthr1,Pwr_58,Sfc_58,Row,TiPwr,Vrpm0);
%% 按照等比例原则生成其余转速功率
VPwr_55         = [23.1,29.1,35.5,41.4,46.1,54.6,62.0,69.2];
Sfc_55          = [306,294,286,281,278,283,288,294];
Pwr_58         	= 82.3;
Sfc_58         	= 314;
[BPwr(:,:,7),BSfc(:,:,7)] =EngDataFit(VPwr_55,Sfc_55,Vthr1,Pwr_58,Sfc_58,Row,TiPwr,Vrpm0);
%% 按照等比例原则生成其余转速功率
VPwr_55         = [22.1,27.8,33.8,39.5,44.0,52.8,60.5,68.0];
Sfc_55          = [306,294,286,281,279,284,290,296];
Pwr_58         	= 80.9;
Sfc_58         	= 316;
[BPwr(:,:,8),BSfc(:,:,8)] =EngDataFit(VPwr_55,Sfc_55,Vthr1,Pwr_58,Sfc_58,Row,TiPwr,Vrpm0);
%% 按照等比例原则生成其余转速功率
VPwr_55         = [21.1,26.5,32.2,37.7,42.0,51.0,59.0,65.2];
Sfc_55          = [306,294,286,281,279,286,293,298];
Pwr_58         	= 77.6;
Sfc_58         	= 318;
[BPwr(:,:,9),BSfc(:,:,9)] =EngDataFit(VPwr_55,Sfc_55,Vthr1,Pwr_58,Sfc_58,Row,TiPwr,Vrpm0);

% figure(1)
% hold on;
% plot(Vthr,VPwr_55,'b')
% plot(Vthr,VPwr_58,'r')

fid = fopen('BPwr.txt', 'w');
for(k=1:9)
    fprintf(fid, '%s\n', ['=============alt = ',num2str(Valt(k)),'m=============']);
    for(i=1:Row)
        fprintf(fid, '%6.2f %6.2f %6.2f %6.2f %6.2f %6.2f %6.2f %6.2f %6.2f %6.2f\n', BPwr(i,:,k));
    end
end
for(k=1:9)
    fprintf(fid, '%s\n', ['=============alt = ',num2str(Valt(k)),'km=============']);
    for(i=1:Row)
        fprintf(fid, '%6.2f %6.2f %6.2f %6.2f %6.2f %6.2f %6.2f %6.2f %6.2f %6.2f\n', BSfc(i,:,k));
    end
end
fclose(fid);









