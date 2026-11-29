
warning off;
r2d = 180/pi;
Ze  = -500;
Vt0 = 11;
phi0    = 0/r2d;
theta0  = 1.53/r2d;
% Gama    = 0/r2d; 
Alpha   = 1.53/r2d;
Beta    = 0.0/r2d;
% Nzw     = 1;
% re0   	= 0/r2d;
u0      = Vt0*cos(Beta)*cos(Alpha);
v0      = Vt0*sin(Beta);
w0      = Vt0*cos(Beta)*sin(Alpha);
TrmLn.uvw0      = [u0;v0;w0];
TrmLn.xyz0      = [0;0;Ze];
TrmLn.pqr0      = [0;0;0];
TrmLn.euler0    = [phi0;theta0;0];

sim('YH10FixLinModel_t.slx');
it = 0:0.005:5;
figure;
plot(it,so_phi,'LineWidth',1.5)
grid on;
xlabel('Ê±¼ä(s)');
ylabel('¹ö×ª½Ç(deg)');
figure;
plot(it,so_p,'LineWidth',1.5)