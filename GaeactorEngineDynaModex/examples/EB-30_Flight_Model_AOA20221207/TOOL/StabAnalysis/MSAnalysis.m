close all;
warning off
global input_info

ChoiceNum = 2;
Flag1 = 1;
Flag2 = 1;

%input_info.CG_o = [0.700 0.000 -0.150];
input_info.CG_o = [0.706 -0.013 -0.163];%实际飞机的重心位置
input_info.Da_Li = 0;
input_info.Da_Lo = 0;
input_info.Da_Ri = 0;
input_info.Da_Ro = 0;
input_info.De    = 0;
input_info.Dr_L  = 0;
input_info.Dr_R  = 0;
%%
input_info.AlphaInterval = 2;
input_info.BetaInterval  = 5;
input_info.DeInterval    = 5;
input_info.VCGInterval   = 0.05;

input_info.Valpha  = [-4:input_info.AlphaInterval:8];
input_info.Vbeta   = [-20:input_info.BetaInterval:20];
input_info.VDe     = [-20:input_info.DeInterval:20];
input_info.VCG_o   = [0.400:input_info.VCGInterval:0.700];%

input_info.Vel      = 17;
input_info.Alt      = 12000;

Nalpha = length(input_info.Valpha);
Nbeta = length(input_info.Vbeta);
NDe = length(input_info.VDe);
NCG_o = length(input_info.VCG_o);

VL      = zeros(Nbeta,Nalpha);
VD      = zeros(Nbeta,Nalpha);
VC      = zeros(Nbeta,Nalpha);
VMR     = zeros(Nbeta,Nalpha);
VMP     = zeros(Nbeta,Nalpha);
VMY     = zeros(Nbeta,Nalpha);
VL2D    = zeros(Nbeta,Nalpha);

