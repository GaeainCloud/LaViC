function   SoS = getSoS(Altitude)
%20km以下高度
    eta = 1. - 2.25577e-5*Altitude;
    SoS = 340.294*sqrt(eta);
    SoS(SoS<295.0695)=295.0695;
end

