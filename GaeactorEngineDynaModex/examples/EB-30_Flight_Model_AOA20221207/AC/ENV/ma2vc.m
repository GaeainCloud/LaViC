function [QC,VC] = ma2vc(MACH,SOUND,PRE)
%                               m/s  pa
P0 = 10332.27*9.81;
A0 = 340.43;
FM  = MACH;
PP0 = PRE/P0;

if FM <0.001
    QC=0;
    VC=0;
else
    if FM > 1
        Q1=(166.921*FM^7/(7*FM*FM-1.0)^2.5-1.0)*PP0;
    else
        Q1=((1.0+0.2*FM*FM)^3.5-1.0)*PP0;
    end

    if Q1<=0.892929
        VC=A0*sqrt(5.*((Q1+1.)^(2./7)-1.));
    else
        Q2=Q1;
        GG=(Q2+1.)/166.921;
        VC0=FM*SOUND/A0;
        EM2=7.*VC0*VC0-1.;
        VC1=VC0-EM2*((VC0^7-GG*EM2^2.5)/(7.*VC0^6*(2.*VC0*VC0-1.)));

        k=0;
        while (abs(VC1-VC0)>1.E-5) && (k<5)
            VC0=VC1;
            EM2=7.*VC0*VC0-1.;
            VC1=VC0-EM2*((VC0^7-GG*EM2^2.5)/(7.*VC0^6*(2.*VC0*VC0-1.)));
            k=k+1;
        end
        VC=VC1*A0;
    end
    QC = Q1 * P0;
    VC = VC * 3.6;
end
return