global TrmLn 
syms xi_sp wn_sp xi_d wn_d

r2d  = 180/pi;
Va   = 8:1:13;       % 当量空速
%Alt  = [0 1000 5000 12000 20000]; % 海拔高度
Alt = 1300;
numA = length(Alt);
numV = length(Va);
Vat  = NaN*ones(numA,numV);
trim_prs      = Vat;
trim_Da       = Vat;
trim_De       = Vat;
trim_Dr       = Vat;
trim_Thr      = Vat;
trim_aoa      = Vat;
for i = 1:length(Alt)
    Ze  = - Alt(i);
    for j = 1:length(Va)
        Vc = Va(j);
        Vt0 = Vc2Vat(Alt(i), Vc); 
        Vat(i, j) = Vt0;
        phi0    = 0/r2d;
        theta0  = 0/r2d;
        Gama    = 0/r2d; 
        Alpha   = 0/r2d;
        Beta    = 0/r2d;
        Nzw     = 1;
        re0   	= 0/r2d;
        u0      = Vt0*cos(Beta)*cos(Alpha);
        v0      = Vt0*sin(Beta);
        w0      = Vt0*cos(Beta)*sin(Alpha);
        constraint      = 1;

        TrmLn.uvw0      = [u0;v0;w0];
        TrmLn.xyz0      = [0;0;Ze];
        TrmLn.pqr0      = [0;0;0];
        TrmLn.euler0    = [phi0;theta0;0];
        assignin('base','TrmLn', TrmLn);

        mdlfilename = 'YH50FixLinModel';
       %% 配平
        [op_point,op_report,trim_prs(i,j)] = YHTrim(Vt0,Ze,Gama,phi0,Beta,Nzw,re0,constraint,mdlfilename);
       %% 配平结果检出
        trim_Da(i, j)          =  op_report.Input(1).u * r2d;
        trim_De(i, j)          =  op_report.Input(2).u * r2d;
        trim_Dr(i, j)          =  op_report.Input(3).u * r2d;
        trim_Thr(i, j)         =  op_report.Input(4).u;
        trim_aoa(i, j)         =  op_report.Output(19).y * r2d;
        if(trim_prs(i,j) > 10e-5)
           disp(['第(' num2str(i) ',' num2str(j) ')组未配平！']) 
        else
           disp(['第(' num2str(i) ',' num2str(j) ')组已配平！'])  
        end

       %% 线化
        sys = YHlinr(op_point,mdlfilename);
        % 线性化结果状态方程状态变量为：u v w xe ye ze p q r phi theta psi  
        % 线性化结果状态方程状态序号为：1 2 3 4  5  6  7 8 9 10  11    12
        % 线性化结果输入操纵顺序为：[Da De Dr Thr]
