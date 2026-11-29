% Vomega = [0:100:6000];
% N   = length(Vomega);
% Vxx = zeros(1,N);
% eng_info.Trq_damp(1)    = 0.04;
% eng_info.Trq_damp(2)    = -5e-5;
% % eng_info.Trq_damp(1)    = 0.005;
% % eng_info.Trq_damp(2)    = 6e-6;
% for i=1:N
%     omega   = 0.104719755119660*Vomega(i);
%     Vxx(i)  = eng_info.Trq_damp(1)*omega + omega*omega*eng_info.Trq_damp(2);
% end
% plot(Vomega,Vxx)


kappa   = 1.4;
n       = 5500;
Z       = 4;
V_h     = 1211*1e-6;
phi_c   = 0.95;
tao     = 4;
m_c   	= n*Z*V_h*phi_c/(30*tao)*1.225;
R       = 8.314*34;
T0      = 273+15;
pai_c   = 1.1;
yita_c  = 0.7;
% Mc      = 30*m_c*R*T0*(pai_c^temp_kappa-1)/(yita_c*pi*n)
temp_kappa  = kappa/(kappa-1);
Mc      = temp_kappa*30*m_c*R*T0*(pai_c^(temp_kappa)-1)/(yita_c*pi*n)
T1      = T0*(1+(pai_c^(1/temp_kappa)-1)/yita_c)