function sys = XClinearize(op,mdlfilename)

% 目前模型有较多warning信息，为加快调试速度，暂时关掉警告信息，待模型完善后删除该语句
warning off all;    

%--------------------------------------------------------------------------
% specify the input and output points
% io(1) = linio([mdlfilename '/DaCmd'],1,'in');      % DaCmd
% io(2) = linio([mdlfilename '/DeCmd'],1,'in');      % DeCmd
% io(3) = linio([mdlfilename '/DrCmd'],1,'in');      % DrCmd
% io(4) = linio([mdlfilename '/ThrCmd'],1,'in');     % ThrCmd
% 
% io(5) = linio([mdlfilename '/U'],4,'out');  % U
% io(6) = linio([mdlfilename '/W'],6,'out');  % W
% io(7) = linio([mdlfilename '/Q'],8,'out');  % Q
% io(8) = linio([mdlfilename '/Theta'],11,'out');  % Theta
% io(9) = linio([mdlfilename '/Abz'],3,'out');  % Abz
% io(10) = linio([mdlfilename '/Alpha'],19,'out');  % alfa
% io(11)= linio([mdlfilename '/V'],5,'out');  % V
% io(12)= linio([mdlfilename '/P'],7,'out');  % P
% io(13)= linio([mdlfilename '/R'],9,'out');  % R
% io(14)= linio([mdlfilename '/Phi'],10,'out');  % Phi
% io(15)= linio([mdlfilename '/Psi'],12,'out');  % Psi
% io(16)= linio([mdlfilename '/Aby'],2,'out');  % Aby
% io(17)= linio([mdlfilename '/Beta'],20,'out');  % Beta
% io(18)= linio([mdlfilename '/Xe'],16,'out');  % Xe
% io(19)= linio([mdlfilename '/Ye'],17,'out');  % Ye
% io(20)= linio([mdlfilename '/Ze'],18,'out');  % Ze
% io(21)= linio([mdlfilename '/Vez'],15,'out');  % Vez
% io(22)= linio([mdlfilename '/Vex'],13,'out');  % Vex
% io(23)= linio([mdlfilename '/Gama'],22,'out');  % Gama
%-------------------------------------------------------------------------
% stateorder
% stateorder = {'YH50FixLinModel/YH Model/6DoF (Euler Angles)/ub,vb,wb';...
%     'YH50FixLinModel/YH Model/6DoF (Euler Angles)/xe,ye,ze';...
%     'YH50FixLinModel/YH Model/6DoF (Euler Angles)/p,q,r ';...
%     'YH50FixLinModel/YH Model/6DoF (Euler Angles)/Calculate DCM & Euler Angles/phi theta psi'};
% Linearize the model
opt=linoptions('LinearizationAlgorithm','numericalpert'); %,'NumericalPertRel',1e-5
% sys = linearize(mdlfilename,op,opt,'StateOrder',stateorder);%,io
sys = linearize(mdlfilename,op,opt);%,io
% assignin('base','sys_AC', sys);