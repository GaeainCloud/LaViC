
%% 俯仰通道
ixi.y = ones(length(A_trim),length(V_trim))*NaN;
ikp.y = ones(length(A_trim),length(V_trim))*NaN;
for i = 1:5
for j = 1:8
%角速率
num = TL_ntc{i,1}(j*6-5,1:4);
den = TL_ntc{i,1}(j*6,1:4);
ia = num(2);
ib = num(3);
ic = den(2);
id = den(3);
ixi.y(i,j) = ic/2/id^0.5;

y_xi = @(x) (ic-x*ia)/2/(id-x*ib)^0.5;
f_xi = @(x) (ic-x*ia)/2/(id-x*ib)^0.5 - 1.0;
% xik =(ic-kp*ia)/2/(id-kp*ib)^0.5;
% figure(1);
% fplot(y_xi,[0 10]);
% grid on;
options = optimoptions('fsolve','Display','off');
[ikp.y(i,j),fval,exitflag,output] = fsolve(f_xi,1,options);

end
end

%% 滚转通道
ixi.x = ones(length(A_trim),length(V_trim))*NaN;
ikp.x = ones(length(A_trim),length(V_trim))*NaN;
for i = 1:5
for j = 1:8
%角速率
num = TL_ntc{i,1}(j*6-3,5:8);
den = TL_ntc{i,1}(j*6-2,5:8);
ia = num(2);
ib = num(3);
ic = den(2);
id = den(3);
ixi.x(i,j) = ic/2/id^0.5;

y_xi = @(x) (ic-x*ia)/2/(id-x*ib)^0.5;
f_xi = @(x) (ic-x*ia)/2/(id-x*ib)^0.5 - 0.707;
% xik =(ic-kp*ia)/2/(id-kp*ib)^0.5;
% figure(1);
% fplot(y_xi,[-1 10]);
% grid on;
options = optimoptions('fsolve','Display','off');
[ikp.x(i,j),fval,exitflag,output] = fsolve(f_xi,1,options);

end
end
%% 偏航通道
ixi.z = ones(length(A_trim),length(V_trim))*NaN;
ikp.z = ones(length(A_trim),length(V_trim))*NaN;
for i = 1:5
for j = 1:8
%角速率
num = TL_ntc{i,1}(j*6-1,5:8);
den = TL_ntc{i,1}(j*6,5:8);
ia = num(2);
ib = num(3);
ic = den(2);
id = den(3);
ixi.z(i,j) = ic/2/id^0.5;

y_xi = @(x) (ic-x*ia)/2/(id-x*ib)^0.5;
f_xi = @(x) (ic-x*ia)/2/(id-x*ib)^0.5 - 0.707;
% xik =(ic-kp*ia)/2/(id-kp*ib)^0.5;
% figure(1);
% fplot(y_xi,[0 10]);
% grid on;
options = optimoptions('fsolve','Display','off');
[ikp.z(i,j),fval,exitflag,output] = fsolve(f_xi,1,options);

end
end
clear num den ia ib ic id y_xi f_xi;
clear options fval exitflag output;