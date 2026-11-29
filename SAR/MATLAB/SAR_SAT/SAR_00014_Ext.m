close all; clear all; clc;

%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
%                                      三点目标(A,B,C)小斜视角下的星载雷达仿真
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
Rc=6e5; %景中心斜距
Vr=7560; %雷达有效速度
Tr=3e-6; %发射脉冲时宽 
Kr=30e12; %距离调频率
f0=3.2e9; %雷达工作频率
deltaF=200; %多普勒带宽
Fr=1e8; %距离向采样率
Fa=500; %方位向采样率
Na=512; %距离线数
Nr=512; %距离线采样点数
thetaC=1*pi/180; %波速中心斜视角
R0=Rc*cos(thetaC); %最短斜距
etaC=-Rc*sin(thetaC)/Vr; %波束中心偏移时间
c=3e8; %光速 
lamda=c/f0; %波长
fc=2*Vr*sin(thetaC)/lamda; %多普勒中心频率
betaBW=deltaF*lamda/(2*Vr*cos(thetaC)); %方位向波束宽度
%%--------------------------------------------------------------------------------------------------------------
tau=linspace(2*Rc/c-0.5*Nr/Fr,2*Rc/c+0.5*Nr/Fr-1/Fr,Nr); %距离时间   等间距一维数组  个数为Nr-1 
ftau=linspace(-Fr/2,Fr/2-Fr/Nr,Nr); %距离频率
eta=linspace(-0.5*Na/Fa,0.5*Na/Fa-1/Fa,Na); %方位时间  坐标 距离单元 单位意思
feta=linspace(fc-Fa/2,fc+Fa/2-Fa/Na,Na); %方位频率
%%--------------------------------------------------------------------------------------------------------------
% Ntar=4; %目标个数
% Ptar=[R0-50,-50,1;R0-50,50,1;R0+100,100,1; R0, 0, 1]; %点目标（距离向坐标，方位向坐标，后向散射系数）
load ArleighBurkeClassDestroyer_diffraction_projection_points.txt;
Ptar = ArleighBurkeClassDestroyer_diffraction_projection_points;
Ptar(:, 1) = Ptar(:, 1) + R0;
Ntar = length(Ptar(:, 1));

% Ntar=1; %目标个数
% Ptar=[R0,0,1]; %点目标（距离向坐标，方位向坐标，后向散射系数）
%%--------------------------------------------------------------------------------------------------------------
S=zeros(Na,Nr); %正交解调后的回波复信号     生成全零数组
eta_m=eta'*ones(1,Nr); %扩充为矩阵  方位时间矩阵
tau_m=ones(Na,1)*tau;  %扩充为矩阵   距离时间矩阵
for i=1:Ntar           %生成点目标回波信号强度模型  信号强度与方位向波束方向图有关  
    Reta=sqrt(Ptar(i,1)^2+(Vr*eta_m-Ptar(i,1)*tan(thetaC)-Ptar(i,2)).^2); %斜距矩阵,波束前视
    Wa=sinc(0.886*atan((Vr*eta_m-Ptar(i,2))/Ptar(i,1))/betaBW).^2; %双程波束方向图，波束前视
    S=S+Ptar(i,3)*Wa.*exp(1i*(pi*Kr*(tau_m-2*Reta/c).^2-4*pi*Reta/lamda)).*(abs(tau_m-2*Reta/c)<Tr/2);  %点目标信号模型式
    i
end