switch ChoiceNum
    case 1
    %% 体轴系全机气动系数
        Flag1 = 1;
        Flag2 = 1;
        for i = 1:Nbeta
            input_info.Beta = input_info.Vbeta(i);
            for j = 1:Nalpha
                input_info.Alpha   = input_info.Valpha(j);
                sim('AeroDynamicModel.mdl');

                VL(i,j) 	= CL;
                VD(i,j) 	= CD;
                VL2D(i,j) 	= (CL./CD);
                VC(i,j) 	= CY;

                VMR(i,j) 	= CMX;
                VMP(i,j) 	= CMY;
                VMY(i,j) 	= CMZ;
            end
        end
        DynCoefPlotFuc(Nalpha, Nbeta, input_info.Valpha, input_info.Vbeta, VL, VD, VC, VMR, VMP, VMY);
        case 2
       %% 舵面配平
        VDA      = zeros(Nbeta,Nalpha);
        VDE      = zeros(Nbeta,Nalpha);
        VDR      = zeros(Nbeta,Nalpha);
        %% 体轴系全机气动系数
        Flag1 = 1;
        Flag2 = 0;
        for i = 1:Nbeta
            input_info.Beta = input_info.Vbeta(i);
            for j = 1:Nalpha
                input_info.Alpha   = input_info.Valpha(j);
                input_info.Da_Li = 0;
                input_info.Da_Lo = 0;
                input_info.Da_Ri = 0;
                input_info.Da_Ro = 0;
                input_info.De    = 0;
                input_info.Dr_L  = 0;
                input_info.Dr_R  = 0;
                sim('AeroDynamicModel.mdl');
                VMR_base(i,j) 	= CMX;
                VMP_base(i,j) 	= CMY;
                VMY_base(i,j) 	= CMZ;
            end
        end
        input_info.Beta = 0;
        Flag1 = 0;
        Flag2 = 1;
        NR = [fixero_info.CD_aoa_dal_alt.vy(1):5:fixero_info.CD_aoa_dal_alt.vy(end)];
        for num = 1:3
            for i = 1:length(fixero_info.CD_aoa_dal_alt.vx)
                input_info.Alpha = fixero_info.CD_aoa_dal_alt.vx(i);
                for j = 1:length(NR)
                    Daer   = NR(j);

                    input_info.Da_Li = 0;
                    input_info.Da_Lo = 0;
                    input_info.Da_Ri = 0;
                    input_info.Da_Ro = 0;
                    input_info.De    = 0;
                    input_info.Dr_L  = 0;
                    input_info.Dr_R  = 0;
                    if num == 1
                        input_info.Da_Li = Daer;
                        input_info.Da_Lo = Daer;
                        input_info.Da_Ri = Daer;
                        input_info.Da_Ro = Daer;
                        sim('AeroDynamicModel.mdl');
                        VMR_da(i,j) 	= CMX;
                    elseif num == 2
                        input_info.De    = Daer;
                        sim('AeroDynamicModel.mdl');
                        VMP_de(i,j) 	= CMY;
                    else
                        input_info.Dr_L  = Daer;
                        input_info.Dr_R  = Daer;
                        sim('AeroDynamicModel.mdl');
                        VMY_dr(i,j) 	= CMZ;
                    end
                end
            end
        end
        %% 
         for i = 1:Nbeta
            input_info.Beta = input_info.Vbeta(i);
            for j = 1:Nalpha
                input_info.Alpha   = input_info.Valpha(j);
                DrArray = VMR_da(j,:); 
                DmArray = VMP_de(j,:); 
                DnArray = VMY_dr(j,:); 
                
                Cr_base = VMR_base(i,j); 
                Cm_base = VMP_base(i,j); 
                Cn_base = VMY_base(i,j);              
                
                VDA(i,j)    = -interp1(DrArray, NR, Cr_base);
                VDE(i,j)    = -interp1(DmArray, NR, Cm_base);
                VDR(i,j)    = -interp1(DnArray, NR, Cn_base);
            end
         end
        %% 与迎角相关参数绘制
        VColorplot  = zeros(Nbeta,3);
        FigCnt  = 0;
        Vylabel     = {'配平副翼舵偏（deg）','配平升降舵舵偏（deg）','配平方向舵舵偏（deg）'};
        Strxlabel 	= '迎角(deg)';
        LegendStrAlpha   = {};
        Ninterval   = 1;
        j           = 1;
        % 生成图例与颜色
        for(i=1:Ninterval:Nbeta)
            Beta   = input_info.Vbeta(i);
            LegendStrBeta{j}    = ['Beta=',num2str(Beta),'deg'];
            VColorplot(i,:) = rand(1,3);
            j       = j+1;
        end
        % 绘图
        FigCnt  = FigCnt + 1;
        plotCoef(input_info.Valpha,VDA,VColorplot,LegendStrBeta,FigCnt,Strxlabel,Vylabel,Ninterval);
        FigCnt  = FigCnt + 1;
        plotCoef(input_info.Valpha,VDE,VColorplot,LegendStrBeta,FigCnt,Strxlabel,Vylabel,Ninterval);
        FigCnt  = FigCnt + 1;
        plotCoef(input_info.Valpha,VDR,VColorplot,LegendStrBeta,FigCnt,Strxlabel,Vylabel,Ninterval);
    case 3
    %% 纵向重心影响
        Flag1 = 1;
        Flag2 = 1;
        input_info.Beta = 0;
        for i = 1:NCG_o
            input_info.CG_o = [input_info.VCG_o(i) input_info.CG_o(2) input_info.CG_o(3)];
            for j = 1:Nalpha
                input_info.Alpha   = input_info.Valpha(j);
                sim('AeroDynamicModel.mdl');

                VL(i,j) 	= CL;
                VD(i,j) 	= CD;
                VL2D(i,j) 	= (CL./CD);
                VC(i,j) 	= CY;

                VMR(i,j) 	= CMX;
                VMP(i,j) 	= CMY;
                VMY(i,j) 	= CMZ;
            end
            legendStr{i} = ['重心前移 = ',num2str(0.7-input_info.VCG_o(i)),'m'] ;
        end
        % 纵向静安定性
        VdLda        	= zeros(NCG_o,Nalpha);
        for(i=1:NCG_o)
                VdLda(i,1) 	= (VL(i,2) - VL(i,1))./(input_info.Valpha(2) - input_info.Valpha(1));
                VdLda(i,Nalpha) 	= (VL(i,Nalpha) - VL(i,Nalpha-1))./(input_info.Valpha(Nalpha) - input_info.Valpha(Nalpha-1));
                VdLda(i,2:Nalpha-1)   = ((VL(i,2:Nalpha-1) - VL(i,1:Nalpha-2))./(input_info.Valpha(2:Nalpha-1) - input_info.Valpha(1:Nalpha-2)) + ...
                    (VL(i,3:Nalpha) - VL(i,2:Nalpha-1))./(input_info.Valpha(3:Nalpha) - input_info.Valpha(2:Nalpha-1)))/2;
        end
        
        VdMPda        	= zeros(NCG_o,Nalpha);
        for(i=1:NCG_o)
                VdMPda(i,1) 	= (VMP(i,2) - VMP(i,1))./(input_info.Valpha(2) - input_info.Valpha(1));
                VdMPda(i,Nalpha) 	= (VMP(i,Nalpha) - VMP(i,Nalpha-1))./(input_info.Valpha(Nalpha) - input_info.Valpha(Nalpha-1));
                VdMPda(i,2:Nalpha-1)   = ((VMP(i,2:Nalpha-1) - VMP(i,1:Nalpha-2))./(input_info.Valpha(2:Nalpha-1) - input_info.Valpha(1:Nalpha-2)) + ...
                    (VMP(i,3:Nalpha) - VMP(i,2:Nalpha-1))./(input_info.Valpha(3:Nalpha) - input_info.Valpha(2:Nalpha-1)))/2;
        end

        % 纵安定裕度
        for(i=1:NCG_o)
                VdMdL(i,:) 	= - VdMPda(i,:)./VdLda(i,:);
        end
        %%
