function [ wn, zeta ] = pole2damp( Re,Im )

% Re = -wn*eta
% Im = +-wn*sqrt(eta2 - 1)

wn = sqrt(Re.^2 + Im.^2);
zeta = abs(Re)./ wn;

end

