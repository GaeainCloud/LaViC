%% 动态响应
lengendstr = {'Vc=7m/s','Vc=8m/s','Vc=9m/s','Vc=10m/s','Vc=11m/s','Vc=12m/s','Vc=13m/s','Vc=14m/s'};
color_v = jet(length(V_trim));
% 俯仰
i=1;
itt = ones(length(V_trim),1)*(0:0.001:60);
ixx = NaN*(ones(length(V_trim),1)*(0:0.001:60));
iyy = NaN*(ones(length(V_trim),1)*(0:0.001:60));
izz = NaN*(ones(length(V_trim),1)*(0:0.001:60));
figure(1);
for j = 1:length(V_trim)
    %俯仰
%    numy = TL_ntc{i,1}(j*5-4,1:5);
%    deny = TL_ntc{i,1}(j*5,1:5);
%    sysy = tf(numy,deny);
%    iyy(j,:) = step(sysy,itt(j,:));
   %滚转
   numx = TL_ntc{i,1}(j*5-4,6:10);
   denx = TL_ntc{i,1}(j*5,6:10);
   sysx = tf(numx,denx);
   ixx(j,:) = (step(sysx,itt(j,:)))*20;
    %偏航
%    numz = TL_ntc{i,1}(j*5-3,6:10);
%    denz = TL_ntc{i,1}(j*5,6:10);
%    sysz = tf(numz,denz);
%    izz(j,:) = step(sysz,itt(j,:));
end
%俯仰
figure(1);
for j = 1:length(V_trim)
    plot(itt(j,:),iyy(j,:),'LineWidth',1.5,'Color',color_v(j,:));
    hold on;
end
grid on;
xlabel('时间t');
ylabel('俯仰角速率q');
title('Alt=12km');
legend(lengendstr,'Location','best');
%滚转
figure(2);
for j = 1:length(V_trim)
    plot(itt(j,:),ixx(j,:),'LineWidth',1.5,'Color',color_v(j,:));
    hold on;
end
grid on;
xlabel('时间t(s)');
ylabel('滚转角速率');
set(gca,'Xlim',[0 30]);
title('Alt=12km');
legend(lengendstr,'Location','best');
 %偏航
figure(3);
for j = 1:length(V_trim)
    plot(itt(j,:),izz(j,:),'LineWidth',1.5,'Color',color_v(j,:));
    hold on;
end
grid on;
xlabel('时间t');
ylabel('偏航角速率r');
set(gca,'Xlim',[0 30]);
title('Alt=12km');
legend(lengendstr,'Location','best');