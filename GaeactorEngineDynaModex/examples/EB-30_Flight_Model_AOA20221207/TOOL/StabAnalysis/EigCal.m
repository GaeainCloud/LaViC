%%
% syms eps wn
% eig_real = 0.0005;
% eig_imag = 0;
% 
% sol = solve([-eps*wn == eig_real, wn*sqrt(1-eps^2) == eig_imag]);
% 
% t12 = -log(2)/eig_real;
% T = 2*pi/eig_imag
% N12 = t12/T;;

%% YH
% t = 0:0.1:5;
% N = length(t);
% 
% V = 8;
% S = 20;
% b = 20;
% Clda = -1.12e-3;
% Clp = -0.725308;
% Ixx = 1386.8;
% Rudder = -6.28;
% 
% V = 8;
% q = 0.5*1.225*V.^2;
% Lda = Clda * q * S * b / Ixx; 
% Lp = Clp * q * S * b *b / V/ 2 / Ixx;
% pt = -Lda/Lp*(1-exp(Lp.* t))*57.3*-30.*(1-exp(Rudder.*t));
% rollt = -Lda/Lp*(t+1/Lp*(1-exp(Lp.* t)))*57.3*-30.*(1-exp(Rudder.*t));
% 
% 
% figure(1)
% plot(t,pt)
% xlabel('t(s)')
% ylabel('p(°/s)')
% 
% figure(2)
% plot(t,rollt)
% xlabel('t(s)')
% ylabel('\phi(°)')

t = 0:0.1:5;
N = length(t);

V = 8:15;
S = 96.75;
b = 52;
Clda = -0.0966;
Clp   = -0.7922 ;
Ixx = 110143;

Vnum = size(V,2);
tnum = size(t,2);
pt = ones(Vnum,tnum);
rollt = ones(Vnum,tnum);
lengendstr = {'V = 8m/s','V = 9m/s','V = 10m/s','V = 11m/s', 'V = 12m/s','V = 13m/s','V = 14m/s', 'V = 15m/s'};
for i=1:Vnum
    q = 0.5*1.225*V(i).^2;
    Lda = Clda * q * S * b / Ixx; 
    Lp = Clp * q * S * b *b / V(i)/ 2 / Ixx;
    pt(i,:) = -Lda/Lp*(1-exp(Lp.* t))*57.3;%*-30.*(1-exp(Rudder.*t));
    rollt(i,:) = -Lda/Lp*(t+1/Lp*(1-exp(Lp.* t)))*57.3;%*-30.*(1-exp(Rudder.*t));
end

figure(1)

plot(t,pt,'LineWidth',2)
xlabel('t(s)')
ylabel('滚转角速率p(°/s)')
legend(lengendstr);
grid;
axis([0 5  -4.5 0]);
title('Alt = 1300m');
hold on;

% figure(2)
% plot(t,rollt,'LineWidth',2)
% xlabel('t(s)')
% ylabel('\phi(°)')


