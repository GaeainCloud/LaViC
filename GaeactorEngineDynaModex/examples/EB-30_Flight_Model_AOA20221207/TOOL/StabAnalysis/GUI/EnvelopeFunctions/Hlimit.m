function [Hlim,VvMAX,Vc]=Hlimit(CLmax,W,S,Pmax0,Pelec,eta,delta_h)
%升限计算函数，输出值为不同海拔高度对应的最大爬升率及爬升速度
Hlim=[];
VvMAX=[];
Vc=[];
for h=0:delta_h:10000
    irho=CalDens(h);
    K=KCal(CLmax);
    V=sqrt(9.8*W/(0.5*irho*S*CLmax));
    Vvmax=(Power(Pmax0,h)-Pelec)*(eta*0.9)*1000/(9.8*W)-V/K;
    if Vvmax<=0.5
        break;
    end
    [VvMAX]=[VvMAX,Vvmax];
    [Hlim]=[Hlim,h];
    [Vc]=[Vc,V];
end
end