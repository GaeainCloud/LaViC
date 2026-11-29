function DynCoefPlotFuc(Nalpha, Nbeta, Valpha, Vbeta, VL, VD, VC, VMR, VMP, VMY)
    close all
    warning off
    VdLda        	= zeros(Nbeta,Nalpha);
    for(i=1:Nbeta)
            VdLda(i,1) 	= (VL(i,2) - VL(i,1))./(Valpha(2) - Valpha(1));
            VdLda(i,Nalpha) 	= (VL(i,Nalpha) - VL(i,Nalpha-1))./(Valpha(Nalpha) - Valpha(Nalpha-1));
            VdLda(i,2:Nalpha-1)   = ((VL(i,2:Nalpha-1) - VL(i,1:Nalpha-2))./(Valpha(2:Nalpha-1) - Valpha(1:Nalpha-2)) + ...
                (VL(i,3:Nalpha) - VL(i,2:Nalpha-1))./(Valpha(3:Nalpha) - Valpha(2:Nalpha-1)))/2;
    end

    % 纵向静安定性
    VdMPda        	= zeros(Nbeta,Nalpha);
    for(i=1:Nbeta)
            VdMPda(i,1) 	= (VMP(i,2) - VMP(i,1))./(Valpha(2) - Valpha(1));
            VdMPda(i,Nalpha) 	= (VMP(i,Nalpha) - VMP(i,Nalpha-1))./(Valpha(Nalpha) - Valpha(Nalpha-1));
            VdMPda(i,2:Nalpha-1)   = ((VMP(i,2:Nalpha-1) - VMP(i,1:Nalpha-2))./(Valpha(2:Nalpha-1) - Valpha(1:Nalpha-2)) + ...
                (VMP(i,3:Nalpha) - VMP(i,2:Nalpha-1))./(Valpha(3:Nalpha) - Valpha(2:Nalpha-1)))/2;
    end

    % 纵安定裕度
    for(i=1:Nbeta)
            VdMdL(i,:) 	= - VdMPda(i,:)./VdLda(i,:);
    end

    % 计算侧滑角气动导数
    % 横向静安定性Clbeta
    VdMRda        	= zeros(Nbeta,Nalpha);
    for(i=1:Nalpha)
            VdMRda (1,i) 	= (VMR(2,i) - VMR(1,i))./(Vbeta(2) - Vbeta(1));
            VdMRda (Nbeta,i) 	= (VMR(Nbeta,i) - VMR(Nbeta-1,i))./(Vbeta(Nbeta) - Vbeta(Nbeta-1));
            VdMRda (2:Nbeta-1,i)   = ((VMR(2:Nbeta-1,i) - VMR(1:Nbeta-2,i))./(Vbeta(Nbeta-1) - Vbeta(Nbeta-2)) +...
                          (VMR(3:Nbeta,i) - VMR(2:Nbeta-1,i))/(Vbeta(Nbeta) - Vbeta(Nbeta-1)))*0.5;
    end
    % 航向静安定性Cnbeta
    VdMYda        	= zeros(Nbeta,Nalpha);
    for(i=1:Nalpha)
            VdMYda (1,i) 	= (VMY(2,i) - VMY(1,i))./(Vbeta(2) - Vbeta(1));
            VdMYda (Nbeta,i) 	= (VMY(Nbeta,i) - VMY(Nbeta-1,i))./(Vbeta(Nbeta) - Vbeta(Nbeta-1));
            VdMYda (2:Nbeta-1,i)   = ((VMY(2:Nbeta-1,i) - VMY(1:Nbeta-2,i))./(Vbeta(Nbeta-1) - Vbeta(Nbeta-2)) +...
                          (VMY(3:Nbeta,i) - VMY(2:Nbeta-1,i))/(Vbeta(Nbeta) - Vbeta(Nbeta-1)))*0.5;
    end
    % 航向动稳定性Cndyn

    %% 与迎角相关参数绘制
    VColorplot  = zeros(Nbeta,3);
    FigCnt  = 0;
    Vylabel     = {'升力系数','阻力系数','俯仰力矩系数','Cm\alpha','侧力系数','滚转力矩系数','偏航力矩系数','Cl\beta','Cn\beta'};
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
%     FigCnt  = FigCnt + 1;
%     plotCoef(Valpha,abs(VL2D),VColorplot,LegendStr,FigCnt,Strxlabel,Vylabel,Ninterval);
%     FigCnt  = FigCnt + 1;
%     plotCoef(Valpha,VdMRda,VColorplot,LegendStr,FigCnt,Strxlabel,Vylabel,Ninterval);
    FigCnt  = FigCnt + 1;
    plotCoef(Valpha,VdMPda,VColorplot,LegendStrBeta,FigCnt,Strxlabel,Vylabel,Ninterval);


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
    % 侧力系数
    FigCnt  = FigCnt + 1;
    plotCoef(Vbeta,VC',VColorplot,LegendStrAlpha,FigCnt,Strxlabel,Vylabel,Ninterval);
    % 滚转力矩系数
    FigCnt  = FigCnt + 1;
    plotCoef(Vbeta,VMR',VColorplot,LegendStrAlpha,FigCnt,Strxlabel,Vylabel,Ninterval);
    % 偏航力矩系数
    FigCnt  = FigCnt + 1;
    plotCoef(Vbeta,VMY',VColorplot,LegendStrAlpha,FigCnt,Strxlabel,Vylabel,Ninterval);
    % Cma
    FigCnt  = FigCnt + 1;
    plotCoef(Vbeta,VdMRda',VColorplot,LegendStrAlpha,FigCnt,Strxlabel,Vylabel,Ninterval);
    % Cnr
    FigCnt  = FigCnt + 1;
    plotCoef(Vbeta,VdMYda',VColorplot,LegendStrAlpha,FigCnt,Strxlabel,Vylabel,Ninterval);

    %绘制纵向静稳定系数曲线
    FigCnt  = FigCnt + 1;
    figure(FigCnt)
    Strxlabel 	= '迎角(deg)';
    for(i=1:Nbeta)
        %
        hold on;
        grid on;
        plot(Valpha,VdMdL(i,:)*100,'LineWidth',2,'Color',rand(1,3));
        xlabel(Strxlabel);
        ylabel('静安定裕度(SA)');
        legend(LegendStrBeta);
    end

    %绘制升力系数曲线
%     FigCnt  = FigCnt + 1;
%     figure(FigCnt)
%     for(i=1:Nbeta)
%         %
%         hold on;
%         grid on;
%         plot(Valpha,VL(i,:),'LineWidth',2,'Color',rand(1,3));
%         xlabel('迎角(deg)');
%         ylabel('CL');
%         legend(LegendStrBeta);
%     end
    
    %绘制阻力系数曲线
%     FigCnt  = FigCnt + 1;
%     figure(FigCnt)
%     for(i=1:Nbeta)
%         %
%         hold on;
%         grid on;
%         plot(Valpha,VD(i,:),'LineWidth',2,'Color',rand(1,3));
%         xlabel('迎角(deg)');
%         ylabel('CD');
%         legend(LegendStrBeta);
%     end
    
    %绘制升阻系数曲线
    FigCnt  = FigCnt + 1;
    figure(FigCnt)
    VL2VD = VL./VD;
    for(i=1:Nbeta)
        %
        hold on;
        grid on;
        plot(Valpha,VL2VD(i,:),'LineWidth',2,'Color',rand(1,3));
        xlabel('迎角(deg)');
        ylabel('升阻比');
        legend(LegendStrBeta);
    end
    
    % 绘制升阻系数极曲线
    FigCnt  = FigCnt + 1;
    figure(FigCnt)
    for(i=1:Nbeta)
        hold on;
        grid on;
        plot(VD(i,:),VL(i,:),'LineWidth',2,'Color',rand(1,3));
        xlabel('CD');
        ylabel('CL');
        legend(LegendStrBeta);
    end
        
    % 绘制升降舵灵敏度曲线
    FigCnt  = FigCnt + 1;
    figure(FigCnt)
    hold on;
    grid on;
    plot(Valpha',(-0.0222)./VdMPda,'LineWidth',2);
    xlabel('迎角(deg)');
    ylabel('迎角增量(deg)'); 
    legend(LegendStrBeta);
    
    % 绘制副翼灵敏度曲线
    FigCnt  = FigCnt + 1;
    figure(FigCnt)
    hold on;
    grid on;
    plot(Vbeta',(-0.0016*2)./VdMRda','LineWidth',2);
    xlabel('侧滑角(deg)');
    ylabel('侧滑角增量(deg)'); 
    legend(LegendStrAlpha);
    
    % 绘制方向舵灵敏度曲线
    FigCnt  = FigCnt + 1;
    figure(FigCnt)
    hold on;
    grid on;
    plot(Vbeta',(-0.00077)./VdMYda','LineWidth',2);
    xlabel('侧滑角(deg)');
    ylabel('侧滑角增量(deg)'); 
    legend(LegendStrAlpha);

end

