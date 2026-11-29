function [rho, asd, gr,Temp,P]=CalDens(attd)
%大气状态计算函数
%! DONE: ARRAYize attd, rho, asd, gr
n=length(attd);
rho=zeros(1,n);
asd=zeros(1,n);
gr=zeros(1,n);
% if length(attd)>1
%     fprintf('there are more than 1 parameter in attd\n');
%     return
% end
    
R_e     =  6353766 ;                   %!(m)
H_p_ref =  0.      ;                   %!(m)
T_ref   =  288.2   ;                   %!(K)
dtdh    = -0.00651 ;                   %!(K/m)
P_ref   =  101324  ;                   %!(K/m2)
gama    =  1.4     ;
R       =  287.053 ;                   %!(J/kg*K)

H=attd*R_e./(attd+R_e);

H_p=H ;

Temp=T_ref+dtdh*(H_p-H_p_ref);

gr=9.806./((1+(H/1941887)).^2);

P=P_ref*(Temp/T_ref).^(-gr/(R*dtdh));

asd=sqrt(gama*R*Temp);

rho=P./(R.*Temp);
end

