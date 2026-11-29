function   Vc = Vat2Vc(Altitude, Vat)

% Vc  为表空速，m/s
% Vat 为真空速，m/s
% Altitude 为海拔高度（小于 11000m )

% Vc^2 * rho0 = Vat^2 * Density 

eta = 1 - 2.25577e-5*Altitude;
zta = eta^4.25588;

Density =1.225*zta;  % 当地密度

rho0 = 1.225; % 海平面密度

Vc = sqrt(Vat.^2 .* Density ./ rho0);
end
