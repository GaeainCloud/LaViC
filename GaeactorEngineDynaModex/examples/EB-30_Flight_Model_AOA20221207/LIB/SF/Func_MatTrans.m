function mat_trans = Func_MatTrans(phi,theta,psi,form)
%计算坐标变换矩阵
%输入：phi       绕x轴的转动角度（滚转角、速度滚转角）
%     theta      绕y轴的转动角度（俯仰角、迎角、航迹倾斜角）
%     psi        绕z轴的转动角度（偏航角、侧滑角、航迹方位角）
% ！！！不需要考虑各个角度的方向是否满足右手定则
%     form       可以去字符串'VB','BV','VW','WV','SB','BS','WS','SW','VK','KV','KW','WK'
%                B:体轴系
%                V:牵连垂直系
%                S:稳定轴系
%                W：风轴系
%                K:航迹系
%%%%%%%%定义基元旋转矩阵%%%%%%%%%
Tx = [1                  0              0
      0               cos(phi)       sin(phi)
      0              -sin(phi)       cos(phi) ];
Ty = [cos(theta)         0         -sin(theta)
          0              1             0
      sin(theta)         0          cos(theta)];
Tz = [cos(psi)        sin(psi)         0
      -sin(psi)       cos(psi)         0
         0               0             1];
Tx_rev = [    1               0              0
              0            cos(-phi)       sin(-phi)
              0           -sin(-phi)       cos(-phi) ];
Ty_rev = [cos(-theta)         0         -sin(-theta)
               0              1              0
          sin(-theta)         0          cos(-theta)];
Tz_rev = [ cos(-psi)        sin(-psi)        0
          -sin(-psi)        cos(-psi)        0
              0               0              1];
%%%%%%%%计算坐标变换矩阵%%%%%%%%%%
switch form
    case 'VB'
        mat_trans=Tz_rev  *Ty_rev  *Tx_rev;
    case 'BV'
        mat_trans=Tx      *Ty      *Tz;
    case 'VW'
        mat_trans=Tz_rev  *Ty_rev  *Tx_rev;
    case 'WV'
        mat_trans=Tx      *Ty      *Tz;
    case 'SB'
        mat_trans=Ty_rev;
    case 'BS'
        mat_trans=Ty;
    case 'WS'
        mat_trans=Tz;
    case 'SW'
        mat_trans=Tz_rev;
    case 'WB'
        mat_trans=Tz      *Ty_rev;
    case 'BW'
        mat_trans=Ty      *Tz_rev;
    case 'KV'
        mat_trans=Ty      *Tz;
    case 'VK'
        mat_trans=Tz_rev  *Ty_rev;
    case 'WK'
        mat_trans=Tx;
    case 'KW'
        mat_trans=Tx_rev;
end

