%rass模型配置脚本, 不定参数为： isTopModel, modelRefCnt
function modified = rass_config_cs( cs , os , varargin )
%返回缺省值
modified = false;

%初始化不定参数
isTop = true;
if nargin >= 3
    isTop = varargin{1};
end

%模型的引用次数
refCnt = 0;
if nargin >= 4
    refCnt = varargin{2};
end

%目标定义
target = 'rass';
if nargin >= 5
    target = varargin{3};
end

% 选择目标文件
stf = [target,'.tlc'];
mc  = 'make_rtw';

os = upper(os);
tmf = [target, '_vc.tmf'];

switch os
    case 'WIN32'
        tmf = [target, '_vc.tmf'];
    case 'QNX'
        tmf = [target, '_qnx.tmf'];
end

% 变换到具体的目标
curStf = get_param(cs, 'SystemTargetFile');
if ~strcmp(curStf, stf)
    switchTarget(cs,stf,[]);
    modified = true;
end
modified = check_set_param(cs,'TemplateMakefile',tmf) || modified;
modified = check_set_param(cs,'MakeCommand',mc) || modified;

%解算方法如果不是定点解算，打印信息，自动修改
solverType = get_param(cs,'SolverType');
if ~strcmp(solverType, 'Fixed-step')
    disp('The solver type is Variable-step, Rass auto set to Fixed-step.');
    set_param(cs,'SolverType', 'Fixed-step');
end

%单速率和多速率的设置，只在时间模式有效的情况下，如果模型与时间完全无关，那么无法设置此选项
sampleTimeMode = get_param(cs, 'SampleTimeConstraint');
if ~strcmp(sampleTimeMode, 'STIndependent')
    %目前只支持单速率
    modified = check_set_param(cs,'SolverMode', 'SingleTasking') || modified;
    modified = check_set_param(cs,'AutoInsertRateTranBlk', 'off') || modified;
    
    %多速率转换问题
    taskingMode = get_param(cs, 'SolverMode');
    if strcmp(taskingMode, 'MultiTasking')
        set_param(cs,'AutoInsertRateTranBlk', 'on');
    end
end

%开始时间
modified = check_set_param(cs,'StartTime', '0.0') || modified;

%结束时间
modified = check_set_param(cs,'StopTime', 'inf') || modified;

%数据输入输出项目
% modified = check_set_param(cs,'LoadExternalInput', 'off') || modified;
% modified = check_set_param(cs,'LoadInitialState', 'off') || modified;
% modified = check_set_param(cs,'SaveTime', 'off') || modified;
% modified = check_set_param(cs,'SaveState', 'off') || modified;
% modified = check_set_param(cs,'SaveOutput', 'off') || modified;
% modified = check_set_param(cs,'SaveFinalState', 'off') || modified;
% modified = check_set_param(cs,'SaveCompleteFinalSimState', 'off') || modified;
% modified = check_set_param(cs,'SignalLogging', 'off') || modified;
% modified = check_set_param(cs,'InspectSignalLogs', 'off') || modified;
% modified = check_set_param(cs,'DSMLogging', 'off') || modified;
% modified = check_set_param(cs,'ReturnWorkspaceOutputs', 'off') || modified;

%%优化选项
%无用模块去除
modified = check_set_param(cs,'BlockReduction', 'off') || modified;

%内联
if isTop
modified = check_set_param(cs,'InlineParams', 'off') || modified;
else
modified = check_set_param(cs,'InlineParams', 'on') || modified;
end

%硬件选择
modified = check_set_param(cs,'ProdHWDeviceType', 'Generic->32-bit x86 compatible') || modified;

%选择语言
modified = check_set_param(cs,'TargetLang', 'C') || modified;

%TLC报告，关闭
modified = check_set_param(cs,'GenerateReport', 'off') || modified;

%TLC调试，关闭
modified = check_set_param(cs,'RTWVerbose', 'off') || modified;

%接口
modified = check_set_param(cs,'MatFileLogging', 'off') || modified;

%支持
modified = check_set_param(cs,'SupportNonFinite', 'on') || modified;
modified = check_set_param(cs,'SupportComplex', 'on') || modified;
modified = check_set_param(cs,'SupportAbsoluteTime', 'on') || modified;
modified = check_set_param(cs,'SupportContinuousTime', 'on') || modified;
modified = check_set_param(cs,'SupportNonInlinedSFcns', 'on') || modified;

%CAPI接口打开
modified = check_set_param(cs,'RTWCAPIParams', 'on') || modified;
modified = check_set_param(cs,'RTWCAPISignals', 'on') || modified;

%只在2010以上版本存在的选项
verstr = version('-release');
vernum = str2num(verstr(1:length(verstr)-1));
if vernum >= 2010
    modified = check_set_param(cs,'RTWCAPIStates', 'on') || modified;
end

%变量长度
modified = check_set_param(cs,'MaxIdLength', 128) || modified;

%取消主函数，生成目标位动态链接库
modified = check_set_param(cs,'GenerateSampleERTMain', 'off') || modified;

%模型编译支持
modified = check_set_param(cs,'ModelReferenceCompliant', 'on') || modified;

%modified = check_set_param(cs,'ModelStepFunctionPrototypeControlCompliant', 'on') || modified;

%modified = check_set_param(cs,'ParMdlRefBuildCompliant', 'on') || modified;

%模型引用是否允许多次，对于在模型中只出现了一次的模型，直接设置成为单个，以免产生一些问题
if refCnt == 1
    modified = check_set_param(cs,'ModelReferenceNumInstancesAllowed', 'Single') || modified;
elseif refCnt > 1
    modified = check_set_param(cs,'ModelReferenceNumInstancesAllowed', 'Multi') || modified;
end

end
