%% 配平点
A_trim = 0:500:5000;
V_trim = 9:20;

%% 配平线化计算
lenA = length(A_trim);
lenV = length(V_trim);
otv  = ones(6,lenV)*NaN;
ntv  = ones(6*lenV,9)*NaN;
otc  = cell(lenA,1);
ntc  = cell(lenA,1);
for i = 1:lenA
    Ze = -A_trim(i);
    otv  = otv*NaN;
    ntv  = ntv*NaN;
    for j = 1:lenV
        Vt0 = V_trim(j);
        iTrim;
        otv(:,j) = ot;
        if ot(6)>-3.9999 && ot(6)<7.9999 && ot(5)<1e-2
            iLnrz;
            ntv((6*j-5):(6*j),:)=[n,t];
        end
    end
    otc{i,1} = otv;
    ntc{i,1} = ntv;
end

%% 输出数据
xlsname = 'YH20_TL';
for i = 1:lenA
    xlRange = 'C5';
    xlswrite(xlsname,otc{i,1},i,xlRange);
    xlRange = 'D12';
    xlswrite(xlsname,ntc{i,1}(:,1:4),i,xlRange);
    xlRange = 'J12';
    xlswrite(xlsname,ntc{i,1}(:,5:9),i,xlRange);
end

%% 绘图
% 迎角
figure;
for i = [1 lenA]
    aoa = otc{i,1}(6,:);
    sl  = aoa>-3.9999&aoa<7.9999;
    ix  = V_trim;
    iy  = otc{i,1}(6,:);
    ix  = ix(sl);
    iy  = iy(sl);
    plot(ix,iy,'-o');
    hold on;
end
xlabel('V(m/s)');
ylabel('aoa(°)');
grid on;
% legend('Alt=0.0km','Alt=0.5km','Alt=1.0km','Alt=1.5km','Alt=2.0km',...
%     'Alt=2.5km','Alt=3.0km','Alt=3.5km','Alt=4.0km','Alt=4.5km','Alt=5.0km');
legend('Alt=0.0km','Alt=5.0km');
% 升降舵偏
figure;
for i = [1 lenA]
    aoa = otc{i,1}(6,:);
    sl  = aoa>-3.9999&aoa<7.9999;
    ix  = V_trim;
    iy  = otc{i,1}(2,:);
    ix  = ix(sl);
    iy  = iy(sl);
    plot(ix,iy,'-o');
    hold on;
end
xlabel('V(m/s)');
ylabel('De(°)');
grid on;
% legend('Alt=0.0km','Alt=0.5km','Alt=1.0km','Alt=1.5km','Alt=2.0km',...
%     'Alt=2.5km','Alt=3.0km','Alt=3.5km','Alt=4.0km','Alt=4.5km',...
%     'Alt=5.0km','Location','southeast');
legend('Alt=0.0km','Alt=5.0km','Location','southeast');
% 需用拉力
figure;
for i = [1 lenA]
    get_alt = A_trim(i);
    aoa = otc{i,1}(6,:);
    prs = otc{i,1}(5,:);
    sl  = aoa>-3.9999 & aoa<7.9999 & prs<1e-2;
    ix  = V_trim;
    iI  = otc{i,1}(4,:);
    ix  = ix(sl);
    iI  = iI(sl);
    iT  = zeros(1,length(iI));
    for j = 1:length(iI)
        get_V = ix(j);
        get_I = iI(j);
        sim('z_FT');
        iT(j) = simout.data(end);
    end
    plot(ix,iT,'-o');
    hold on;
end
xlabel('V(m/s)');
ylabel('FT(N)');
grid on;
% legend('Alt=0.0km','Alt=0.5km','Alt=1.0km','Alt=1.5km','Alt=2.0km',...
%     'Alt=2.5km','Alt=3.0km','Alt=3.5km','Alt=4.0km','Alt=4.5km',...
%     'Alt=5.0km','Location','northwest');
legend('Alt=0.0km','Alt=5.0km','Location','northwest');