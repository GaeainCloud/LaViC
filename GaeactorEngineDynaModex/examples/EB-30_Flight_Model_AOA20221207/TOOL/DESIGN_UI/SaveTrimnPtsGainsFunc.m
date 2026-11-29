function SaveTrimnPtsGainsFunc()
global vehicle_path gui_path  cl_param
cd([vehicle_path,'\SIM']);
cl_param 	= evalin('base', 'cl_param');
% 写入进度提示
TrimLinAllwait      = waitbar(0.0,'正在保存增益数据，请稍等...');
%% 将增益结果写入dat文件
cd('..\TOOL\TRIM\DAT');
%% 增益参数说明
CommentStr={'% 变量名      物理意义                    量纲';
            '% wpf      滚转角低通滤波器截止频率        rad';
            '% kpf      滚转角低通滤波器增益              1';
            '% wpwo     滚转角高通滤波器截止频率        rad';
            '% kpwo     滚转角高通滤波器增益              1';
            '% wqf      俯仰角低通滤波器截止频率        rad';
            '% kqf      俯仰角低通滤波器增益              1';
            '% wqwo     俯仰角高通滤波器截止频率        rad';
            '% kqwo     俯仰角高通滤波器增益              1';
            '% wrf      偏航角低通滤波器截止频率        rad';
            '% krf      偏航角低通滤波器增益              1';
            '% wrwo     偏航角高通滤波器截止频率        rad';
            '% krwo     偏航角高通滤波器增益              1';
            '% roll_I   滚转通道增益I                     1';
            '% roll_tau 滚转通道时间常数                  1';
            '% roll_D   滚转通道增益D                     1';
            '% Vel_base 基准速度调参量                    1';
            '% pitch_I  俯仰通道增益I                     1';
            '% pitch_tau 俯仰通道时间常数                 1';
            '% pitch_D  俯仰通道增益D                     1';
            '% yaw_I    偏航通道增益I                     1';
            '% yaw_tau  偏航通道时间常数                  1';
            '% yaw_D    偏航通道增益D                     1';};
[m,n] = size(CommentStr);
fileID = fopen('CL_Gains.txt','w');
for i = 1:m
    fprintf(fileID,'%s\n',CommentStr{i,1});
end
% 文件头
fprintf(fileID,'%s\n','*SOF');
% 写入标量
N   = length(cl_param.gains.ListOfScale);
for i=1:N
    strName     = ['$ ',cl_param.gains.ListOfScale{i}];
    fprintf(fileID,'\n');
    fprintf(fileID,'%s\n',strName);
    eval(['value = cl_param.gains.',cl_param.gains.ListOfScale{i},';']);
    fprintf(fileID,'%f\n',value);
    % 进度提示
    waitbar(i/N*0.5,TrimLinAllwait,'正在保存增益数据，请稍等...');
end
% 写入矩阵
N   = length(cl_param.gains.ListOfMatrix);
for i=1:N
    eval(['Dim = cl_param.gains.',cl_param.gains.ListOfMatrix{i},'.Dim;']);
    if (Dim==1)
    % 写入一维矩阵
        fprintf(fileID,'\n');
        strName     = ['@ ',cl_param.gains.ListOfMatrix{i}];
        fprintf(fileID,'%s\n',strName);
        fprintf(fileID,'%d\n',Dim);
        eval(['tx   = cl_param.gains.',cl_param.gains.ListOfMatrix{i},'.tx;']);
        strName     = ['& ',tx];
        fprintf(fileID,'%s\n',strName);
        eval(['nx   = cl_param.gains.',cl_param.gains.ListOfMatrix{i},'.nx;']);
        fprintf(fileID,'%d\n',nx);
        eval(['vx   = cl_param.gains.',cl_param.gains.ListOfMatrix{i},'.vx;']);
        fprintf(fileID,'%f\t',vx);
        fprintf(fileID,'\n');
        fprintf(fileID,'%s\n',['=========== Data Block =========']);
        eval(['data   = cl_param.gains.',cl_param.gains.ListOfMatrix{i},'.data;']);
        fprintf(fileID,'%f\t',data);
        fprintf(fileID,'\n');
    elseif(Dim==2)
    % 写入二维矩阵
        fprintf(fileID,'\n');
        strName     = ['@ ',cl_param.gains.ListOfMatrix{i}];
        fprintf(fileID,'%s\n',strName);
        fprintf(fileID,'%d\n',Dim);
        eval(['tx   = cl_param.gains.',cl_param.gains.ListOfMatrix{i},'.tx;']);
        strName     = ['& ',tx];
        fprintf(fileID,'%s\n',strName);
        eval(['nx   = cl_param.gains.',cl_param.gains.ListOfMatrix{i},'.nx;']);
        fprintf(fileID,'%d\n',nx);
        eval(['vx   = cl_param.gains.',cl_param.gains.ListOfMatrix{i},'.vx;']);
        fprintf(fileID,'%f\t',vx);
        fprintf(fileID,'\n');
        eval(['ty   = cl_param.gains.',cl_param.gains.ListOfMatrix{i},'.ty;']);
        strName     = ['& ',ty];
        fprintf(fileID,'%s\n',strName);
        eval(['ny   = cl_param.gains.',cl_param.gains.ListOfMatrix{i},'.ny;']);
        fprintf(fileID,'%d\n',ny);
        eval(['vy   = cl_param.gains.',cl_param.gains.ListOfMatrix{i},'.vy;']);
        fprintf(fileID,'%f\t',vy);
        fprintf(fileID,'\n');
        fprintf(fileID,'%s\n',['=========== Data Block =========']);
        eval(['data   = cl_param.gains.',cl_param.gains.ListOfMatrix{i},'.data;']);
        frmtprt = [];
        for j=1:ny
             frmtprt = [frmtprt,'%f\t'];
        end
        frmtprt = [frmtprt,'\n'];
        fprintf(fileID,frmtprt,data');
        fprintf(fileID,'\n');
    else
        error('暂时不支持这样维数的矩阵！');
    end
    %
    % 进度提示
    waitbar(0.5+i/N*0.5,TrimLinAllwait,'正在保存增益数据，请稍等...');
end
% 文件尾
fprintf(fileID,'%s\n','*EOF');
fclose(fileID);
%% 将增益结果写入C语言cl_gain.h文件
% cd('..\GNC\CODE\CL\CtrlLaw');


%%
waitbar(1,TrimLinAllwait,'已完成增益数据保存!');
pause(0.5);
close(TrimLinAllwait);
cd(gui_path);