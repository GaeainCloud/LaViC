%%复位所有的信号线的记录状态
function set_all_log_tag( modelName , varargin)

%关闭模型标志为1
close_flag = 'close';
if nargin>=2
    close_flag = lower(varargin(1));
end

%是否自动更正信号线的非法语言名称，因为Matlab允许的名称，而C语言会出现问题，如名称里面包含回车符号等
autoCorrectName = false;
if nargin>=3
    option = lower(varargin(2));
    if strcmp(option,'autocorrectname')
        autoCorrectName = true;
    end
end

%加载所有的模型
[modelList, modelRefCnt] = load_model_with_refs(modelName);

for i = 1: length(modelList)
    SetAllLogTagOfOneModel(char(modelList(i)), autoCorrectName);
end

if strcmp(close_flag, 'close')
    %关闭所有模型，除了顶层模型
    for i = length(modelList) : -1 : 1
        try
            close_system(modelList(i));
        catch
            info = sprintf('Have modiy the model: %s', char(modelList(i)));
            disp(info);
            close_system(modelList(i),1);
        end
    end
elseif strcmp(close_flag, 'save')
    %保存模型，并不关闭
    for i = length(modelList) : -1 : 1
        save_system(modelList(i));
    end
else
    %什么都不做
end

end

%设置一个模型中的信号线的记录状态
function SetAllLogTagOfOneModel( modelName , autoCorrectName )
ahLine  = find_system(modelName, 'FollowLinks', 'off' ,'FindAll','on','Type','port','PortType','outport');  % n*1

for i = 1 : length(ahLine)
    %需要判断信号线的数据的维数总大小，如果过大，比如是一个巨大的矩阵常量，那么很可能在代码生成的时候无法处理
    %由于模型在静态的时候，无法准确的获取信号的维数
    if check_name_legal(ahLine(i), autoCorrectName)
        %set(ahLine(i),'DataLogging','off');
        set(ahLine(i),'TestPoint','on');
    end
end
end

%判断一个信号是否是个大数据
%目前来说，大数据判断是无法判断的，根据参考手册，模型必须在编译后才能获取维数值
function ret = IsBigSize( handle, maxSize )
    dim = get_param(handle, 'CompiledPortDimensions');

    if isempty(dim)
    ret = false;
    else
        if dim(1) > maxSize
            ret = true;
        else
            ret = false;
        end
    end
end

%判断一个信号的名称是否合法，因为Matlab中允许名称包含各种在C语言中不能允许的符号，因此这里需要进行处理，如果包含这些符号，那么不能进行处理
function ret = check_name_legal( handle , autoCorrect )
%返回值初始化
ret = true;

%获取其名字
name = get_param(handle, 'Name');

%空名称为合法名称
if isempty(name)
    ret = true;
    return;
end

%包含非字符集字符，把非法字符修改为空格
nameHasNoneAsicChar = false;
newName = name;
for i = 1 : length(name)
    if name(i) < 32 || name(i) > 127
        newName(i) = ' ';
        nameHasNoneAsicChar = true;
    end
end
if nameHasNoneAsicChar
    if autoCorrect
        %如果自动更正
        set_param(handle, 'Name', newName);
        name = newName;
        info = sprintf('The signal line name has illegal charactors, but auto correct it : %s/%s', get_param(handle, 'Parent'), name);
        disp(info);
    else
        ret = false;
    end
end

%包含不被C语言接收的变量名字符的
if ~isempty(strfind(name, '\')) ...
        || ~isempty(strfind(name, ';')) ...
        || ~isempty(strfind(name, '.')) ...
        || ~isempty(strfind(name, '->')) ...
        || ~isempty(strfind(name, '=')) ...
        || ~isempty(strfind(name, '~')) ...
        || ~isempty(strfind(name, '!')) ...
        || ~isempty(strfind(name, '#')) ...
        || ~isempty(strfind(name, '$')) ...
        || ~isempty(strfind(name, '^')) ...
        || ~isempty(strfind(name, '&')) ...
        || ~isempty(strfind(name, '*')) ...
        || ~isempty(strfind(name, '(')) ...
        || ~isempty(strfind(name, ')')) ...
        || ~isempty(strfind(name, '+')) ...
        || ~isempty(strfind(name, '-')) ...
        || ~isempty(strfind(name, ',')) ...
        || ~isempty(strfind(name, '?')) ...
        || ~isempty(strfind(name, '"')) ...
        || ~isempty(strfind(name, '''')) ...
        || ~isempty(strfind(name, '[')) ...
        || ~isempty(strfind(name, ']')) ...
        || ~isempty(strfind(name, '{')) ...
        || ~isempty(strfind(name, '}')) ...
        || ~isempty(strfind(name, '|'))
    ret = false;
end

%如果非法名称，那么打印之
if ~ret
    info = sprintf('The signal line name has illegal charactors: %s/%s', get_param(handle, 'Parent'), name);
    disp(info);
end
end