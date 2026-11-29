% 计算迎角气动导数
% 升力系数气动导数
close all
warning off
VdLda        	= zeros(Nbeta,Nalpha);
for(i=1:Nbeta)
        VdLda(i,1) 	= (VL(i,2) - VL(i,1))./(Valpha(2) - Valpha(1));
      	VdLda(i,Nalpha) 	= (VL(i,Nalpha) - VL(i,Nalpha-1))./(Valpha(Nalpha) - Valpha(Nalpha-1));
        VdLda(i,2:Nalpha-1)   = (VL(i,2:Nalpha-1) - VL(i,1:Nalpha-2))./(Valpha(2:Nalpha-1) - Valpha(1:Nalpha-2));
end

% 纵向静安定性
VdMPda        	= zeros(Nbeta,Nalpha);
for(i=1:Nbeta)
        VdMPda(i,1) 	= (VMP(i,2) - VMP(i,1))./(Valpha(2) - Valpha(1));
      	VdMPda(i,Nalpha) 	= (VMP(i,Nalpha) - VMP(i,Nalpha-1))./(Valpha(Nalpha) - Valpha(Nalpha-1));
        VdMPda(i,2:Nalpha-1)   = (VMP(i,2:Nalpha-1) - VMP(i,1:Nalpha-2))./(Valpha(2:Nalpha-1) - Valpha(1:Nalpha-2));
end

% 纵安定裕度
for(i=1:Nbeta)
        VdMdL(i,:) 	= - VdMPda(i,:)./VdLda(i,:);
end

% 计算侧滑角气动导数
% 横向静安定性Crbeta
% VdMRda        	= zeros(Nbeta,Nalpha);
% for(i=1:Nalpha)
%         VdMRda (1,i) 	= (VMR(2,1) - VMR(1,i))./(Vbeta(2) - Vbeta(1));
%       	VdMRda (Nbeta,i) 	= (VMR(Nbeta,i) - VMR(Nbeta-1,i))./(Vbeta(Nbeta) - Vbeta(Nbeta-1));
%         VdMRda (2:Nbeta-1,i)   = (VMR(2:Nbeta-1,i) - VMR(1:Nbeta-2,i))./(Vbeta(2:Nbeta-1) - Vbeta(1:Nbeta-2))' ;
% end
% 航向静安定性Cnbeta
% VdMYda        	= zeros(Nbeta,Nalpha);
% for(i=1:Nalpha)
%         VdMYda (1,i) 	= (VMY(2,i) - VMY(1,i))./(Vbeta(2) - Vbeta(1));
%       	VdMYda (Nbeta,i) 	= (VMY(Nbeta,i) - VMY(Nbeta-1,i))./(Vbeta(Nbeta) - Vbeta(Nbeta-1));
%         VdMYda (2:Nbeta-1,i)   = (VMY(2:Nbeta-1,i) - VMY(1:Nbeta-2,i))./(Vbeta(2:Nbeta-1) - Vbeta(1:Nbeta-2))';
% end

%% 与迎角相关参数绘制
VColorplot  = zeros(Nbeta,3);
FigCnt  = 0;
Vylabel     = {'升力系数','阻力系数','俯仰力矩系数','侧力系数','滚转力矩系数','偏航力矩系数'};
Strxlabel 	= '迎角(deg)';
LegendStrBeta   = {};
Ninterval   = 1;
j           = 1;
% 生成图例与颜色
for(i=1:Ninterval:Nbeta)
    Beta    = Vbeta(i);
  	LegendStrBeta{j}    = ['Beta=',num2str(Beta),'deg'];
    VColorplot(i,:) = rand(1,3);
    j       = j+1;
end
% 绘图
FigCnt  = FigCnt + 1;
plotCoef(Valpha,VL,VColorplot,LegendStrBeta,FigCnt,Strxlabel,Vylabel,Ninterval);
FigCnt  = FigCnt + 1;
plotCoef(Valpha,VD,VColorplot,LegendStrBeta,FigCnt,Strxlabel,Vylabel,Ninterval);
FigCnt  = FigCnt + 1;
plotCoef(Valpha,VMP,VColorplot,LegendStrBeta,FigCnt,Strxlabel,Vylabel,Ninterval);
% FigCnt  = FigCnt + 1;
% plotCoef(Valpha,abs(VL2D),VColorplot,LegendStr,FigCnt,Strxlabel,Vylabel,Ninterval);
% FigCnt  = FigCnt + 1;
% plotCoef(Valpha,VdMRda,VColorplot,LegendStr,FigCnt,Strxlabel,Vylabel,Ninterval);
% FigCnt  = FigCnt + 1;
% plotCoef(Valpha,VdMYda,VColorplot,LegendStr,FigCnt,Strxlabel,Vylabel,Ninterval);


%% 与侧滑角相关参数绘制
VColorplot  = zeros(Nalpha,3);
Strxlabel 	= '侧滑角(deg)';
LegendStrAlpha   = {};
Ninterval   = 1;
j           = 1;
% 生成图例与颜色
for(i=1:Ninterval:Nalpha)
    Alpha    = Valpha(i);
  	LegendStrAlpha{j}    = ['Alpha=',num2str(Alpha),'deg'];
    VColorplot(i,:) = rand(1,3);
    j       = j+1;
end
% 绘图
FigCnt  = FigCnt + 1;
plotCoef(Vbeta,VC',VColorplot,LegendStrAlpha,FigCnt,Strxlabel,Vylabel,Ninterval);
FigCnt  = FigCnt + 1;
plotCoef(Vbeta,VMR',VColorplot,LegendStrAlpha,FigCnt,Strxlabel,Vylabel,Ninterval);
FigCnt  = FigCnt + 1;
plotCoef(Vbeta,VMY',VColorplot,LegendStrAlpha,FigCnt,Strxlabel,Vylabel,Ninterval);
% FigCnt  = FigCnt + 1;
% plotCoef(Vbeta,VdMYda,VColorplot,LegendStr,FigCnt,Strxlabel,Vylabel,Ninterval);

%绘制纵向静稳定系数曲线
FigCnt  = FigCnt + 1;
figure(FigCnt)
Strxlabel 	= '迎角(deg)';
for(i=1:Nbeta)
    %
    hold on;
    grid on;
    plot(Valpha,VdMdL(i,:)*1000/3,'LineWidth',2,'Color',rand(1,3));
    xlabel(Strxlabel);
    ylabel('静安定裕度');
    legend(LegendStrBeta);
end

%绘制升阻比系数曲线
FigCnt  = FigCnt + 1;
figure(FigCnt)
for(i=1:Nbeta)
    %
    hold on;
    grid on;
    plot(VD(i,:),VL(i,:),'LineWidth',2,'Color',rand(1,3));
    xlabel('CD');
    ylabel('CL');
    legend(LegendStrBeta);
end