%        %% 操稳全状态线性化模型,用于显示特征根
%         % [u w q theta v p r phi psi]
%         A_Prim = sys.a([1,3,8,11,2,7,9,10,12],[1,3,8,11,2,7,9,10,12]);
%         B_Prim = sys.b([1,3,8,11,2,7,9,10,12],[2,4,3,1]); 
%         C_Prim = sys.c([4,5,6,7,8,9,10,11,12,19,20,22,23],[1,3,8,11,2,7,9,10,12]);
%         D_Prim = sys.d([4,5,6,7,8,9,10,11,12,19,20,22,23],[2,4,3,1]);
%         X0_Prim = zeros(9,1);
%        %% 耦合CAS回路线性化模型
%         % 选择直升机耦合内回路状态为：[p q r w u v theta phi psi]
%         % 选择直升机输入操纵为：[A1 B1 Atr A0]
%         % 选择直升机耦合内回路观测为：[p q r w u v Vez],aeZ用微分洗出得到
%         A_cas   = sys.a([10,11,12,9,7,8,2,1,3],[10,11,12,9,7,8,2,1,3]);
%         B_cas   = sys.b([10,11,12,9,7,8,2,1,3],[2,3,4,1]);
%         C_cas   = sys.c([7,8,9,6,4,5,15,11,10,12],[10,11,12,9,7,8,2,1,3]);
%         D_cas   = sys.d([7,8,9,6,4,5,15,11,10,12],[2,3,4,1]);
%         X0_cas  = zeros(9,1);
       %% 纵向AP回路线性化模型
        % 选择纵向AP回路状态为：[u w q theta]
        % 选择纵向AP回路操纵为：[De Thr]
        A_lon   = sys.a([1,3,8,11],[1,3,8,11]);
        B_lon   = sys.b([1,3,8,11],[2,4]);
        C_lon   = sys.c([4,6,8,11],[1,3,8,11]);
        D_lon   = sys.d([4,6,8,11],[2,4]);
        X0_lon  = zeros(4,1);
       %% 横航向AP回路线性化模型
        % 选择横航向AP回路状态为：[v p r phi]
        % 选择横航向AP回路操纵为：[Da Dr]
        % 选择横航向AP回路观测为：[p q r w u v phi psi Vey ye psd beta],aeY用微分洗出得到
        A_lat   = sys.a([2,7,9,10],[2,7,9,10]);
        B_lat   = sys.b([2,7,9,10],[1,3]);
        C_lat   = sys.c([6,7,9,10],[2,7,9,10]);
        D_lat   = sys.d([6,7,9,10],[1,3]);
        X0_lat  = zeros(4,1);
       %% 模态计算与分析 
        Eig_lon(:,:,i,j) = eig(A_lon);
        if(abs(imag(Eig_lon(1,1,i,j)))<10e-4)
            Eig_lon_short_real = Eig_lon(1,1,i,j);
            Eig_lon_short_imag = Eig_lon(2,1,i,j);
            [xi_temp, wn_temp] = solve(2*xi_sp*wn_sp==-(Eig_lon_short_real+Eig_lon_short_imag), wn_sp^2==Eig_lon_short_real*Eig_lon_short_imag, xi_sp, wn_sp);
            Eig_lon_short_xi(i,j) = max(xi_temp);
            Eig_lon_short_wn(i,j) = max(wn_temp);
        else
            Eig_lon_short_real = -real(Eig_lon(1,1,i,j));
            Eig_lon_short_imag = abs(imag(Eig_lon(1,1,i,j)));
            [xi_temp, wn_temp] = solve(xi_sp*wn_sp==Eig_lon_short_real, wn_sp*sqrt(1-xi_sp^2)==Eig_lon_short_imag, xi_sp, wn_sp);
            Eig_lon_short_xi(i,j) = max(xi_temp);
            Eig_lon_short_wn(i,j) = max(wn_temp);
        end
        Eig_lon_long_real = -real(Eig_lon(3,1,i,j));
        Eig_lon_long_imag = abs(imag(Eig_lon(3,1,i,j)));
        [xi_temp, wn_temp] = solve(xi_sp*wn_sp==Eig_lon_long_real, wn_sp*sqrt(1-xi_sp^2)==Eig_lon_long_imag, xi_sp, wn_sp);
        Eig_lon_long_xi(i,j) = max(xi_temp);
        Eig_lon_long_wn(i,j) = max(wn_temp);
        
        Eig_lat(:,:,i,j) = eig(A_lat);
        Eig_lat_temp = Eig_lat(:,:,i,j);
        if(abs(imag(Eig_lat_temp(3,1)))<10e-4)
            Eig_lat_dutch_real = Eig_lat_temp(2,1);
            Eig_lat_dutch_imag = Eig_lat_temp(3,1);
            [wn_temp, xi_temp] = solve(2*xi_sp*wn_sp==-(Eig_lat_dutch_real+Eig_lat_dutch_imag), wn_sp^2==Eig_lat_dutch_real*Eig_lat_dutch_imag, xi_sp, wn_sp);
            Eig_lat_dutch_xi(i,j) = max(xi_temp);
            Eig_lat_dutch_wn(i,j) = max(wn_temp);
        else
            Eig_lat_dutch_real = abs(real(Eig_lat_temp(3,1)));
            Eig_lat_dutch_imag = abs(imag(Eig_lat_temp(3,1)));
            [wn_temp, xi_temp] = solve(xi_sp*wn_sp==Eig_lat_dutch_real, wn_sp*sqrt(1-xi_sp^2)==Eig_lat_dutch_imag, xi_sp, wn_sp);
            Eig_lat_dutch_xi(i,j) = max(xi_temp);
            Eig_lat_dutch_wn(i,j) = max(wn_temp);
        end
        Eig_lat_temp = sort(real(Eig_lat(:,:,i,j)),'descend');
        Eig_lat_roll_t(i,j) = -1/Eig_lat_temp(4,1);
        Eig_lat_spiral_imag(i,j) = Eig_lat_temp(1,1);
       %% 线化结果检出
        if(trim_prs(i,j) > 10e-5)
           disp(['第(' num2str(i) ',' num2str(j) ')组未线化！']) 
        else
           disp(['第(' num2str(i) ',' num2str(j) ')组已线化！'])  
        end
       %% 操纵期望参数
%         sim('YHFixLinModel');
        qbar = 0.5 * 1.225 * Vc^2;
        Za = 0.1*r2d*qbar*fixero_info.SRef/mass_info.m;
