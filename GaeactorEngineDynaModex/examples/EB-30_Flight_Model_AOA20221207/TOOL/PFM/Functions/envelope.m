%% 输入条件
%气动数据
%最大升力系数
aeroH   = [0 12000 20000 25000];
CLmax_H = [1.6351 1.6374 1.6449 1.6449];
%CD插值
aeroALF = -4:1:8;
aeroCL  = [0.3490 	0.4580 	0.5670 	0.6760 	0.7840 	0.8930 	1.0010 	1.1080 	1.2160 	1.3220 	1.4280 	1.5340 	1.6390];
CD_CL_H = [0.0149 	0.0157 	0.0167 	0.0181 	0.0198 	0.0217 	0.0239 	0.0265 	0.0293 	0.0324 	0.0357 	0.0393 	0.0432; 
           0.0162 	0.0170 	0.0181 	0.0194 	0.0211 	0.0231 	0.0253 	0.0278 	0.0306 	0.0337 	0.0371 	0.0407 	0.0446; 
           0.0184 	0.0192 	0.0203 	0.0217 	0.0233 	0.0253 	0.0276 	0.0301 	0.0330 	0.0361 	0.0395 	0.0431 	0.0470;
           0.0184 	0.0192 	0.0203 	0.0217 	0.0233 	0.0253 	0.0276 	0.0301 	0.0330 	0.0361 	0.0395 	0.0431 	0.0470];
        
CDt_CL_H= [0.0197 	0.0205 	0.0216 	0.0229 	0.0246 	0.0265 	0.0288 	0.0313 	0.0341 	0.0372 	0.0405 	0.0441 	0.0480; 
           0.0212 	0.0219 	0.0230 	0.0244 	0.0260 	0.0280 	0.0302 	0.0328 	0.0356 	0.0387 	0.0420 	0.0456 	0.0495; 
           0.0234 	0.0241 	0.0252 	0.0266 	0.0283 	0.0302 	0.0325 	0.0351 	0.0379 	0.0410 	0.0444 	0.0481 	0.0520;
           0.0234 	0.0241 	0.0252 	0.0266 	0.0283 	0.0302 	0.0325 	0.0351 	0.0379 	0.0410 	0.0444 	0.0481 	0.0520];
%动力数据
%推力限制
V_A = cell(6,1);
FT_A= cell(6,1);
%0km
V_A{1,1}  = [0.0 6.8 10.2 13.6 17 20.4 27.2 120];
FT_A{1,1} = [100 79  68.3 62  57 41.2 26.9 26.9];
%4km
V_A{2,1}  = [0.0 6.5 9.5 13 19.5 26 32.5 120];
FT_A{2,1} = [100 81.3 75.1 66.9 44.1 30.9 21.8 21.8];
%8km
V_A{3,1}  = [0.0 9.2 15.4 21.6 27.7 33.9 40.1 120];
FT_A{3,1} = [90 74.6 54.3 39.5 29.3 21.4 15.1 15.1];
%12km
V_A{4,1}  = [0.0 8.9 15.0 21.6 27.7 33.9 40.1 120];
FT_A{4,1} = [80 63.1 52.8 39.2 30.1 23.1 16.9 16.9];
%16km
V_A{5,1}  = [0.0 11.8 17.7 26.6 35.4 47.2 120];
FT_A{5,1} = [70 50.2 43.6 31.3 22.8 14.4 14.4];
%20km
V_A{6,1}  = [0.0 14.8 19.0 23.6 29.5 41.3 53.1 120];
FT_A{6,1} = [60 39.6 37.6 33.0 27.5 18.5 13.0 13.0];
%25km
V_A{7,1}  = [0.0 15.0 20.0 25.0 30.0 35.0 40.0 45.0 50.0 55.0 120];
FT_A{7,1} = [50 30.6 30.1 27.7 24.6 22.2 19.5 17.5 15.3 13.4 13.4];

% 基本参数
mass = 530;
S = 96.75;
Hlist = [0 4000 8000 12000 16000 20000 25000];
n = length(Hlist);

%% 速度性能
VMIN = ones(n,1)*NaN;
VcMIN = ones(n,1)*NaN;
VMAX = ones(n,1)*NaN;
VcMAX = ones(n,1)*NaN;
VMAXt = ones(n,1)*NaN;
VcMAXt = ones(n,1)*NaN;
CL_s   = ones(n,1)*NaN;
CLt_s  = ones(n,1)*NaN;
Thr_D  = ones(n,1)*NaN;
Thr_Dt = ones(n,1)*NaN;

