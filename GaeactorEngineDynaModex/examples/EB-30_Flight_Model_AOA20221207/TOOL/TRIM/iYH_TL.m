%% 配平点
% A_trim = [0,1000,5000,10000,12000,15000,20000];
A_trim = [1300];
V_trim = 9:15;
%V_trim = 12;
mdlfilename = 'YH50FixLinModel';

%% 配平线化计算
lenA = length(A_trim);
lenV = length(V_trim);  
otv  = ones(6,lenV)*NaN;
ntv  = ones(6*lenV,9)*NaN;
TL_otc  = cell(lenA,1);
TL_ntc  = cell(lenA,1);
for i = 1:lenA
    Ze = -A_trim(i);
    otv  = otv*NaN;
    ntv  = ntv*NaN;
    for j = 1:lenV
        Vt0 = Vc2Vat(A_trim(i),V_trim(j));
        iTrim;
        otv(:,j) = ot;
        if ot(6)>-5.9999 && ot(6)<11.9999 && ot(5)<1e-2
            iLinr;
            ntv((6*j-5):(6*j),:)=[n,t];
        end
    end
    TL_otc{i,1} = otv;
    TL_ntc{i,1} = ntv;
end
% clear ot n t otv ntv;
% clear Alpha Beta ir2d phi0 theta0 Gama Nzw re0;
% clear Vt0 Ze u0 v0 w0 TrmLn constraint;
%% 输出数据
xlsname = 'YH50_FL';
for i = 1:lenA
%     VVA = [V_trim;Vat_m(i,:);ones(1,lenV)*A_trim(i)];
%     xlRange = 'D2';
%     xlswrite(xlsname,VVA,i,xlRange);
    xlRange = 'D6';
    xlswrite(xlsname,TL_otc{i,1},i,xlRange);
    xlRange = 'D13';
    xlswrite(xlsname,TL_ntc{i,1}(:,1:4),i,xlRange);
    xlRange = 'I13';
    xlswrite(xlsname,TL_ntc{i,1}(:,5:9),i,xlRange);
end

% %% 绘图
% for i=[]
% % 迎角
% figure;
% for i = 1:lenA
%     aoa = TL_otc{i,1}(6,:);
%     prs = TL_otc{i,1}(5,:);
%     sl  = aoa>-3.9999 & aoa<11.9999 & prs<1e-3;
%     ix  = V_trim;
%     iy  = TL_otc{i,1}(6,:);
%     ix  = ix(sl);
%     iy  = iy(sl);
%     plot(ix,iy,'-o');
%     hold on;
% end
% xlabel('V(m/s)');
% ylabel('aoa(°)');
% grid on;
% set(gca,'XLim',[5 16]);
% legend('Alt=0km','Alt=1km','Alt=5km','Alt=12km','Alt=20km','Location','best');
% % 升降舵偏
% figure;
% for i = 1:lenA
%     aoa = TL_otc{i,1}(6,:);
%     prs = TL_otc{i,1}(5,:);
%     sl  = aoa>-3.9999 & aoa<11.9999 & prs<1e-3;
%     ix  = V_trim;
%     iy  = TL_otc{i,1}(2,:);
%     ix  = ix(sl);
%     iy  = iy(sl);
%     plot(ix,iy,'-o');
%     hold on;
% end
% xlabel('V(m/s)');
% ylabel('De(°)');
% grid on;
% set(gca,'XLim',[5 16]);
% legend('Alt=0km','Alt=1km','Alt=5km','Alt=12km','Alt=20km','Location','best');
% % 需用拉力
% figure;
% for i = 1:lenA
%     aoa = TL_otc{i,1}(6,:);
%     prs = TL_otc{i,1}(5,:);
%     sl  = aoa>-3.9999 & aoa<11.9999 & prs<1e-3;
%     ix  = V_trim;
%     iI  = TL_otc{i,1}(4,:);
%     ix  = ix(sl);
%     iI  = iI(sl);
%     iT  = zeros(1,length(iI));
%     for j = 1:length(iI)
%         get_V = ix(j);
%         get_I = iI(j);
%         sim('Dynm_FT');
%         iT(j) = simout_FT.data(end);
%     end
%     plot(ix,iT,'-o');
%     hold on;
% end
% xlabel('V(m/s)');
% ylabel('FT(N)');
% grid on;
% set(gca,'XLim',[5 16]);
% legend('Alt=0km','Alt=1km','Alt=5km','Alt=12km','Alt=20km','Location','best');
% %% 动态响应
% lengendstr = {'Vc=8m/s','Vc=9m/s','Vc=10m/s','Vc=11m/s','Vc=12m/s','Vc=13m/s','Vc=14m/s'};
% color_v = jet(length(V_trim));
% % 俯仰
% i=4;
% itt = ones(length(V_trim),1)*(0:0.001:60);
% ixx = NaN*(ones(length(V_trim),1)*(0:0.001:60));
% iyy = NaN*(ones(length(V_trim),1)*(0:0.001:60));
% izz = NaN*(ones(length(V_trim),1)*(0:0.001:60));
% figure(1);
% for j = 1:length(V_trim)
%     %俯仰
% %    numy = TL_ntc{i,1}(j*6-5,1:5);
% %    deny = TL_ntc{i,1}(j*6,1:5);
% %    sysy = tf(numy,deny);
% %    iyy(j,:) = step(sysy,itt(j,:));
%    %滚转
%    numx = TL_ntc{i,1}(j*6-5,6:10);
%    denx = TL_ntc{i,1}(j*6,6:10);
%    sysx = tf(numx,denx);
%    ixx(j,:) = (step(sysx,itt(j,:)))*20;
%     %偏航
% %    numz = TL_ntc{i,1}(j*6-3,6:10);
% %    denz = TL_ntc{i,1}(j*6,6:10);
% %    sysz = tf(numz,denz);
% %    izz(j,:) = step(sysz,itt(j,:));
% end
% %俯仰
% figure(1);
% for j = 1:length(V_trim)
%     plot(itt(j,:),iyy(j,:),'LineWidth',1.5,'Color',color_v(j,:));
%     hold on;
% end
% grid on;
% xlabel('时间t');
% ylabel('俯仰角速率q(°/s)');
% title('Alt=12km');
% legend(lengendstr,'Location','best');
% % %滚转
% figure(2);
% for j = 1:length(V_trim)
%     plot(itt(j,:),ixx(j,:),'LineWidth',1.5,'Color',color_v(j,:));
%     hold on;
% end
% grid on;
% xlabel('时间t(s)');
% ylabel('滚转角速率p(°/s)');
% set(gca,'Xlim',[0 30]);
% title('Alt=12km');
% legend(lengendstr,'Location','best');
% %  偏航
% figure(3);
% for j = 1:length(V_trim)
%     plot(itt(j,:),izz(j,:),'LineWidth',1.5,'Color',color_v(j,:));
%     hold on;
% end
% grid on;
% xlabel('时间t');
% ylabel('偏航角速率r(°/s)');
% set(gca,'Xlim',[0 30]);
% title('Alt=12km');
% legend(lengendstr,'Location','best');
% end

