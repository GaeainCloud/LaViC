function   Vat = Vc2Vat(Altitude, Vc)
% Vc  为表空速，m/s
% Vat 为真空速，m/s
% Altitude 为海拔高度（小于 11000m )
if (Altitude < 11000.)
    eta = 1. - 2.25577e-5*Altitude;
    zta = eta.^4.25588;
elseif (Altitude < 20000.)
    eta = .7518653;
    zta = exp(0.5208046 - 1.576885e-4 * Altitude);
elseif (Altitude < 32000.)
    eta = .7518653*(1.+4.61574e-6*(Altitude-20000.));
    zta_20 = 0.071865037;
    zta = zta_20*(1.+4.61574e-6*(Altitude-20000.)).^(-35.1632);
elseif (Altitude < 47000.)
    eta = .7935103*(1.+1.22458e-5*(Altitude-32000.));
    zta_32 = 0.010795897;
    zta = zta_32*(1.+1.22458e-5*(Altitude-32000.)).^(-13.20115);
elseif (Altitude < 51000.)
    eta = .939267826;
    zta = exp(-0.822103547-1.262266e-4*Altitude);
else
    eta = .939267826*(1.-1.03455e-5*(Altitude-51000.));
    zta_51 = 0.000703347;
    zta = zta_51*(1.-1.03455e-5*(Altitude-51000.)).^(11.20115);
end

rho0    = 1.225;      % 海平面密度
Density = rho0*zta;  % 当地密度
% Vc^2 * rho0 = Vat^2 * Density
Vat = sqrt(Vc.^2 .* rho0 ./ Density);
end
