function [NxL,NxR]  = lookup_1d(x,Vx,Numx,riseorfall)
% 1维非等间距自变量插值
%% 确定插值点位置，对分法
NxL         = 1;
NxR         = Numx;
NSearchMax  = 10000;
i           = 0;
% 递增或递减 都做成递增
x           = riseorfall*x;
Vx          = riseorfall*Vx;
if(x<Vx(1))
    x=Vx(1);
end
if(x>Vx(Numx))
    x=Vx(Numx);
end
%
for i=1:NSearchMax
    Nx  = floor(0.5*(NxL+NxR));
    if x>=Vx(Nx) && x<=Vx(Nx+1)
        NxL     = Nx;
        NxR     = Nx+1;
        break;
    end
    
    if x>Vx(Nx)
        NxL = Nx;
    end
    
    if x<Vx(Nx)
        NxR = Nx;
    end
end
%
if i==NSearchMax
    error('can not find the mid point, maybe Vx is not homogenous!');
end