%%--------------------------------------------------------------------------------------------------------------
Smag=abs(S); %回波幅度  取模值  
sm=max(max(Smag)); 
sn=min(min(Smag)); 
Smag=255*(Smag-sn)/(sm-sn);  %归一化  0~255 
figure();
subplot(3,2,1);
imagesc(tau*c/2,eta*Vr,-Smag),colormap(gray)  % imagesc(A) 将矩阵A中的元素数值按大小转化为不同颜色，并在坐标轴对应位置处以这种颜色染色
xlabel('斜距坐标(m)'),
ylabel('平台坐标(m)'),
title('(a)原始回波幅度');  %原始回波幅度图
%%--------------------------------------------------------------------------------------------------------------
%距离压缩
%conj  求复数的共轭   fftshift 将零频点移到频谱的中间 fft  快速傅里叶变换
kaiser_v = kaiser(Nr,2.5);
ht_rc=kaiser_v'.*exp(1i*pi*Kr*(tau-2*Rc/c).^2).*(abs(tau-2*Rc/c)<Tr/2); %时域加窗的匹配滤波器  三种匹配滤波器实现方式 
Hf_rc=conj(fftshift(fft(fftshift(ht_rc)))); %转化到频域 并作复共轭变换  fftshift() 默认做行的对换
Srf=fftshift(fft(fftshift(S,2),[],2),2); % X是个矩阵，则fft(X, 2048,2)是逐行计算fft的  默认情况下，fft(X,2048)是逐列计算fft的
Src_f=Srf.*(ones(Na,1)*Hf_rc);  %距离方向上的压缩 即行的压缩  时域相卷 频域相乘    
Src_t=ifftshift(ifft(ifftshift(Src_f,2),[],2),2);  %FFT逆变换 回归到时域  
%%--------------------------------------------------------------------------------------------------------------
Smag=abs(Src_t); %距离压缩后的回波幅度
sm=max(max(Smag)); 
sn=min(min(Smag)); 
Smag=255*(Smag-sn)/(sm-sn);
subplot(3,2,2);
imagesc(tau*c/2,eta*Vr,-Smag),colormap(gray)
xlabel('斜距坐标(m)'),
ylabel('平台坐标(m)'),
title('(b)距离压缩后的信号幅度');
%%--------------------------------------------------------------------------------------------------------------
%距离徙动矫正 
%fix  朝零方向取整  floor 朝负无穷方向取整  ceil 朝正无穷方向取整  round  四舍五入到最近的整数
%%--------------------------------------------------------------------------------------------------------------
Srd=fftshift(fft(fftshift(Src_t,1)),1); %方位fft  列是方位信息 做上下的对换 并作列的傅里叶变换  
Mamb=round(fc/Fa); %模糊数:Mamb*Fa-Fa/2<fc<Mamb*Fa+Fa/2  模糊数给出了绝对或未折叠多普勒中心在频率轴上的位置 
feta_fft=linspace(-Fa/2,Fa/2,Na); 
shiftNum=-sum(feta_fft<fc-Mamb*Fa-Fa/2)+sum(feta_fft>fc-Mamb*Fa+Fa/2); %循环移位  频谱的不连续性：实现频谱左右对换   目的：求出对换个数  
Srd=circshift(Srd,shiftNum);   % 循环移位  circshift(A,[2 1])  2:表示往下移 1：表示往右移； circshift(A,2)  默认往下移； 往下移和往右移均为正值 
feta_m=feta'*ones(1,Nr);  % 方位频率矩阵 
UnitNum_rcm=lamda^2*Fr/8/Vr^2*tau_m.*feta_m.^2;  % 需要校正的RCM
% UnitNum_rcm=lamda^2*R0/8/Vr^2*feta_m.^2;  % 需要校正的RCM
IntUnitNum_rcm=ceil(UnitNum_rcm);  %正无穷方向取整
DecUnitNum_rcm=round((IntUnitNum_rcm-UnitNum_rcm)*16); %四舍五入取整  floor（x）  负无穷方向取整
UnitNumMax_rcm=max(max(abs(IntUnitNum_rcm)));
sinc_table=[-0.000 0.000 -0.000 0.000 1.000 -0.000 0.000 -0.000  % 前面插值归一化的范围为0~16    所以共有17行 1~17
    -0.003 0.010 -0.024 0.062 0.993 -0.054 0.021 -0.009;
    -0.007 0.021 -0.049 0.131 0.973 -0.098 0.040 -0.017;
    -0.012 0.032 -0.075 0.207 0.941 -0.134 0.055 -0.023;
    -0.016 0.043 -0.101 0.287 0.896 -0.160 0.066 -0.027;
    -0.020 0.054 -0.125 0.371 0.841 -0.176 0.074 -0.030;
    -0.024 0.063 -0.147 0.457 0.776 -0.185 0.078 -0.031;
    -0.027 0.071 -0.165 0.542 0.703 -0.185 0.079 -0.031;
    -0.030 0.076 -0.178 0.625 0.625 -0.178 0.076 -0.030;
    -0.031 0.079 -0.185 0.703 0.542 -0.165 0.071 -0.027;
    -0.031 0.078 -0.185 0.776 0.457 -0.147 0.063 -0.024;
    -0.030 0.074 -0.176 0.841 0.371 -0.125 0.054 -0.020;
    -0.027 0.066 -0.160 0.896 0.287 -0.101 0.043 -0.016;
    -0.023 0.055 -0.134 0.941 0.207 -0.075 0.032 -0.012;
    -0.017 0.040 -0.098 0.973 0.131 -0.049 0.021 -0.007;
    -0.009 0.021 -0.054 0.993 0.062 -0.024 0.010 -0.003;
    -0.000 0.000 -0.000 1.000 0.000 -0.000 0.000 -0.000;]; 