for i = 1:n
    Hrho    = getrho(Hlist(i));
    Hg      = getg(Hlist(i),40);
    CLmax   = interp1(aeroH,CLmax_H,Hlist(i),'linear','extrap');
    Vmin    = sqrt(Hg*mass/(0.5*Hrho*S*CLmax));
    VMIN(i) = Vmin;
    VcMIN(i)=Vat2Vc(Hlist(i),VMIN(i));
    V1 = 0;
    V2 = 200;
    %层流阻力
    while V2-V1 > 0.01
        Vmax = (V1+V2)/2;
        CL   = Hg*mass/(0.5*Hrho*Vmax^2*S);
        if CL<0.3490
            V2=Vmax;
            continue;
        end
        if CL>1.6390
            V1=Vmax;
            continue;
        end
        CD   = interp2(aeroCL,aeroH,CD_CL_H,CL,Hlist(i));
        D    = 0.5*Hrho*Vmax^2*S*CD;
        Thr  = interp1(V_A{i,1},FT_A{i,1},Vmax)*6;
        if D>Thr
            V2=Vmax;
        else
            V1=Vmax;
        end
    end
    CL_s(i) = CL;
    Thr_D(i)=Thr-D;
    VMAX(i) = Vmax;
    VcMAX(i)=Vat2Vc(Hlist(i),VMAX(i));
    %湍流阻力
    V1 = 0;
    V2 = 200;
    while V2-V1 > 0.01
        Vmaxt = (V1+V2)/2;
        CL   = Hg*mass/(0.5*Hrho*Vmaxt^2*S);
        if CL<0.3490
            V2=Vmaxt;
            continue;
        end
        if CL>1.6390
            V1=Vmaxt;
            continue;
        end
        CDt  = interp2(aeroCL,aeroH,CDt_CL_H,CL,Hlist(i));
        Dt   = 0.5*Hrho*Vmaxt^2*S*CDt;
        Thr  = interp1(V_A{i,1},FT_A{i,1},Vmaxt)*6;
        if Dt>Thr
            V2=Vmaxt;
        else
            V1=Vmaxt;
        end
    end
    CLt_s(i) = CL;
    Thr_Dt(i)=Thr-Dt;
    VMAXt(i) = Vmaxt;
    VcMAXt(i)=Vat2Vc(Hlist(i),VMAXt(i));
end
%% 爬升性能
% 层流阻力
Vu = cell(6,1);
RCmax = ones(6,1)*NaN;
RCVat = ones(6,1)*NaN;
RCVc = ones(6,1)*NaN;
RCgama = ones(6,1)*NaN;
RCalf  = ones(6,1)*NaN;
for i = 1:n-1
    Hrho    = getrho(Hlist(i));
    Hg      = getg(Hlist(i),40);
    Vvec = VMIN(i):0.01:VMAX(i);
    m = length(Vvec);
    Vu{i,1} = ones(1,m)*NaN;
    ALF = ones(1,m)*NaN;
    for j = 1:m
        Thr = interp1(V_A{i,1},FT_A{i,1},Vvec(j))*6;
        CL = Hg*mass/(0.5*Hrho*Vvec(j)^2*S);
        if CL<0.3490
            CL=0.3490;
        end
        if CL>1.6390
            CL=1.6390;
        end
        CD  = interp2(aeroCL,aeroH,CD_CL_H,CL,Hlist(i));
        ALF(j) = interp1(aeroCL,aeroALF,CL);
        sy  = (Thr*cos(ALF(j)/57.3)-0.5*Hrho*Vvec(j)^2*S*CD)/(Hg*mass);
        Vu{i,1}(1,j) = Vvec(j)*sy;
    end
    [M,N]=max(Vu{i,1});
    RCmax(i) = M;
    RCVat(i) = Vvec(N);
    RCVc(i)  = Vat2Vc(Hlist(i),RCVat(i));   
    RCalf(i)  = ALF(N);
    RCgama(i) = asin(M/Vvec(N))*57.3;
end
% 湍流阻力
Vu = cell(6,1);
RCtmax = ones(6,1)*NaN;
RCtVat = ones(6,1)*NaN;
RCtVc = ones(6,1)*NaN;
RCtgama = ones(6,1)*NaN;
RCtalf  = ones(6,1)*NaN;
for i = 1:n-1
    Hrho    = getrho(Hlist(i));
    Hg      = getg(Hlist(i),40);
    Vvec = VMIN(i):0.01:VMAXt(i);
    m = length(Vvec);
    Vu{i,1} = ones(1,m)*NaN;
    ALF = ones(1,m)*NaN;
    for j = 1:m
        Thr = interp1(V_A{i,1},FT_A{i,1},Vvec(j))*6;
        CL = Hg*mass/(0.5*Hrho*Vvec(j)^2*S);
        if CL<0.3490
            CL=0.3490;
        end
        if CL>1.6390
            CL=1.6390;
        end
        CDt  = interp2(aeroCL,aeroH,CDt_CL_H,CL,Hlist(i));
        ALF(j) = interp1(aeroCL,aeroALF,CL);
        sy  = (Thr*cos(ALF(j)/57.3)-0.5*Hrho*Vvec(j)^2*S*CDt)/(Hg*mass);
        Vu{i,1}(1,j) = Vvec(j)*sy;
    end
    [M,N]=max(Vu{i,1});
    RCtmax(i) = M;
    RCtVat(i) = Vvec(N);
    RCtVc(i)  = Vat2Vc(Hlist(i),RCtVat(i));   
    RCtalf(i)  = ALF(N);
    RCtgama(i) = asin(M/Vvec(N))*57.3;
end
 
%% 飞行包线图
%层流阻力
figure(1);
lineV = [(VMIN(1:6,1))' (VMAX(6:-1:1,1))'];
lineH = [0:4:20 20:-4:0];
plot((VMIN(1:6,1))',0:4:20,'LineWidth',2.0,'Color','r')
grid on; hold on;
set(gca,'Xlim',[5 40]);
set(gca,'Ylim',[0 25]);
xlabel('Vat(m/s)');
ylabel('Alt(km)');
plot((VMAX(6:-1:1,1))',20:-4:0,'LineWidth',2.0,'Color','b');
plot(RCVat,0:4:20,'LineWidth',1.0,'Color','g')
%湍流阻力
plot((VMAXt(6:-1:1,1))',20:-4:0,'LineWidth',2.0,'Color','k');
plot(RCtVat,0:4:20,'LineWidth',1.0,'Color','c')
legend('Vmin','Vmax(层流)','VRCmax(层流)','Vmax(湍流)','VRCmax(湍流)','Location','best');
plot([VMIN(6) VMAX(6)],[20 20],'LineWidth',1.0,'Color','m');




