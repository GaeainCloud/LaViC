function [is_inside,theta] = IsInEnvelope(Vel,Alt)
global PFM
is_inside   = 1;
dVeln    	= (Vel - PFM.Vel_org)/PFM.VelCeil;
daltn     	= Alt/PFM.AltCeil;
R           = sqrt(daltn*daltn + dVeln*dVeln);
theta     	= atan2(daltn,dVeln);
REnvlp   	= interp1 (PFM.VThtEnvlp,PFM.VREnvlp,theta);

if( R > REnvlp + 0.01)
    is_inside  = 0;
end