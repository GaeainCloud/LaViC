function g = getg(Altitude, Lat)
% WGS84
wgs_a             = 6378137.0;
wgs_inv_f         = 298.257223563;
wgs_omega_default = 7292115.0e-11;
wgs_gm_default    = 3986004.418e+8;
wgs_gamma_e       = 9.7803253359;
wgs_k             = 0.00193185265241;
wgs_e2            = 6.69437999014e-3;
wgs_b             = 6356752.3142;
%
if  Altitude < 0.
    Altitude = 0;
elseif Altitude > 200000.
    Altitude = 200000.;
end
%
sinlam   = sin(Lat/(180/pi));
sin2lam  = sinlam*sinlam;
%
gamma_ts = wgs_gamma_e * ( 1.0 + wgs_k * sin2lam ) / ( sqrt (1.0 - wgs_e2 * sin2lam ) );
%
m = wgs_a * wgs_a * wgs_b * wgs_omega_default * wgs_omega_default / wgs_gm_default;
%
g = gamma_ts*( 1.0 - 2.0 * ( 1.0 + 1.0 / wgs_inv_f + m - 2.0 * sin2lam / wgs_inv_f ) * Altitude / wgs_a + 3.0 * Altitude * Altitude / (wgs_a * wgs_a) );
end
