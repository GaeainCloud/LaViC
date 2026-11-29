%配置RASS系统选项参数
function rass_select_handler(hDlg, hSrc)

%支持模型引用编译
slConfigUISetVal(hDlg, hSrc, 'ModelReferenceCompliant', 'on');
slConfigUISetEnabled(hDlg, hSrc, 'ModelReferenceCompliant', false);

modified = false;

%解算方法如果不是定点解算，打印信息，自动修改
solverType = slConfigUIGetVal(hDlg, hSrc, 'SolverType');
if ~strcmp(solverType, 'Fixed-step')
    disp('The solver type is Variable-step, Rass auto set to Fixed-step.');
    slConfigUISetVal(hDlg, hSrc, 'SolverType', 'Fixed-step');
end

%单速率和多速率的设置，只在时间模式有效的情况下，如果模型与时间完全无关，那么无法设置此选项
sampleTimeMode = slConfigUIGetVal(hDlg, hSrc, 'SampleTimeConstraint');
if ~strcmp(sampleTimeMode, 'STIndependent')
    %目前只支持单速率
    modified = CheckSlConfigUISetVal(hDlg, hSrc, 'SolverMode', 'SingleTasking') || modified;
    modified = CheckSlConfigUISetVal(hDlg, hSrc, 'AutoInsertRateTranBlk', 'off') || modified;
    
    %多速率转换问题
    taskingMode = slConfigUIGetVal(hDlg, hSrc, 'SolverMode');
    if strcmp(taskingMode, 'MultiTasking')
        slConfigUISetVal(hDlg, hSrc, 'AutoInsertRateTranBlk', 'on');
        modified = true;
    end
end

%开始时间
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'StartTime', '0.0') || modified;

%结束时间
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'StopTime', 'inf') || modified;


%%优化选项
%无用模块去除
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'BlockReduction', 'off') || modified;

%内联
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'InlineParams', 'off') || modified;

%硬件选择
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'ProdHWDeviceType', 'Generic->32-bit x86 compatible') || modified;

%选择语言
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'TargetLang', 'C') || modified;

%TLC报告，关闭
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'GenerateReport', 'off') || modified;

%TLC调试，关闭
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'RTWVerbose', 'off') || modified;

%接口
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'MatFileLogging', 'off') || modified;

%支持
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'SupportNonFinite', 'on') || modified;
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'SupportComplex', 'on') || modified;
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'SupportAbsoluteTime', 'on') || modified;
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'SupportContinuousTime', 'on') || modified;
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'SupportNonInlinedSFcns', 'on') || modified;

%CAPI接口打开
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'RTWCAPIParams', 'on') || modified;
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'RTWCAPISignals', 'on') || modified;

verstr = version('-release');
vernum = str2num(verstr(1:length(verstr)-1));
if vernum >= 2010
    modified = CheckSlConfigUISetVal(hDlg, hSrc, 'RTWCAPIStates', 'on') || modified;
end

%变量符号长度设置
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'MaxIdLength', 128) || modified;

%禁止主函数，生成DLL
modified = CheckSlConfigUISetVal(hDlg, hSrc, 'GenerateSampleERTMain', 'off') || modified;

%如果配置项修改过，那么打印字符
% if modified
%     disp('####### The cs has modified.');
% end

end

%%判断模型配置项，是否和需要的值相同，如果相同那么不修改，如果不同，修改之
function modified = CheckSlConfigUISetVal( hDlg, hSrc, option, value )

%缺省返回值为假
modified = false;

%获取老参数
oldvalue = slConfigUIGetVal(hDlg, hSrc, option);

%根据老参数的类型，进行比较

%如果是字符串
if ischar(oldvalue)
    if ~strcmp(oldvalue, value)
        slConfigUISetVal(hDlg, hSrc, option, value);
        modified = true;
    end
    return;
end

%如果是数字
if isnumeric(oldvalue)
    if oldvalue ~= value
        slConfigUISetVal(hDlg, hSrc, option, value);
        modified = true;
    end
    return
end

% %为调试使用
% if modified
%     info = sprintf('Have modiy the option : %s', option);
%     disp(info);
% end
% 

end

