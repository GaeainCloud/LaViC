function Smag = getMag(S)
Smag=abs(S); %回波幅度
sm=max(max(Smag)); 
sn=min(min(Smag)); 
Smag=255*(Smag-sn)/(sm-sn);
end