%         figure(1)        
%         plot(input_info.Valpha,VdMdL*100,'LineWidth',2);
%         grid on;
%         xlabel('迎角(°)');
%         ylabel('静安定裕度(SA)');
%         legend(legendStr);

        figure(1) 
        for i = 1:NCG_o
            hold on;
            plot(input_info.Valpha,VdMdL(i,:)*100,'LineWidth',2);
        end
        grid on;
        xlabel('迎角(°)');
        ylabel('静安定裕度(SA)');
        legend(legendStr);
        figure(2)
        for i = 1:NCG_o
            hold on;
            plot(input_info.Valpha,(-0.0222)./VdMPda(i,:),'LineWidth',2);
        end
        grid on;
        xlabel('迎角(deg)');
        ylabel('迎角增量(deg)'); 
        legend(legendStr);
       
%         figure(2)
%         plot(input_info.Valpha',(-0.0222)./VdMPda,'LineWidth',2);
%         grid on;
%         xlabel('迎角(deg)');
%         ylabel('迎角增量(deg)'); 
%         legend(legendStr);
    case 4
       %% 升降舵舵效
        Flag1 = 0;
        Flag2 = 1;
        input_info.Beta = 0;
        for i = 1:Nalpha
            input_info.Alpha   = input_info.Valpha(i);
            for(j = 1:NDe)
                input_info.De   = input_info.VDe(j);
                sim('AeroDynamicModel.mdl');
                VMP(i,j) 	= CMY;
            end
        end
        VdMPda        	= zeros(Nalpha,NDe);
        for(i=1:Nalpha)
                VdMPde(i,1) 	= (VMP(i,2) - VMP(i,1))./(input_info.VDe(2) - input_info.VDe(1));
                VdMPde(i,NDe) 	= (VMP(i,NDe) - VMP(i,NDe-1))./(input_info.VDe(NDe) - input_info.VDe(NDe-1));
                VdMPde(i,2:NDe-1)   = ((VMP(i,2:NDe-1) - VMP(i,1:NDe-2))./(input_info.VDe(2:NDe-1) - input_info.VDe(1:NDe-2)) + ...
                    (VMP(i,3:NDe) - VMP(i,2:NDe-1))./(input_info.VDe(3:NDe) - input_info.VDe(2:NDe-1)))/2;
                legendStr{i} = ['Alpha=',num2str(input_info.Valpha(i)),'deg'];
        end
        plot(input_info.VDe,VdMPde,'LineWidth',2);
        grid on
        xlabel('\delta_e(deg)');
        ylabel('C_m_\delta_e');
        legend(legendStr);
    case 5
       %% 副翼舵效
        Flag1 = 0;
        Flag2 = 1;
        input_info.Beta = 0;
        for i = 1:Nalpha
            input_info.Alpha   = input_info.Valpha(i);
            for(j = 1:NDe)
                input_info.Da_Li = input_info.VDe(j);
                input_info.Da_Lo = input_info.VDe(j);
                input_info.Da_Ri = input_info.VDe(j);
                input_info.Da_Ro = input_info.VDe(j);
                sim('AeroDynamicModel.mdl');
                VMR(i,j) 	= CMX;
            end
        end
        VdMPda        	= zeros(Nalpha,NDe);
        for(i=1:Nalpha)
                VdMRda(i,1) 	= (VMR(i,2) - VMR(i,1))./(input_info.VDe(2) - input_info.VDe(1));
                VdMRda(i,NDe) 	= (VMR(i,NDe) - VMR(i,NDe-1))./(input_info.VDe(NDe) - input_info.VDe(NDe-1));
                VdMRda(i,2:NDe-1)   = ((VMR(i,2:NDe-1) - VMR(i,1:NDe-2))./(input_info.VDe(2:NDe-1) - input_info.VDe(1:NDe-2)) + ...
                    (VMR(i,3:NDe) - VMR(i,2:NDe-1))./(input_info.VDe(3:NDe) - input_info.VDe(2:NDe-1)))/2;
                legendStr{i} = ['Alpha=',num2str(input_info.Valpha(i)),'deg'];
        end
        plot(input_info.VDe,VdMRda,'LineWidth',2);
        grid on
        xlabel('\delta_a(deg)');
        ylabel('C_r_\delta_a');
        legend(legendStr);
        case 6
       %% 方向舵舵效
        Flag1 = 0;
        Flag2 = 1;
        input_info.Beta = 0;
        for i = 1:Nalpha
            input_info.Alpha   = input_info.Valpha(i);
            for(j = 1:NDe)
                input_info.Dr_L  = input_info.VDe(j);
                input_info.Dr_R  = input_info.VDe(j);
                sim('AeroDynamicModel.mdl');
                VMY(i,j) 	= CMZ;
            end
        end
        VdMPda        	= zeros(Nalpha,NDe);
        for(i=1:Nalpha)
                VdMYdr(i,1) 	= (VMY(i,2) - VMY(i,1))./(input_info.VDe(2) - input_info.VDe(1));
                VdMYdr(i,NDe) 	= (VMY(i,NDe) - VMY(i,NDe-1))./(input_info.VDe(NDe) - input_info.VDe(NDe-1));
                VdMYdr(i,2:NDe-1)   = ((VMY(i,2:NDe-1) - VMY(i,1:NDe-2))./(input_info.VDe(2:NDe-1) - input_info.VDe(1:NDe-2)) + ...
                    (VMY(i,3:NDe) - VMY(i,2:NDe-1))./(input_info.VDe(3:NDe) - input_info.VDe(2:NDe-1)))/2;
                legendStr{i} = ['Alpha=',num2str(input_info.Valpha(i)),'deg'];
        end
        plot(input_info.VDe,VdMYdr,'LineWidth',2);
        grid on
        xlabel('\delta_r(deg)');
        ylabel('C_n_\delta_r');
        legend(legendStr);
        
    case 7 
        %% 纵向分辨率
        Flag1 = 1;
        Flag2 = 1;
        for i = 1:Nbeta
            input_info.Beta = input_info.Vbeta(i);
            for j = 1:Nalpha
                input_info.Alpha   = input_info.Valpha(j);
                sim('AeroDynamicModel.mdl');

                VL(i,j) 	= CL;
                VD(i,j) 	= CD;
                VL2D(i,j) 	= (CL./CD);
                VC(i,j) 	= CY;

                VMR(i,j) 	= CMX;
                VMP(i,j) 	= CMY;
                VMY(i,j) 	= CMZ;
            end
        end
        VdMPda        	= zeros(Nbeta,Nalpha);
        for(i=1:Nbeta)
                VdMPda(i,1) 	= (VMP(i,2) - VMP(i,1))./(input_info.Valpha(2) - input_info.Valpha(1));
                VdMPda(i,Nalpha) 	= (VMP(i,Nalpha) - VMP(i,Nalpha-1))./(input_info.Valpha(Nalpha) - input_info.Valpha(Nalpha-1));
                VdMPda(i,2:Nalpha-1)   = ((VMP(i,2:Nalpha-1) - VMP(i,1:Nalpha-2))./(input_info.Valpha(2:Nalpha-1) - input_info.Valpha(1:Nalpha-2)) + ...
                    (VMP(i,3:Nalpha) - VMP(i,2:Nalpha-1))./(input_info.Valpha(3:Nalpha) - input_info.Valpha(2:Nalpha-1)))/2;
                LegendStrBeta{i}    = ['Beta=',num2str(input_info.Vbeta(i)),'deg'];
        end
        figure(1)
        for(i=1:Nalpha)
            plot(input_info.Valpha',VdMPde(i,floor(NDe/2))./VdMPda,'LineWidth',2);
            grid on;
        end
        xlabel('迎角(deg)');
        ylabel('迎角增量(deg)'); 
        legend(LegendStrBeta);
    otherwise        
end