%         Mde = -0.016 * qbar * fixero_info.BRef * fixero_info.SRef / mass_info.Inertial(2,2);
%         nzvsde = Vc *  Za * Mde / 9.8 / Eig_lon_short_wn(i,j)^2;
%         avsde = Mde / Eig_lon_short_wn(i,j)^2;
%         nzvsalpha(i,j) = nzvsde/avsde;
        nzvsalpha(i,j) =  Za / 9.8;
        CAP(i,j) = Eig_lon_short_wn(i,j)^2 / nzvsalpha(i,j);
    end
end
%% 绘图
close all;
FigNum = 0;
lengendstr = {'H = 1300m','H = 1Km','H = 5Km','H = 12Km', 'H = 20Km'};
% % 迎角
% FigNum = FigNum + 1;
% figure(FigNum)
% plot(Vat', alf0' * 57.3,'o-');
% grid on
% xlabel('V_T(m/s)')
% ylabel('\alpha(°)')
% legend({'H = 0.01Km', 'H = 5Km', 'H = 12Km', 'H = 20Km'})
% % 升降舵
% FigNum = FigNum + 1;
% figure(FigNum)
% plot(Vat', De','o-');
% grid on
% xlabel('V_T(m/s)')
% ylabel('\delta_e(°)')
% legend({'H = 0.01Km', 'H = 5Km', 'H = 12Km', 'H = 20Km'})
% % 拉力
% FigNum = FigNum + 1;
% figure(FigNum)
% plot(Vat', Frotor','o-');
% grid on
% xlabel('V_T(m/s)')
% ylabel('F_e_n_g(N)')
% legend({'H = 0.01Km', 'H = 5Km', 'H = 12Km', 'H = 20Km'})

% 纵向短周期模态高度速度特性
% 阻尼比
FigNum = FigNum + 1;
figure(FigNum);
plot(Vat', Eig_lon_short_xi','o-');
grid on;
set(gca,'Xlim',[0 60]);
% set(gca,'Ylim',[0 1.2]);
xlabel('Vat(m/s)');
ylabel('\zeta_s_p');
legend(lengendstr,'Location','best');
hold on;
plot(0:60,0.15*ones(1,61),'r','LineWidth',1.5);
text(13, 0.175,'标准3');
plot(0:60,0.2*ones(1,61),'r','LineWidth',1.5);
text(13, 0.225,'标准2');
plot(0:60,0.3*ones(1,61),'r','LineWidth',1.5);
text(13, 0.325,'标准1');
% 无阻尼固有频率
FigNum = FigNum + 1;
figure(FigNum)
plot(Vat', Eig_lon_short_wn','o-');
grid on;
set(gca,'Xlim',[0 60]);
% set(gca,'Ylim',[0 8]);
xlabel('Vat(m/s)')
ylabel('wn_s_p(rad/s)')
legend(lengendstr,'Location','best');
% 纵向长周期模态高度速度特性
% 阻尼比
FigNum = FigNum + 1;
figure(FigNum)
plot(Vat', Eig_lon_long_xi','o-');
grid on
xlabel('Vat(m/s)')
ylabel('\zeta_p_h')
legend(lengendstr,'Location','best');
hold on;
plot(0:60,0.0*ones(1,61),'r','LineWidth',1.5);
text(13, 0.02,'标准2');
plot(0:60,0.04*ones(1,61),'r','LineWidth',1.5);
text(13, 0.065,'标准1');
% 无阻尼固有频率
FigNum = FigNum + 1;
figure(FigNum)
plot(Vat', Eig_lon_long_wn','o-');
grid on;
set(gca,'Xlim',[0 60]);
% set(gca,'Ylim',[0 0.4]);
xlabel('Vat(m/s)')
ylabel('wn_p_h(rad/s)')
legend(lengendstr,'Location','best');
% 横航向荷兰滚模态高度速度特性
% 阻尼比
FigNum = FigNum + 1;
figure(FigNum)
plot(Vat', Eig_lat_dutch_wn','o-');
grid on
xlabel('Vat(m/s)')
ylabel('\zeta_d')
legend(lengendstr,'Location','best');
hold on;
plot(0:60,0.0*ones(1,61),'r','LineWidth',1.5);
% text(13, 0.02,'标准3');
plot(0:60,0.02*ones(1,61),'r','LineWidth',1.5);
text(13, 0.045,'标准2');
plot(0:60,0.08*ones(1,61),'r','LineWidth',1.5);
text(13, 0.105,'标准1');
% 无阻尼固有频率
FigNum = FigNum + 1;
figure(FigNum)
plot(Vat', Eig_lat_dutch_xi','o-');
grid on;
set(gca,'Ylim',[0 1.2]);
xlabel('Vat(m/s)')
ylabel('wn_d(rad/s)')
legend(lengendstr,'Location','best');
hold on;
plot(0:60,0.4*ones(1,61),'r','LineWidth',1.5);
text(11, 0.425,'标准1/2/3');
% 总阻尼
FigNum = FigNum + 1;
figure(FigNum)
plot(Vat', (Eig_lat_dutch_wn.*Eig_lat_dutch_xi)','o-');
grid on;
set(gca,'Ylim',[0 1.2]);
xlabel('Vat(m/s)')
ylabel('\zeta_dwn_d(rad/s)')
legend(lengendstr,'Location','best');
hold on;
plot(0:60,0.15*ones(1,61),'r','LineWidth',1.5);
text(13, 0.175,'标准1');
plot(0:60,0.05*ones(1,61),'r','LineWidth',1.5);
text(13, 0.075,'标准2');
plot(0:60,0.0*ones(1,61),'r','LineWidth',1.5);
text(13, 0.025,'标准3');
% 横航向滚转收敛模态时间常数高度速度特性
FigNum = FigNum + 1;
figure(FigNum)
plot(Vat', Eig_lat_roll_t','o-');
grid on
xlabel('Vat(m/s)')
ylabel('T_r(s)')
legend(lengendstr,'Location','best');
hold on;
plot(0:60,1.4*ones(1,61),'r','LineWidth',1.5);
text(13, 1.37,'标准1');
% 螺旋模态参数
FigNum = FigNum + 1;
figure(FigNum)
plot(Vat', (1./Eig_lat_spiral_imag)','o-');
grid on
xlabel('Vat(m/s)')
ylabel('T_s(s)')
set(gca,'Ylim',[0 60]);
legend(lengendstr,'Location','best');
hold on;
plot(0:60,20*ones(1,61),'r','LineWidth',1.5);
text(43, 22,'标准1');
plot(0:60,8*ones(1,61),'r','LineWidth',1.5);
text(43, 10,'标准2');
plot(0:60,4*ones(1,61),'r','LineWidth',1.5);
text(43, 6,'标准3');
%% CAP
FigNum = FigNum + 1;
figure(FigNum);
n_a = logspace(0,2);
wn = sqrt(10*n_a);
rotation_ang = atan((wn(end)-wn(1))/(n_a(end)-n_a(1)))*57.3;
% loglog(nzvsalpha', Eig_lon_short_wn','s-','LineWidth',1.5);
loglog(nzvsalpha', CAP','s-','LineWidth',1.5);
% loglog(nzvsalpha, CAP, '*');
xlabel('\Deltan/\Delta\alpha(1-rad)')
ylabel('wn_s_p(rad/s)')
legend(lengendstr,'Location','best');
grid on;
hold on;

