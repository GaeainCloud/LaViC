function   [T,SoS,P0,Density]=Atmosphere76(Altitude, g)
if (Altitude < 11000.)
    eta = 1. - 2.25577e-5*Altitude;
    zta = eta^4.25588;
    SoS = 340.294*sqrt(eta);
elseif (Altitude < 20000.)
    eta = .7518653;
    zta = exp(0.5208046 - 1.576885e-4 * Altitude);
    SoS = 295.0695;
elseif (Altitude < 32000.)
    eta = .7518653*(1.+4.61574e-6*(Altitude-20000.));
    zta_20 = 0.071865037;
    zta = zta_20*(1.+4.61574e-6*(Altitude-20000.))^(-35.1632);
    SoS = 340.294*sqrt(eta);
elseif (Altitude < 47000.)
    eta = .7935103*(1.+1.22458e-5*(Altitude-32000.));
    zta_32 = 0.010795897;
    zta = zta_32*(1.+1.22458e-5*(Altitude-32000.))^(-13.20115);
    SoS = 340.294*sqrt(eta);
elseif (Altitude < 51000.)
    eta = .939267826;
    zta = exp(-0.822103547-1.262266e-4*Altitude);
    SoS = 329.79876;
else
    eta = .939267826*(1.-1.03455e-5*(Altitude-51000.));
    zta_51 = 0.000703347;
    zta = zta_51*(1.-1.03455e-5*(Altitude-51000.))^(11.20115);
    SoS = 340.294*sqrt(eta);
end

T = 0;
Density =1.225*zta;
% P0 =101325*eta*zta;
P0 =10332.27*eta*zta*g;
end