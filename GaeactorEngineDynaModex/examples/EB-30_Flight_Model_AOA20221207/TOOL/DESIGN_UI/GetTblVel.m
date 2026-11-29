function TVel   = GetTblVel(VAlt,VVel,NAuto_Alt,NAuto_Vel,TempGround)

VQbar       = 0.5*1.225*VVel.*VVel;
TVel        = zeros(NAuto_Alt,NAuto_Vel);
% 等速压高度计算
for i=1:NAuto_Alt
    Alt         = VAlt(i);
    TempCoef  	= exp(-Alt/3000);
   	tempratrue 	= AtmosphereTs(Alt) + TempCoef*(TempGround-15);
    [rho]       = density_temp(Alt,tempratrue);
    TVel(i,:)   = sqrt(2*VQbar/rho);
end