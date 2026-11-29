%Rass 编译程序,不定参数为，是否在当前目录下创建输出目录
function rassbuild( model, varargin )

%只在第一次调用函数的时候导入java File类
persistent first;
if isempty(first)
    first = false;
    import java.io.File;
end

%关闭模型标志为1
outputdir = '';
if nargin>=2
    outputdir = varargin{1};
end

%清除mex
clear mex;

%判断模型是否存在
if 4 ~= exist(model, 'file')
    disp('The model is not exist!');
    return
end

%保存当前路径
currentFolder = pwd;

% %获取模型路径
% dir_ = which(model);
% 
% pos = 0;
% for i = length(dir_) : -1 : 1
%     if (dir_(i) == '/') || (dir_(i) == '\')
%         pos = i;
%         break;
%     end
% end

%生成编译输出路径，在模型位置下创建一个输出目录
if ~isempty(outputdir)
    abpath = [currentFolder, '/', outputdir];
    %使用Java文件类，计算唯一字符串
	pathObj = java.io.File(abpath);

    if pathObj.isDirectory()
        %已经存在路径，那么清空
        rmdir(abpath, 's');
        mkdir(abpath);
        cd(abpath);
    else
        mkdir(abpath);
        cd(abpath);
    end
end

%编译模型
slbuild(model);

%输出信息
info = sprintf('The rass target is output at "%s/%s" ', currentFolder,outputdir);
disp(info);

%恢复当前路径
cd(currentFolder);

%关闭所有模型
%bdclose('all');

end

