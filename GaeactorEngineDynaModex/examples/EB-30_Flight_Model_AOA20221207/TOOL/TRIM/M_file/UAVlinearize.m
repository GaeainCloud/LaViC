function sys = UAVlinearize(op,mdlfilename)

% 2021/09/07 黄思策 修改了线性化输入输出端口配置//

% 目前模型有较多warning信息，为加快调试速度，暂时关掉警告信息，待模型完善后删除该语句
warning off all;    

%----------------------------------------------------------------------- ---
% specify the input and output points
% io(1) = linio([mdlfilename '/DaCmd'],1,'in');      % DaCmd
% io(2) = linio([mdlfilename '/DeCmd'],1,'in');      % DeCmd
% io(3) = linio([mdlfilename '/DrCmd'],1,'in');      % DrCmd
% io(4) = linio([mdlfilename '/ThrCmd'],1,'in');     % ThrCmd
% 
% io(4) = linio([mdlfilename '/U'],4,'out');  % U
% io(5) = linio([mdlfilename '/W'],6,'out');  % W
% io(6) = linio([mdlfilename '/Q'],8,'out');  % Q
% io(7) = linio([mdlfilename '/Theta'],11,'out');  % Theta
% io(8) = linio([mdlfilename '/Abz'],3,'out');  % Abz
% io(9) = linio([mdlfilename '/Alpha'],19,'out');  % alfa
% io(10)= linio([mdlfilename '/V'],5,'out');  % V
% io(11)= linio([mdlfilename '/P'],7,'out');  % P
% io(12)= linio([mdlfilename '/R'],9,'out');  % R
% io(13)= linio([mdlfilename '/Phi'],10,'out');  % Phi
% io(14)= linio([mdlfilename '/Psi'],12,'out');  % Psi
% io(15)= linio([mdlfilename '/Aby'],2,'out');  % Aby
% io(16)= linio([mdlfilename '/Beta'],20,'out');  % Beta
% io(17)= linio([mdlfilename '/Xe'],16,'out');  % Xe
% io(18)= linio([mdlfilename '/Ye'],17,'out');  % Ye
% io(19)= linio([mdlfilename '/Ze'],18,'out');  % Ze
% io(20)= linio([mdlfilename '/Vez'],15,'out');  % Vez
% io(21)= linio([mdlfilename '/Vex'],13,'out');  % Vex
% io(22)= linio([mdlfilename '/Gama'],22,'out');  % Gama

% io(1) = linio([mdlfilename '/DaCmd'],1,'openinput');      % DaCmd
% io(2) = linio([mdlfilename '/DeCmd'],1,'openinput');      % DeCmd
% io(3) = linio([mdlfilename '/DrCmd'],1,'openinput');      % DrCmd
% io(4) = linio([mdlfilename '/ThrCmd'],1,'openinput');     % ThrCmd
% 
% io(5) = linio([mdlfilename '/Sub_Output'],4,'openoutput');  % U
% io(6) = linio([mdlfilename '/Sub_Output'],6,'openoutput');  % W
% io(7) = linio([mdlfilename '/Sub_Output'],8,'openoutput');  % Q
% io(8) = linio([mdlfilename '/Sub_Output'],11,'openoutput');  % Theta
% io(9) = linio([mdlfilename '/Sub_Output'],3,'openoutput');  % Abz
% io(10) = linio([mdlfilename '/Sub_Output'],19,'openoutput');  % alfa
% io(11)= linio([mdlfilename '/Sub_Output'],5,'openoutput');  % V
% io(12)= linio([mdlfilename '/Sub_Output'],7,'openoutput');  % P
% io(13)= linio([mdlfilename '/Sub_Output'],9,'openoutput');  % R
% io(14)= linio([mdlfilename '/Sub_Output'],10,'openoutput');  % Phi
% io(15)= linio([mdlfilename '/Sub_Output'],12,'openoutput');  % Psi
% io(16)= linio([mdlfilename '/Sub_Output'],2,'openoutput');  % Aby
% io(17)= linio([mdlfilename '/Sub_Output'],20,'openoutput');  % Beta
% io(18)= linio([mdlfilename '/Sub_Output'],16,'openoutput');  % Xe
% io(19)= linio([mdlfilename '/Sub_Output'],17,'openoutput');  % Ye
% io(20)= linio([mdlfilename '/Sub_Output'],18,'openoutput');  % Ze
% io(21)= linio([mdlfilename '/Sub_Output'],15,'openoutput');  % Vez
% io(22)= linio([mdlfilename '/Sub_Output'],13,'openoutput');  % Vex
% io(23)= linio([mdlfilename '/Sub_Output'],22,'openoutput');  % Gama
% 
% setlinio(mdlfilename, io);
%-------------------------------------------------------------------------
% Linearize the model
opt = linoptions('LinearizationAlgorithm','numericalpert'); %,'NumericalPertRel',1e-5
sys = linearize(mdlfilename,op,opt);%,io
% sys = linearize(mdlfilename,op,io,opt);
% assignin('base','sys_AC', sys);