% %% XC150
% t = 0:0.1:2;
% N = length(t);
% V = 31;
% q = 0.5*1.225*V^2;
% S = 3.077;
% b = 6.9;
% Clda = -1.2e-3;
% Clp = -0.577027527;
% 
% 
% Ixx = 178.692;
% Rudder = -6.28;
% Lda = Clda * q * S * b / Ixx; 
% Lp = Clp * q * S * b *b / V / 2 / Ixx;
% pt = -Lda/Lp*(1-exp(Lp.* t))*57.3*-30.*(1-exp(Rudder.*t));
% rollt = -Lda/Lp*(t+1/Lp*(1-exp(Lp.* t)))*57.3*-30.*(1-exp(Rudder.*t));
% 
% figure(1)
% plot(t,pt,'LineWidth',2)
% xlabel('t(s)')
% ylabel('p(°/s)')
% grid on
% 
% figure(2)
% plot(t,rollt,'LineWidth',2)
% xlabel('t(s)')
% ylabel('\phi(°)')
% grid on
% 
% %% AH
% t = 0:0.1:4;
% N = length(t);
% V = 42;
% q = 0.5*1.225*V^2;
% S = 1.08;
% b = 3.6;
% Clda = -1.3e-3;
% Clp = -0.6;
% Ixx = 52;
% Rudder = -6.28*1.5;
% Lda = Clda * q * S * b / Ixx; 
% Lp = Clp * q * S * b *b / V / 2 / Ixx;
% pt = -Lda/Lp*(1-exp(Lp.* t))*57.3*-30.*(1-exp(Rudder.*t));
% rollt = -Lda/Lp*(t+1/Lp*(1-exp(Lp.* t)))*57.3*-30.*(1-exp(Rudder.*t));
% 
% figure(1)
% plot(t,pt)
% xlabel('t(s)')
% ylabel('p(°/s)')
% 
% figure(2)
% plot(t,rollt)
% xlabel('t(s)')
% ylabel('\phi(°)')
% 
% %% XC25
% t = 0:0.1:2;
% N = length(t);
% V = 20;
% q = 0.5*1.225*V^2;
% S = 1.3;
% b = 4.5;
% Clda = -1.1e-3;
% Clp = -0.56;
% Ixx = 13.57;
% Rudder = -6.28;
% Lda = Clda * q * S * b / Ixx; 
% Lp = Clp * q * S * b *b / V / 2 / Ixx;
% pt = -Lda/Lp*(1-exp(Lp.* t))*57.3*-30.*(1-exp(Rudder.*t));
% rollt = -Lda/Lp*(t+1/Lp*(1-exp(Lp.* t)))*57.3*-30.*(1-exp(Rudder.*t));
% 
% figure(1)
% plot(t,pt)
% xlabel('t(s)')
% ylabel('p(°/s)')
% 
% figure(2)
% plot(t,rollt)
% xlabel('t(s)')
% ylabel('\phi(°)')

% %% CAP
% n_a = logspace(0,2);
% wn = sqrt(10*n_a);
% rotation_ang = atan((wn(end)-wn(1))/(n_a(end)-n_a(1)))*57.3;
% 
% loglog(n_a, wn,'Color',[0 0 0],'LineWidth',1.5)
% text(n_a(1:end-1), wn(1:end-1)*1.14, '|', 'rotation', -20)
% grid on
% hold on
% text(n_a(end), wn(end),'10.0')
% text(n_a(floor(end/2)), wn(floor(end/2))*0.85,'标准2','rotation', rotation_ang)
% text(n_a(end), wn(end)*1.8, '($\frac{w^2_{nsp}}{\Delta n/\Delta\alpha}$)','interpreter', 'latex')
% 
% wn = sqrt(3.6*n_a);
% loglog(n_a, wn,'Color',[0 0 0],'LineWidth',1.5)
% text(n_a(1:end-1), wn(1:end-1)*1.14, '|', 'rotation', -20)
% text(n_a(end), wn(end),'3.6')
% text(n_a(floor(end/2)), wn(floor(end/2))*0.85,'标准1','rotation', rotation_ang)
% 
% wn = sqrt(0.085*n_a);
% loglog(n_a, wn,'Color',[0 0 0],'LineWidth',1.5)
% text(n_a(1:end-1), wn(1:end-1)*0.98, '|', 'rotation', -20)
% text(n_a(end), wn(end),'0.085')
% text(n_a(floor(end/2)), wn(floor(end/2))*1.2,'标准1','rotation', rotation_ang)
% 
% wn = sqrt(0.038*n_a);
% loglog(n_a, wn,'Color',[0 0 0],'LineWidth',1.5)
% text(n_a(1:end-1), wn(1:end-1)*0.98, '|', 'rotation', -20)
% text(n_a(end), wn(end),'0.038')
% text(n_a(floor(end/2)), wn(floor(end/2))*1.2,'标准2和3','rotation', rotation_ang)
% 
% loglog(nzvsalpha', CAP','s-','LineWidth',1.5);
% 
% xlabel('\Deltan/\Delta\alpha(1-rad)')
% ylabel('rad/s')