loglog(n_a, wn,'Color',[0 0 0],'LineWidth',1.5)
text(n_a(1:end-1), wn(1:end-1)*1.14, '|', 'rotation', -20)
text(n_a(end), wn(end),'10.0')
text(n_a(floor(end/2)), wn(floor(end/2))*0.85,'标准2','rotation', rotation_ang)
text(n_a(end), wn(end)*1.8, '($\frac{w^2_{nsp}}{\Delta n/\Delta\alpha}$)','interpreter', 'latex')

wn = sqrt(3.6*n_a);
loglog(n_a, wn,'Color',[0 0 0],'LineWidth',1.5)
text(n_a(1:end-1), wn(1:end-1)*1.14, '|', 'rotation', -20)
text(n_a(end), wn(end),'3.6')
text(n_a(floor(end/2)), wn(floor(end/2))*0.85,'标准1','rotation', rotation_ang)

wn = sqrt(0.085*n_a);
loglog(n_a, wn,'Color',[0 0 0],'LineWidth',1.5)
text(n_a(1:end-1), wn(1:end-1)*0.98, '|', 'rotation', -20)
text(n_a(end), wn(end),'0.085')
text(n_a(floor(end/2)), wn(floor(end/2))*1.2,'标准1','rotation', rotation_ang)

wn = sqrt(0.038*n_a);
loglog(n_a, wn,'Color',[0 0 0],'LineWidth',1.5)
text(n_a(1:end-1), wn(1:end-1)*0.98, '|', 'rotation', -20)
text(n_a(end), wn(end),'0.038')
text(n_a(floor(end/2)), wn(floor(end/2))*1.2,'标准2和3','rotation', rotation_ang)
hold off;
% loglog(nzvsalpha(1,:), CAP(1,:),'LineWidth',1.5);
% loglog(nzvsalpha(2,:), CAP(2,:),'LineWidth',1.5);
% loglog(nzvsalpha(3,:), CAP(3,:),'LineWidth',1.5);
% loglog(nzvsalpha(4,:), CAP(4,:),'LineWidth',1.5);

