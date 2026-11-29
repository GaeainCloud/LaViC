function thr_norm   = InterpNormThr(rpm, alt, pwr,eng_info)
% global eng_info
N_alt   = 0;
N_rpm   = 0;
%% 控制边界
if(rpm <= eng_info.Pwr_rpm_thr_alt.vx(1))
    rpm     = eng_info.Pwr_rpm_thr_alt.vx(1);
    N_rpm   = 1;
end
if(rpm >= eng_info.Pwr_rpm_thr_alt.vx(eng_info.Pwr_rpm_thr_alt.nx))
    rpm     = eng_info.Pwr_rpm_thr_alt.vx(eng_info.Pwr_rpm_thr_alt.nx);
    N_rpm   = eng_info.Pwr_rpm_thr_alt.nx;
end

if(alt <= eng_info.Pwr_rpm_thr_alt.vz(1))
    alt     = eng_info.Pwr_rpm_thr_alt.vz(1);
    N_alt   = 1;
end
if(alt >= eng_info.Pwr_rpm_thr_alt.vz(eng_info.Pwr_rpm_thr_alt.nz))
    alt     = eng_info.Pwr_rpm_thr_alt.vz(eng_info.Pwr_rpm_thr_alt.nz);
    N_alt   = eng_info.Pwr_rpm_thr_alt.nz;
end
%% 获取高度油门转速矩阵
if(N_alt==0)
    N_alt   = find(alt <= eng_info.Pwr_rpm_thr_alt.vz,1);
    Dalt    = eng_info.Pwr_rpm_thr_alt.vz(N_alt) - eng_info.Pwr_rpm_thr_alt.vz(N_alt-1);
    if(Dalt>0)
        dalt    = alt - eng_info.Pwr_rpm_thr_alt.vz(N_alt-1);
        k1      = dalt/Dalt;
    else
        k1      = 0.5; 
    end
    TPwr    = eng_info.Pwr_rpm_thr_alt.data(:,:,N_alt-1)*(1-k1) + eng_info.Pwr_rpm_thr_alt.data(:,:,N_alt)*k1;
else
    TPwr    = eng_info.Pwr_rpm_thr_alt.data(:,:,N_alt);
end
%% 插值转速序列
if(N_rpm == 0)
    N_rpm   = find(rpm <= eng_info.Pwr_rpm_thr_alt.vx,1);
    Drpm    = eng_info.Pwr_rpm_thr_alt.vx(N_rpm) - eng_info.Pwr_rpm_thr_alt.vx(N_rpm-1);
    if(Drpm>0)
        drpm    = rpm - eng_info.Pwr_rpm_thr_alt.vx(N_rpm-1);
        k1      = drpm/Drpm;
    else
        k1      = 0.5; 
    end
    VPwr        = TPwr(N_rpm-1,:)*(1-k1) + TPwr(N_rpm,:)*k1;
else
    VPwr        = TPwr(N_rpm,:);
end
%% 插值需用功率对应油门
maxPwr  = max(VPwr);
minPwr  = min(VPwr);
if(pwr>maxPwr)
    pwr     = maxPwr;
elseif(pwr<minPwr)
    pwr     = minPwr;
end
thr_norm    = interp1(VPwr,eng_info.Pwr_rpm_thr_alt.vy,pwr);

