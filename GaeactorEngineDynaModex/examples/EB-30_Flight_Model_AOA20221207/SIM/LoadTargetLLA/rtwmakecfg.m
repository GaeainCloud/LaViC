%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
%% rtwmakecfg  Modify the makefile config for model.mk 
%%
%% Created: zwj.
%% $Revision: 1.2 $
%% $Date: 2018/04/17  $
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
function makeInfo = rtwmakecfg
    % 获取预处理配置
    
    project_path = pwd;     %file_path;%'
    makeInfo.includePath = { project_path};
    
    makeInfo.sourcePath = { project_path};
    
    makeInfo.sources = {'LoadTargetPoint_Code_Trans.cpp'};

        % 添加模块库路径
% -------------------- rtwmakecfg End --------------------