Srd_rcmc=zeros(Na,Nr);
ExpNum=2*UnitNumMax_rcm+10;
Srd_exp=zeros(Na,Nr+ExpNum);
Srd_exp(:,ExpNum/2+1:Nr+ExpNum/2)=Srd;
for i=1:Na
    for j=1:Nr %sinc()插值进行距离徙动校正  8点插值  
        j_rcmc=j+ExpNum/2+IntUnitNum_rcm(i,j);
        Srd_rcmc(i,j)=Srd_exp(i,j_rcmc-4:j_rcmc+3)*sinc_table(DecUnitNum_rcm(i,j)+1,:)'; %+1 的目的是因为 MATLAB 没有0行  
    end
end
%%--------------------------------------------------------------------------------------------------------------
Smag=abs(Srd); %距离多普勒域
sm=max(max(Smag)); 
sn=min(min(Smag)); 
Smag=255*(Smag-sn)/(sm-sn);
subplot(3,2,3);
imagesc(tau*c/2,feta,-Smag),colormap(gray)
xlabel('斜距坐标(m)'),
ylabel('方位向频率(HZ)'),
title('(c)方位fft后的信号幅度');
%%--------------------------------------------------------------------------------------------------------------
Smag=abs(Srd_rcmc); %RCMC后的距离多普勒域
sm=max(max(Smag)); 
sn=min(min(Smag)); 
Smag=255*(Smag-sn)/(sm-sn);
subplot(3,2,4);
imagesc(tau*c/2,feta,-Smag),colormap(gray)
xlabel('距离向坐标(m)'),
ylabel('方位向频率(HZ)'),
title('(d)RCMC后的信号幅度');
%%--------------------------------------------------------------------------------------------------------------
%Srd_rcmc=circshift(Srd_rcmc,Na-shiftNum);
S_rcmc=ifftshift(ifft(ifftshift(Srd_rcmc,1)),1); 
Smag=abs(S_rcmc); %RCMC后的信号幅度
sm=max(max(Smag)); 
sn=min(min(Smag)); 
Smag=255*(Smag-sn)/(sm-sn);
subplot(3,2,5);
imagesc(tau*c/2,eta*Vr,-Smag),colormap(gray)
xlabel('距离向坐标(m)'),
ylabel('平台坐标(m)'), 
title('(e)RCMC后的信号幅度');
%%--------------------------------------------------------------------------------------------------------------
%方位压缩
Ka=2*Vr^2/lamda./(tau_m*c/2);   %方位向调频率  方位向频率的变化率  P93(4.38)
% Ka=2*Vr^2/lamda/R0;
Hf_ac=exp(-1i*pi*feta_m.^2./Ka+1i*2*pi*tau_m*c/2*tan(thetaC)/Vr.*feta_m); % P161  P157  P166 添加了时域平移傅里叶平移变换的频域匹配滤波器
% Hf_ac=exp(-1i*pi*(feta_m).^2./Ka); % 方位向频域匹配滤波器
Sac_f=Srd_rcmc.*Hf_ac; %方位压缩
Sac_f=circshift(Sac_f,-shiftNum); %循环移位还原
Sac_t=ifftshift(ifft(ifftshift(Sac_f,1)),1); %方位向IFFT
%%--------------------------------------------------------------------------------------------------------------
Smag=abs(Sac_t); %回波幅度
sm=max(max(Smag)); 
sn=min(min(Smag)); 
Smag=255*(Smag-sn)/(sm-sn);
subplot(3,2,6);
imagesc(tau*c/2,eta*Vr,-Smag),colormap(turbo)
xlabel('距离向坐标(m)'),
ylabel('方位向波束中心坐标(m)'),
title('(f)方位压缩后的信号幅度');




